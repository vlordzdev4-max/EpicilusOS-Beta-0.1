/* M2_NVME_Driver.c
   NVMe M.2 Surucusu - EpicilusOS
   NovaSystem Engineering

   PCIe uzerinden NVMe 1.x spesifikasyonuna gore minimal surucu.
   libc kullanilmiyor (freestanding), PCI tarama kernel'in kendi
   PCI katmanindan yapiliyor (pci_cihaz_bul / pci_bar_oku).

   Admin Queue -> Identify -> IO Queue -> okuma/yazma
   bu surucu sadece bu akisi uygular, baska bir sey yapmaz.
*/

#include "M2_NVME_Driver.h"

/* ---- PCI yardimci fonksiyon prototipleri (kernel saglar) ---- */
/* Bu prototipleri kernel'in pci.h dosyasina tasiyin. */
extern uint32_t pci_cihaz_bul(uint8_t sinif, uint8_t alt_sinif);   /* PCIe NVMe = 0x01, 0x08 */
extern uint64_t pci_bar_oku(uint32_t bus_dev_func, uint8_t bar_no);
extern void     pci_bar_yaz(uint32_t bus_dev_func, uint8_t bar_no, uint64_t deger);
extern void     pci_usta_yetki(uint32_t bus_dev_func);

/* ---- Bellek ayirici (freestanding - kernel saglar) ---- */
extern void*    kmalloc_hizalı(uint32_t boyut, uint32_t hizalama);
extern void     kfree(void* ptr);

/* ---- mmio yardimcilari ---- */
static inline uint32_t mmio_oku32(volatile void* adres) {
    return *(volatile uint32_t*)adres;
}
static inline void mmio_yaz32(volatile void* adres, uint32_t deger) {
    *(volatile uint32_t*)adres = deger;
}
static inline uint64_t mmio_oku64(volatile void* adres) {
    return *(volatile uint64_t*)adres;
}
static inline void mmio_yaz64(volatile void* adres, uint64_t deger) {
    *(volatile uint64_t*)adres = deger;
}

/* ---- kucuk yardimci fonksiyonlar ---- */
static void nv_bellek_sifirla(void* p, uint32_t boyut) {
    uint8_t* b = (uint8_t*)p;
    for (uint32_t i = 0; i < boyut; i++) b[i] = 0;
}
static void nv_bellek_kopyala(void* hedef, const void* kaynak, uint32_t boyut) {
    uint8_t* h = (uint8_t*)hedef;
    const uint8_t* k = (const uint8_t*)kaynak;
    for (uint32_t i = 0; i < boyut; i++) h[i] = k[i];
}
static void nv_dizi_kopyala(char* hedef, const char* kaynak, int maks) {
    int i = 0;
    for (; i < maks - 1 && kaynak[i] != '\0'; i++) hedef[i] = kaynak[i];
    hedef[i] = '\0';
}

/* bos dongu ile basit spin-wait (irq henuz hazir degil) */
static void nv_bekle(uint32_t dongu_sayisi) {
    volatile uint32_t s = dongu_sayisi;
    while (s--) { __asm__ volatile("pause"); }
}

/* ---- Kontrolcu tablosu ---- */
static nvme_controller_t kontrolcular[NVME_MAX_CONTROLLER];
static int               kontrolcu_sayisi = 0;

/* ---- Komut ID sayaci ---- */
static uint16_t sonraki_cid = 1;
static uint16_t cid_al(void) { return sonraki_cid++; }

/* ================================================================
   Kuyruk islemleri
   ================================================================ */

static void nv_sq_komut_gonder(nvme_sq_t* sq, nvme_submission_entry_t* komut) {
    nvme_submission_entry_t* slot = (nvme_submission_entry_t*)sq->adresler + sq->kuyruk_bas;
    nv_bellek_kopyala(slot, komut, sizeof(*komut));
    sq->kuyruk_bas = (sq->kuyruk_bas + 1) % sq->boyut;
    mmio_yaz32(sq->kapi_zili, sq->kuyruk_bas);
}

static int nv_cq_tamamlanma_bekle(nvme_cq_t* cq, uint16_t cid) {
    uint32_t deneme = 1000000;
    while (deneme--) {
        volatile nvme_completion_entry_t* giris = &cq->adresler[cq->kuyruk_bas];
        uint8_t faz = (giris->status >> 0) & 1;
        if (faz == cq->faz) {
            /* Bu komut bizimki mi? */
            if (giris->cid != cid) {
                nv_bekle(10);
                continue;
            }
            uint16_t sc = (giris->status >> 1) & 0xFF;  /* Status Code */
            cq->kuyruk_bas = (cq->kuyruk_bas + 1) % cq->boyut;
            if (cq->kuyruk_bas == 0) cq->faz ^= 1;
            mmio_yaz32(cq->kapi_zili, cq->kuyruk_bas);
            return (sc == 0) ? NVME_SUCCESS : NVME_ERR_IO;
        }
        nv_bekle(10);
    }
    return NVME_ERR_TIMEOUT;
}

/* ================================================================
   Admin komutlari
   ================================================================ */

static int nv_admin_identify_ctrl(nvme_controller_t* ctrl) {
    nvme_identify_ctrl_t* buf = (nvme_identify_ctrl_t*)kmalloc_hizalı(4096, 4096);
    if (!buf) return NVME_ERR_INIT;
    nv_bellek_sifirla(buf, 4096);

    uint16_t cid = cid_al();
    nvme_submission_entry_t komut = {0};
    komut.cdw0  = (uint32_t)NVME_ADMIN_IDENTIFY | ((uint32_t)cid << 16);
    komut.prp1  = (uint64_t)(uintptr_t)buf;
    komut.cdw10 = 0x01;  /* Controller structure */

    nv_sq_komut_gonder(&ctrl->admin_sq, &komut);
    int sonuc = nv_cq_tamamlanma_bekle(&ctrl->admin_cq, cid);
    if (sonuc != NVME_SUCCESS) { kfree(buf); return sonuc; }

    /* Model ve seri no - NVMe spec'te ASCII, bosluk ile dolduruluyor */
    nv_dizi_kopyala(ctrl->model, buf->model, 41);
    nv_dizi_kopyala(ctrl->seri, buf->seri, 21);
    nv_dizi_kopyala(ctrl->firmware, buf->firmware, 9);
    ctrl->namespace_sayisi = buf->nn;
    if (ctrl->namespace_sayisi > NVME_MAX_NAMESPACE)
        ctrl->namespace_sayisi = NVME_MAX_NAMESPACE;

    kfree(buf);
    return NVME_SUCCESS;
}

static int nv_admin_identify_ns(nvme_controller_t* ctrl, uint32_t nsid) {
    nvme_identify_ns_t* buf = (nvme_identify_ns_t*)kmalloc_hizalı(4096, 4096);
    if (!buf) return NVME_ERR_INIT;
    nv_bellek_sifirla(buf, 4096);

    uint16_t cid = cid_al();
    nvme_submission_entry_t komut = {0};
    komut.cdw0  = (uint32_t)NVME_ADMIN_IDENTIFY | ((uint32_t)cid << 16);
    komut.nsid  = nsid;
    komut.prp1  = (uint64_t)(uintptr_t)buf;
    komut.cdw10 = 0x00;  /* Namespace structure */

    nv_sq_komut_gonder(&ctrl->admin_sq, &komut);
    int sonuc = nv_cq_tamamlanma_bekle(&ctrl->admin_cq, cid);
    if (sonuc != NVME_SUCCESS) { kfree(buf); return sonuc; }

    if (nsid - 1 < NVME_MAX_NAMESPACE)
        ctrl->namespace_kapasitesi[nsid - 1] = buf->nsze;

    kfree(buf);
    return NVME_SUCCESS;
}

static int nv_admin_kuyruk_olustur(nvme_controller_t* ctrl) {
    /* IO Completion Queue olustur (CQ once olmali) */
    uint16_t cid = cid_al();
    nvme_submission_entry_t komut = {0};
    komut.cdw0  = (uint32_t)NVME_ADMIN_CREATE_CQ | ((uint32_t)cid << 16);
    komut.prp1  = (uint64_t)(uintptr_t)ctrl->io_cq.adresler;
    /* QSIZE 0-tabanli, QID = 1 */
    komut.cdw10 = ((uint32_t)(NVME_IO_QUEUE_BOYUTU - 1) << 16) | 0x0001;
    komut.cdw11 = 0x0001; /* PC (Physically Contiguous) bit */
    nv_sq_komut_gonder(&ctrl->admin_sq, &komut);
    if (nv_cq_tamamlanma_bekle(&ctrl->admin_cq, cid) != NVME_SUCCESS)
        return NVME_ERR_INIT;

    /* IO Submission Queue olustur */
    cid = cid_al();
    nv_bellek_sifirla(&komut, sizeof(komut));
    komut.cdw0  = (uint32_t)NVME_ADMIN_CREATE_SQ | ((uint32_t)cid << 16);
    komut.prp1  = (uint64_t)(uintptr_t)ctrl->io_sq.adresler;
    komut.cdw10 = ((uint32_t)(NVME_IO_QUEUE_BOYUTU - 1) << 16) | 0x0001;
    komut.cdw11 = (0x0001 << 16) | 0x0001; /* CQID=1, PC=1 */
    nv_sq_komut_gonder(&ctrl->admin_sq, &komut);
    if (nv_cq_tamamlanma_bekle(&ctrl->admin_cq, cid) != NVME_SUCCESS)
        return NVME_ERR_INIT;

    return NVME_SUCCESS;
}

/* ================================================================
   Controller baslangic
   ================================================================ */

static int nv_controller_baslat(nvme_controller_t* ctrl, uint64_t bar0_fiziksel) {
    ctrl->bar0 = (volatile nvme_bar0_t*)bar0_fiziksel;

    /* Controller'i devre disi birak (CC.EN = 0) */
    uint32_t cc = mmio_oku32(&ctrl->bar0->cc);
    cc &= ~(1U << 0);
    mmio_yaz32(&ctrl->bar0->cc, cc);

    /* CSTS.RDY = 0 olana kadar bekle */
    uint32_t deneme = 500000;
    while (mmio_oku32(&ctrl->bar0->csts) & 1) {
        nv_bekle(100);
        if (!deneme--) return NVME_ERR_TIMEOUT;
    }

    /* Doorbell stride hesapla */
    uint64_t kap = mmio_oku64(&ctrl->bar0->kap);
    ctrl->db_stride = 4U << ((kap >> 32) & 0xF);

    /* Admin kuyruk belleklerini ayir (4K hizali, dma-safe olmali) */
    ctrl->admin_sq.adresler = (uint64_t*)kmalloc_hizalı(
        NVME_ADMIN_QUEUE_BOYUTU * sizeof(nvme_submission_entry_t), 4096);
    ctrl->admin_cq.adresler = (volatile nvme_completion_entry_t*)kmalloc_hizalı(
        NVME_ADMIN_QUEUE_BOYUTU * sizeof(nvme_completion_entry_t), 4096);
    ctrl->io_sq.adresler    = (uint64_t*)kmalloc_hizalı(
        NVME_IO_QUEUE_BOYUTU * sizeof(nvme_submission_entry_t), 4096);
    ctrl->io_cq.adresler    = (volatile nvme_completion_entry_t*)kmalloc_hizalı(
        NVME_IO_QUEUE_BOYUTU * sizeof(nvme_completion_entry_t), 4096);

    if (!ctrl->admin_sq.adresler || !ctrl->admin_cq.adresler ||
        !ctrl->io_sq.adresler   || !ctrl->io_cq.adresler)
        return NVME_ERR_INIT;

    nv_bellek_sifirla((void*)ctrl->admin_sq.adresler, NVME_ADMIN_QUEUE_BOYUTU * 64);
    nv_bellek_sifirla((void*)ctrl->admin_cq.adresler, NVME_ADMIN_QUEUE_BOYUTU * 16);
    nv_bellek_sifirla((void*)ctrl->io_sq.adresler,    NVME_IO_QUEUE_BOYUTU * 64);
    nv_bellek_sifirla((void*)ctrl->io_cq.adresler,    NVME_IO_QUEUE_BOYUTU * 16);

    ctrl->admin_sq.boyut  = NVME_ADMIN_QUEUE_BOYUTU;
    ctrl->admin_cq.boyut  = NVME_ADMIN_QUEUE_BOYUTU;
    ctrl->admin_cq.faz    = 1;
    ctrl->io_sq.boyut     = NVME_IO_QUEUE_BOYUTU;
    ctrl->io_cq.boyut     = NVME_IO_QUEUE_BOYUTU;
    ctrl->io_cq.faz       = 1;

    /* Admin kuyruk boyutlarini BAR0'a yaz */
    uint32_t aqa = ((NVME_ADMIN_QUEUE_BOYUTU - 1) << 16) | (NVME_ADMIN_QUEUE_BOYUTU - 1);
    mmio_yaz32(&ctrl->bar0->aqa, aqa);
    mmio_yaz64(&ctrl->bar0->asq, (uint64_t)(uintptr_t)ctrl->admin_sq.adresler);
    mmio_yaz64(&ctrl->bar0->acq, (uint64_t)(uintptr_t)ctrl->admin_cq.adresler);

    /* Doorbell adresleri (BAR0'in hemen ardindan baslar) */
    uint8_t* db_base = (uint8_t*)ctrl->bar0 + 0x1000;
    ctrl->admin_sq.kapi_zili = (volatile uint32_t*)(db_base + 0 * ctrl->db_stride);
    ctrl->admin_cq.kapi_zili = (volatile uint32_t*)(db_base + 1 * ctrl->db_stride);
    ctrl->io_sq.kapi_zili    = (volatile uint32_t*)(db_base + 2 * ctrl->db_stride);
    ctrl->io_cq.kapi_zili    = (volatile uint32_t*)(db_base + 3 * ctrl->db_stride);

    /* Controller'i etkinlestir: CSS=NVM, MPS=4KB, AMS=Round Robin, IOSQES=6, IOCQES=4 */
    cc = (0x0 << 11) |  /* AMS: Round Robin */
         (0x0 << 7)  |  /* MPS: 4KB (2^(12+0)) */
         (0x0 << 4)  |  /* CSS: NVM command set */
         (0x6 << 16) |  /* IOSQES: 64 bayt (2^6) */
         (0x4 << 20) |  /* IOCQES: 16 bayt (2^4) */
         (1U  << 0);    /* EN: enable */
    mmio_yaz32(&ctrl->bar0->cc, cc);

    /* CSTS.RDY = 1 olana kadar bekle */
    deneme = 500000;
    while (!(mmio_oku32(&ctrl->bar0->csts) & 1)) {
        nv_bekle(100);
        if (!deneme--) return NVME_ERR_TIMEOUT;
    }

    /* Identify et */
    if (nv_admin_identify_ctrl(ctrl) != NVME_SUCCESS) return NVME_ERR_INIT;
    for (uint32_t ns = 1; ns <= ctrl->namespace_sayisi; ns++)
        nv_admin_identify_ns(ctrl, ns);

    /* IO kuyruklarini olustur */
    if (nv_admin_kuyruk_olustur(ctrl) != NVME_SUCCESS) return NVME_ERR_INIT;

    ctrl->aktif = 1;
    return NVME_SUCCESS;
}

/* ================================================================
   Genel API
   ================================================================ */

int nvme_surucu_baslat(void) {
    kontrolcu_sayisi = 0;
    nv_bellek_sifirla(kontrolcular, sizeof(kontrolcular));

    /* PCI tarama: NVMe sinif kodu 0x01 (Mass Storage), alt sinif 0x08 (NVMe) */
    for (int i = 0; i < NVME_MAX_CONTROLLER; i++) {
        uint32_t bdf = pci_cihaz_bul(0x01, 0x08);
        if (bdf == 0xFFFFFFFF) break;  /* Baska NVMe yoksa dur */

        uint64_t bar0 = pci_bar_oku(bdf, 0);
        if (!bar0) continue;

        pci_usta_yetki(bdf);  /* Bus Master Enable */

        nvme_controller_t* ctrl = &kontrolcular[kontrolcu_sayisi];
        if (nv_controller_baslat(ctrl, bar0) == NVME_SUCCESS) {
            kontrolcu_sayisi++;
        }
    }

    return (kontrolcu_sayisi > 0) ? NVME_SUCCESS : NVME_ERR_NOT_FOUND;
}

void nvme_surucu_kapat(void) {
    for (int i = 0; i < kontrolcu_sayisi; i++) {
        nvme_controller_t* ctrl = &kontrolcular[i];
        if (!ctrl->aktif) continue;
        /* CC.EN = 0 */
        uint32_t cc = mmio_oku32(&ctrl->bar0->cc);
        cc &= ~(1U << 0);
        mmio_yaz32(&ctrl->bar0->cc, cc);
        ctrl->aktif = 0;
    }
    kontrolcu_sayisi = 0;
}

int nvme_cihaz_sayisi(void) {
    return kontrolcu_sayisi;
}

int nvme_cihaz_bilgi_al(int indeks, nvme_cihaz_bilgi_t* bilgi) {
    if (indeks < 0 || indeks >= kontrolcu_sayisi) return NVME_ERR_NOT_FOUND;
    nvme_controller_t* ctrl = &kontrolcular[indeks];
    bilgi->controller_no    = indeks;
    bilgi->namespace_id     = 1;  /* v1: namespace 1 kullaniliyor */
    bilgi->kapasite_sektor  = ctrl->namespace_kapasitesi[0];
    bilgi->sektor_boyutu    = NVME_SEKTOR_BOYUTU;
    nv_dizi_kopyala(bilgi->model,    ctrl->model,    41);
    nv_dizi_kopyala(bilgi->seri,     ctrl->seri,     21);
    nv_dizi_kopyala(bilgi->firmware, ctrl->firmware, 9);
    return NVME_SUCCESS;
}

int nvme_sektor_oku(int controller_no, uint64_t lba, uint32_t sektor_sayisi, void* tampon) {
    if (controller_no < 0 || controller_no >= kontrolcu_sayisi) return NVME_ERR_NOT_FOUND;
    if (!tampon || sektor_sayisi == 0) return NVME_ERR_INVALID;

    nvme_controller_t* ctrl = &kontrolcular[controller_no];
    if (!ctrl->aktif) return NVME_ERR_NO_DEVICE;

    uint16_t cid = cid_al();
    nvme_submission_entry_t komut = {0};
    komut.cdw0  = (uint32_t)NVME_IO_READ | ((uint32_t)cid << 16);
    komut.nsid  = 1;
    komut.prp1  = (uint64_t)(uintptr_t)tampon;
    /* Birden fazla sektor 4KB'yi asarsa prp2 gerekir - v1: max 8 sektor (4KB) */
    komut.cdw10 = (uint32_t)(lba & 0xFFFFFFFF);
    komut.cdw11 = (uint32_t)(lba >> 32);
    komut.cdw12 = (sektor_sayisi - 1) & 0xFFFF;  /* NLB 0-tabanli */

    nv_sq_komut_gonder(&ctrl->io_sq, &komut);
    return nv_cq_tamamlanma_bekle(&ctrl->io_cq, cid);
}

int nvme_sektor_yaz(int controller_no, uint64_t lba, uint32_t sektor_sayisi, const void* tampon) {
    if (controller_no < 0 || controller_no >= kontrolcu_sayisi) return NVME_ERR_NOT_FOUND;
    if (!tampon || sektor_sayisi == 0) return NVME_ERR_INVALID;

    nvme_controller_t* ctrl = &kontrolcular[controller_no];
    if (!ctrl->aktif) return NVME_ERR_NO_DEVICE;

    uint16_t cid = cid_al();
    nvme_submission_entry_t komut = {0};
    komut.cdw0  = (uint32_t)NVME_IO_WRITE | ((uint32_t)cid << 16);
    komut.nsid  = 1;
    komut.prp1  = (uint64_t)(uintptr_t)tampon;
    komut.cdw10 = (uint32_t)(lba & 0xFFFFFFFF);
    komut.cdw11 = (uint32_t)(lba >> 32);
    komut.cdw12 = (sektor_sayisi - 1) & 0xFFFF;

    nv_sq_komut_gonder(&ctrl->io_sq, &komut);
    return nv_cq_tamamlanma_bekle(&ctrl->io_cq, cid);
}

