#include "epfs.h"
#include "../drivers/Disk/Sata_Ahci/Sata_Ahci_Driver.h"   /* .h olmali, .c degil */

static int  mount_edilmis = 0;    /* duzeltildi: 'monunt' -> 'mount' */
static int  mount_port_no = -1;
static epfs_ustblok_t      ustblok;
static epfs_dosya_girisi_t dosya_tablosu[epfs_MAX_DOSYA];

/* ---- kucuk yardimci fonksiyonlar ---- */

static void nf_bellek_sifirla(void* p, uint32_t boyut) {
    uint8_t* b = (uint8_t*)p;
    for (uint32_t i = 0; i < boyut; i++) b[i] = 0;
}

static void nf_bellek_kopyala(void* hedef, const void* kaynak, uint32_t boyut) {
    uint8_t* h = (uint8_t*)hedef;
    const uint8_t* k = (const uint8_t*)kaynak;
    for (uint32_t i = 0; i < boyut; i++) h[i] = k[i];
}

static int nf_dizi_esit_mi(const char* a, const char* b) {
    int i = 0;
    for (; a[i] != '\0' && b[i] != '\0'; i++) {
        if (a[i] != b[i]) return 0;
    }
    return a[i] == b[i];
}

static void nf_dizi_kopyala(char* hedef, const char* kaynak, int maks) {
    int i = 0;
    for (; i < maks - 1 && kaynak[i] != '\0'; i++) hedef[i] = kaynak[i];
    hedef[i] = '\0';
}

static uint32_t nf_sektor_hesapla(uint32_t bayt) {
    return (bayt + SATA_SECTOR_SIZE - 1) / SATA_SECTOR_SIZE;
}

/* ---- dosya tablosunu diske yaz / diskten oku ---- */

static int nf_tablo_diske_yaz(void) {
    uint8_t arabellek[epfs_DOSYA_TABLOSU_SEKTOR * SATA_SECTOR_SIZE];  /* duzeltildi: FOSYA -> DOSYA */
    nf_bellek_sifirla(arabellek, sizeof(arabellek));
    nf_bellek_kopyala(arabellek, dosya_tablosu, sizeof(dosya_tablosu));

    if (sata_ahci_sektor_yaz(mount_port_no, ustblok.dosya_tablosu_lba,
                              epfs_DOSYA_TABLOSU_SEKTOR, arabellek) != SATA_AHCI_SUCCESS) {
        return epfs_HATA_IO;
    }
    return epfs_OK;
}

static int nf_tablo_diskten_oku(void) {
    uint8_t arabellek[epfs_DOSYA_TABLOSU_SEKTOR * SATA_SECTOR_SIZE];

    if (sata_ahci_sektor_oku(mount_port_no, ustblok.dosya_tablosu_lba,
                              epfs_DOSYA_TABLOSU_SEKTOR, arabellek) != SATA_AHCI_SUCCESS) {
        return epfs_HATA_IO;
    }
    nf_bellek_kopyala(dosya_tablosu, arabellek, sizeof(dosya_tablosu));
    return epfs_OK;
}

/* ---- bicimlendirme ---- */

int epfs_bicimlendir(int port_no) {
    nf_bellek_sifirla(&ustblok, sizeof(ustblok));
    nf_dizi_kopyala(ustblok.imza, epfs_MAGIC, sizeof(ustblok.imza));
    ustblok.surum              = epfs_SURUM;
    ustblok.toplam_dosya_slotu = epfs_MAX_DOSYA;
    ustblok.dosya_tablosu_lba  = epfs_BASLANGIC_LBA + 1;
    ustblok.veri_baslangic_lba = ustblok.dosya_tablosu_lba + epfs_DOSYA_TABLOSU_SEKTOR;

    if (sata_ahci_sektor_yaz(port_no, epfs_BASLANGIC_LBA, 1, &ustblok) != SATA_AHCI_SUCCESS) {
        return epfs_HATA_IO;
    }

    mount_port_no = port_no;
    nf_bellek_sifirla(dosya_tablosu, sizeof(dosya_tablosu));
    if (nf_tablo_diske_yaz() != epfs_OK) {
        return epfs_HATA_IO;
    }

    mount_edilmis = 1;
    return EPS_OK;
}

/* ---- mount ---- */

int epfs_baslat(int port_no) {
    uint8_t arabellek[SATA_SECTOR_SIZE];

    if (sata_ahci_sektor_oku(port_no, epfs_BASLANGIC_LBA, 1, arabellek) != SATA_AHCI_SUCCESS) {
        return epfs_HATA_BASLATILAMADI;
    }

    nf_bellek_kopyala(&ustblok, arabellek, sizeof(ustblok));

    if (!nf_dizi_esit_mi(ustblok.imza, epfs_MAGIC)) {   /* duzeltildi: &ustblok.imza -> ustblok.imza */
        return epfs_HATA_BASLATILAMADI;
    }

    mount_port_no = port_no;

    if (nf_tablo_diskten_oku() != epfs_OK) {
        return epfs_HATA_IO;
    }

    mount_edilmis = 1;
    return epfs_OK;
}

/* ---- ic yardimcilar: dosya arama ---- */

static epfs_dosya_girisi_t* nf_dosya_bul(const char* ad) {   /* duzeltildi: cift tanim kaldirildi */
    for (int i = 0; i < epfs_MAX_DOSYA; i++) {
        if (dosya_tablosu[i].dolu && nf_dizi_esit_mi(dosya_tablosu[i].ad, ad)) {
            return &dosya_tablosu[i];
        }
    }
    return 0;
}

static epfs_dosya_girisi_t* nf_bos_slot_bul(void) {
    for (int i = 0; i < epfs_MAX_DOSYA; i++) {
        if (!dosya_tablosu[i].dolu) return &dosya_tablosu[i];
    }
    return 0;
}

/* ---- genel API ---- */

int epfs_dosya_var_mi(const char* ad) {
    if (!mount_edilmis) return 0;
    return nf_dosya_bul(ad) != 0;
}

int epfs_dosya_oku(const char* ad, void* tampon, uint32_t tampon_boyutu, uint32_t* okunan_bayt) {
    if (!mount_edilmis) return epfs_HATA_BASLATILAMADI;

    epfs_dosya_girisi_t* giris = nf_dosya_bul(ad);
    if (!giris) return epfs_HATA_BULUNAMADI;
    if (giris->boyut_bayt > tampon_boyutu) return epfs_HATA_BOYUT;

    uint32_t sektor_sayisi = nf_sektor_hesapla(giris->boyut_bayt);
    uint8_t  gecici[epfs_DOSYA_MAX_SEKTOR * SATA_SECTOR_SIZE];

    if (sata_ahci_sektor_oku(mount_port_no, giris->baslangic_lba,
                              sektor_sayisi, gecici) != SATA_AHCI_SUCCESS) {
        return epfs_HATA_IO;
    }

    nf_bellek_kopyala(tampon, gecici, giris->boyut_bayt);
    if (okunan_bayt) *okunan_bayt = giris->boyut_bayt;

    return epfs_OK;
}

int epfs_dosya_yaz(const char* ad, const void* veri, uint32_t boyut_bayt) {
    if (!mount_edilmis) return epfs_HATA_BASLATILAMADI;
    if (boyut_bayt > (uint32_t)(epfs_DOSYA_MAX_SEKTOR * SATA_SECTOR_SIZE)) {
        return epfs_HATA_BOYUT;
    }

    epfs_dosya_girisi_t* giris = nf_dosya_bul(ad);
    if (!giris) {
        giris = nf_bos_slot_bul();
        if (!giris) return epfs_HATA_DOLU;
    }

    uint32_t slot_index = (uint32_t)(giris - dosya_tablosu);
    uint32_t hedef_lba  = ustblok.veri_baslangic_lba + slot_index * epfs_DOSYA_MAX_SEKTOR;

    uint8_t gecici[epfs_DOSYA_MAX_SEKTOR * SATA_SECTOR_SIZE];
    nf_bellek_sifirla(gecici, sizeof(gecici));
    nf_bellek_kopyala(gecici, veri, boyut_bayt);

    if (sata_ahci_sektor_yaz(mount_port_no, hedef_lba,
                              epfs_DOSYA_MAX_SEKTOR, gecici) != SATA_AHCI_SUCCESS) {
        return epfs_HATA_IO;
    }

    nf_dizi_kopyala(giris->ad, ad, epfs_AD_UZUNLUK);
    giris->baslangic_lba = hedef_lba;
    giris->boyut_bayt    = boyut_bayt;
    giris->dolu          = 1;

    return nf_tablo_diske_yaz();
}

int epfs_dosya_sil(const char* ad) {
    if (!mount_edilmis) return epfs_HATA_BASLATILAMADI;

    epfs_dosya_girisi_t* giris = nf_dosya_bul(ad);
    if (!giris) return epfs_HATA_BULUNAMADI;

    nf_bellek_sifirla(giris, sizeof(*giris));
    return nf_tablo_diske_yaz();
}

