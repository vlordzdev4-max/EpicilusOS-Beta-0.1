/* Sata_Ahci_Driver.c
   IIOS - SATA AHCI surucusu (SSD/HDD destegi)
   PCI uzerinden AHCI denetleyicisini bulur, portlari baslatir,
   IDENTIFY DEVICE ile cihazi tanir, LBA48 DMA okuma/yazma yapar. */

#include "Sata_Ahci_Driver.h"

#include <stddef.h>

extern void serial_yaz(const char *metin);

/* ============================================================
   Donanim erisimi
   ============================================================ */
#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA    0xCFC

static inline void port_yaz16(uint16_t port, uint16_t deger) {
	__asm__ volatile ("outw %0, %1" : : "a"(deger), "Nd"(port));
}

static inline void port_yaz32(uint16_t port, uint32_t deger) {
	__asm__ volatile ("outl %0, %1" : : "a"(deger), "Nd"(port));
}

static inline uint32_t port_oku32(uint16_t port) {
	uint32_t deger;
	__asm__ volatile ("inl %1, %0" : "=a"(deger) : "Nd"(port));
	return deger;
}

static inline uint32_t mmio_oku32(volatile uint32_t *adres) {
	return *adres;
}

static inline void mmio_yaz32(volatile uint32_t *adres, uint32_t deger) {
	*adres = deger;
}

static uint32_t pci_config_oku32(uint8_t bus, uint8_t cihaz, uint8_t fonksiyon, uint8_t offset) {
	uint32_t adres = (uint32_t) (1U << 31)
		| ((uint32_t) bus << 16)
		| ((uint32_t) cihaz << 11)
		| ((uint32_t) fonksiyon << 8)
		| (offset & 0xFC);
	port_yaz32(PCI_CONFIG_ADDRESS, adres);
	return port_oku32(PCI_CONFIG_DATA);
}

static void pci_config_yaz32(uint8_t bus, uint8_t cihaz, uint8_t fonksiyon, uint8_t offset, uint32_t deger) {
	uint32_t adres = (uint32_t) (1U << 31)
		| ((uint32_t) bus << 16)
		| ((uint32_t) cihaz << 11)
		| ((uint32_t) fonksiyon << 8)
		| (offset & 0xFC);
	port_yaz32(PCI_CONFIG_ADDRESS, adres);
	port_yaz32(PCI_CONFIG_DATA, deger);
}

static uint64_t fiziksel_adres(const void *sanal) {
	return (uint64_t) (uintptr_t) sanal;
}

/* ============================================================
   AHCI sabitleri ve yapilari
   ============================================================ */
#define AHCI_sinif          0x01
#define AHCI_alt_sinif       0x06
#define AHCI_prog_if         0x01

#define HBA_CAP   0x00
#define HBA_GHC   0x04
#define HBA_PI    0x0C

#define HBA_PxCLB  0x00
#define HBA_PxFB   0x08
#define HBA_PxIS   0x10
#define HBA_PxIE   0x14
#define HBA_PxCMD  0x18
#define HBA_PxTFD  0x20
#define HBA_PxSIG  0x24
#define HBA_PxSSTS 0x28
#define HBA_PxCI   0x38

#define HBA_CMD_ST  (1U << 0)
#define HBA_CMD_FRE (1U << 4)
#define HBA_CMD_FR  (1U << 14)
#define HBA_CMD_CR  (1U << 15)

#define HBA_SSTS_DET_MASK   0x0F
#define HBA_SSTS_DET_PRESENT 0x03

#define HBA_SIG_ATA   0x00000101
#define HBA_SIG_ATAPI 0xEB140101

#define FIS_TYPE_REG_H2D 0x27
#define ATA_CMD_IDENTIFY   0xEC
#define ATA_CMD_READ_DMA_EXT  0x25
#define ATA_CMD_WRITE_DMA_EXT 0x35

#define AHCI_SLOT_SAYISI 1
#define AHCI_MAX_SEKTOR_TRANSFER 128

struct ahci_komut_baslik {
	uint8_t  cfl;
	uint8_t  pm;
	uint16_t prdtl;
	volatile uint32_t prdbc;
	uint32_t ctba;
	uint32_t ctbau;
	uint32_t ayrilmis[4];
} __attribute__((packed));

struct ahci_prdt {
	uint64_t dba;
	uint32_t ayrilmis;
	uint32_t dbc;
} __attribute__((packed));

struct fis_reg_h2d {
	uint8_t  fis_turu;
	uint8_t  pm_port_c;
	uint8_t  komut;
	uint8_t  ozellik_lo;
	uint8_t  lba0;
	uint8_t  lba1;
	uint8_t  lba2;
	uint8_t  cihaz;
	uint8_t  lba3;
	uint8_t  lba4;
	uint8_t  lba5;
	uint8_t  ozellik_hi;
	uint8_t  sayac_lo;
	uint8_t  sayac_hi;
	uint8_t  ayrilmis0;
	uint8_t  kontrol;
	uint8_t  ayrilmis1[4];
} __attribute__((packed));

struct sata_port_durumu {
	int aktif;
	int port_no;
	sata_cihaz_turu_t tur;
	uint64_t kapasite_sektor;
	char model[41];
	char seri[21];
	char firmware[9];
};

static volatile uint32_t *g_abar = NULL;
static struct sata_port_durumu g_portlar[SATA_AHCI_MAX_PORTS];
static int g_cihaz_sayisi = 0;

static uint8_t g_komut_listesi[1024] __attribute__((aligned(1024)));
static uint8_t g_fis_alani[256] __attribute__((aligned(256)));
static uint8_t g_komut_tablosu[256 + 4096] __attribute__((aligned(128)));
static uint16_t g_identify_tampon[256] __attribute__((aligned(512)));
static uint8_t g_dma_tampon[AHCI_MAX_SEKTOR_TRANSFER * SATA_SECTOR_SIZE]
	__attribute__((aligned(512)));

static void bekle_kisa(void) {
	for (volatile int i = 0; i < 10000; i++) {
		__asm__ volatile ("pause");
	}
}

static int pci_ahci_bul(uint64_t *abar_cikis) {
	for (uint16_t bus = 0; bus < 256; bus++) {
		for (uint8_t cihaz = 0; cihaz < 32; cihaz++) {
			uint32_t vendor_cihaz = pci_config_oku32((uint8_t) bus, cihaz, 0, 0x00);
			if (vendor_cihaz == 0xFFFFFFFF || vendor_cihaz == 0) {
				continue;
			}

			uint8_t baslik = (uint8_t) (vendor_cihaz >> 16);
			if (baslik != 0xFFFF && baslik != 0) {
				/* cok fonksiyonlu cihaz degil */
			}

			uint32_t sinif_bilgi = pci_config_oku32((uint8_t) bus, cihaz, 0, 0x08);
			uint8_t sinif = (uint8_t) ((sinif_bilgi >> 24) & 0xFF);
			uint8_t alt_sinif = (uint8_t) ((sinif_bilgi >> 16) & 0xFF);
			uint8_t prog_if = (uint8_t) ((sinif_bilgi >> 8) & 0xFF);

			if (sinif != AHCI_sinif || alt_sinif != AHCI_alt_sinif || prog_if != AHCI_prog_if) {
				continue;
			}

			uint32_t komut = pci_config_oku32((uint8_t) bus, cihaz, 0, 0x04);
			komut |= (1U << 1) | (1U << 2) | (1U << 4);
			pci_config_yaz32((uint8_t) bus, cihaz, 0, 0x04, komut);

			uint32_t bar5 = pci_config_oku32((uint8_t) bus, cihaz, 0, 0x24);
			bar5 &= ~0x0F;

			if (bar5 == 0) {
				continue;
			}

			*abar_cikis = bar5;
			return SATA_AHCI_SUCCESS;
		}
	}

	return SATA_AHCI_ERR_NOT_FOUND;
}

static volatile uint32_t *port_register(int port_no, uint32_t offset) {
	return (volatile uint32_t *) ((uint8_t *) g_abar + 0x100 + (port_no * 0x80) + offset);
}

static int port_hazir_mi(int port_no) {
	volatile uint32_t *ssts = port_register(port_no, HBA_PxSSTS);
	uint32_t det = mmio_oku32(ssts) & HBA_SSTS_DET_MASK;
	return det == HBA_SSTS_DET_PRESENT;
}

static int port_durdur(int port_no) {
	volatile uint32_t *cmd = port_register(port_no, HBA_PxCMD);
	uint32_t deger = mmio_oku32(cmd);

	deger &= ~HBA_CMD_ST;
	mmio_yaz32(cmd, deger);

	for (int i = 0; i < 1000; i++) {
		deger = mmio_oku32(cmd);
		if (!(deger & HBA_CMD_CR)) {
			break;
		}
		bekle_kisa();
	}

	deger = mmio_oku32(cmd);
	deger &= ~HBA_CMD_FRE;
	mmio_yaz32(cmd, deger);

	for (int i = 0; i < 1000; i++) {
		deger = mmio_oku32(cmd);
		if (!(deger & HBA_CMD_FR)) {
			return SATA_AHCI_SUCCESS;
		}
		bekle_kisa();
	}

	return SATA_AHCI_ERR_TIMEOUT;
}

static int port_baslat(int port_no) {
	volatile uint32_t *is = port_register(port_no, HBA_PxIS);
	volatile uint32_t *cmd = port_register(port_no, HBA_PxCMD);
	volatile uint32_t *clb = port_register(port_no, HBA_PxCLB);
	volatile uint32_t *fb = port_register(port_no, HBA_PxFB);

	mmio_yaz32(is, 0xFFFFFFFF);

	if (port_durdur(port_no) != SATA_AHCI_SUCCESS) {
		return SATA_AHCI_ERR_TIMEOUT;
	}

	uint64_t clb_fiziksel = fiziksel_adres(g_komut_listesi);
	uint64_t fb_fiziksel = fiziksel_adres(g_fis_alani);

	mmio_yaz32(clb, (uint32_t) clb_fiziksel);
	mmio_yaz32(clb + 1, (uint32_t) (clb_fiziksel >> 32));
	mmio_yaz32(fb, (uint32_t) fb_fiziksel);
	mmio_yaz32(fb + 1, (uint32_t) (fb_fiziksel >> 32));

	bekle_kisa();

	uint32_t deger = mmio_oku32(cmd);
	deger |= HBA_CMD_FRE;
	mmio_yaz32(cmd, deger);

	bekle_kisa();

	deger = mmio_oku32(cmd);
	deger |= HBA_CMD_ST;
	mmio_yaz32(cmd, deger);

	return SATA_AHCI_SUCCESS;
}

static void ata_metin_kopyala(char *hedef, const uint16_t *kaynak, int kelime_sayisi) {
	for (int i = 0; i < kelime_sayisi; i++) {
		hedef[i * 2] = (char) ((kaynak[i] >> 8) & 0xFF);
		hedef[i * 2 + 1] = (char) (kaynak[i] & 0xFF);
	}
	hedef[kelime_sayisi * 2] = '\0';

	for (int i = kelime_sayisi * 2 - 1; i >= 0; i--) {
		if (hedef[i] == ' ') {
			hedef[i] = '\0';
		} else {
			break;
		}
	}
}

static int komut_bekle(int port_no, int slot) {
	volatile uint32_t *ci = port_register(port_no, HBA_PxCI);
	volatile uint32_t *is = port_register(port_no, HBA_PxIS);
	volatile uint32_t *tfd = port_register(port_no, HBA_PxTFD);

	for (int i = 0; i < 1000000; i++) {
		uint32_t ci_deger = mmio_oku32(ci);
		if (!(ci_deger & (1U << slot))) {
			uint32_t is_deger = mmio_oku32(is);
			uint32_t tfd_deger = mmio_oku32(tfd);

			if (is_deger & 0xFD000000) {
				mmio_yaz32(is, is_deger);
				return SATA_AHCI_ERR_IO;
			}

			if (tfd_deger & 0x01) {
				return SATA_AHCI_ERR_IO;
			}

			mmio_yaz32(is, is_deger);
			return SATA_AHCI_SUCCESS;
		}
		bekle_kisa();
	}

	return SATA_AHCI_ERR_TIMEOUT;
}

static int komut_gonder(int port_no, struct fis_reg_h2d *fis, int veri_yonu, void *tampon, size_t bayt_sayisi) {
	struct ahci_komut_baslik *baslik = (struct ahci_komut_baslik *) g_komut_listesi;
	struct fis_reg_h2d *tablo_fis = (struct fis_reg_h2d *) g_komut_tablosu;
	struct ahci_prdt *prdt = (struct ahci_prdt *) (g_komut_tablosu + 128);

	for (int i = 0; i < (int) sizeof(g_komut_listesi); i++) {
		g_komut_listesi[i] = 0;
	}
	for (int i = 0; i < (int) sizeof(g_komut_tablosu); i++) {
		g_komut_tablosu[i] = 0;
	}

	*tablo_fis = *fis;

	baslik[0].cfl = sizeof(struct fis_reg_h2d) / 4;
	baslik[0].prdtl = (bayt_sayisi > 0) ? 1 : 0;
	baslik[0].prdbc = 0;
	uint64_t tablo_fiziksel = fiziksel_adres(g_komut_tablosu);
	baslik[0].ctba = (uint32_t) tablo_fiziksel;
	baslik[0].ctbau = (uint32_t) (tablo_fiziksel >> 32);

	if (bayt_sayisi > 0) {
		prdt[0].dba = fiziksel_adres(tampon);
		prdt[0].dbc = (uint32_t) (bayt_sayisi - 1);
	}

	volatile uint32_t *ci = port_register(port_no, HBA_PxCI);
	volatile uint32_t *is = port_register(port_no, HBA_PxIS);

	mmio_yaz32(is, mmio_oku32(is));
	mmio_yaz32(ci, 1U << 0);

	(void) veri_yonu;
	return komut_bekle(port_no, 0);
}

static int identify_cihaz(int port_no, struct sata_port_durumu *durum) {
	struct fis_reg_h2d fis = {0};
	fis.fis_turu = FIS_TYPE_REG_H2D;
	fis.pm_port_c = 0x80;
	fis.komut = ATA_CMD_IDENTIFY;
	fis.cihaz = 0;

	for (int i = 0; i < (int) sizeof(g_identify_tampon); i++) {
		((uint8_t *) g_identify_tampon)[i] = 0;
	}

	int sonuc = komut_gonder(port_no, &fis, 1, g_identify_tampon, sizeof(g_identify_tampon));
	if (sonuc != SATA_AHCI_SUCCESS) {
		return sonuc;
	}

	ata_metin_kopyala(durum->seri, &g_identify_tampon[10], 10);
	ata_metin_kopyala(durum->firmware, &g_identify_tampon[23], 4);
	ata_metin_kopyala(durum->model, &g_identify_tampon[27], 20);

	uint64_t lba48 = 0;
	lba48  = (uint64_t) g_identify_tampon[100];
	lba48 |= (uint64_t) g_identify_tampon[101] << 16;
	lba48 |= (uint64_t) g_identify_tampon[102] << 32;
	lba48 |= (uint64_t) g_identify_tampon[103] << 48;

	if (lba48 != 0) {
		durum->kapasite_sektor = lba48;
	} else {
		uint32_t lba28 = ((uint32_t) g_identify_tampon[61] << 16) | g_identify_tampon[60];
		durum->kapasite_sektor = lba28;
	}

	uint16_t donus_hizi = g_identify_tampon[217];
	if (donus_hizi == 0x0001) {
		durum->tur = SATA_DEV_TUR_SSD;
	} else {
		durum->tur = SATA_DEV_TUR_HDD;
	}

	return SATA_AHCI_SUCCESS;
}

static void lba48_fis_doldur(struct fis_reg_h2d *fis, uint8_t komut, uint64_t lba, uint16_t sektor_sayisi) {
	fis->fis_turu = FIS_TYPE_REG_H2D;
	fis->pm_port_c = 0x80;
	fis->komut = komut;
	fis->cihaz = 0x40;

	fis->lba0 = (uint8_t) (lba & 0xFF);
	fis->lba1 = (uint8_t) ((lba >> 8) & 0xFF);
	fis->lba2 = (uint8_t) ((lba >> 16) & 0xFF);
	fis->lba3 = (uint8_t) ((lba >> 24) & 0xFF);
	fis->lba4 = (uint8_t) ((lba >> 32) & 0xFF);
	fis->lba5 = (uint8_t) ((lba >> 40) & 0xFF);

	fis->sayac_lo = (uint8_t) (sektor_sayisi & 0xFF);
	fis->sayac_hi = (uint8_t) ((sektor_sayisi >> 8) & 0xFF);
}

static int port_no_dogrula(int port_no) {
	if (port_no < 0 || port_no >= SATA_AHCI_MAX_PORTS) {
		return SATA_AHCI_ERR_INVALID;
	}
	if (!g_portlar[port_no].aktif) {
		return SATA_AHCI_ERR_NO_DEVICE;
	}
	return SATA_AHCI_SUCCESS;
}

/* ============================================================
   Genel surucu API
   ============================================================ */
int sata_ahci_surucu_baslat(void) {
	uint64_t abar = 0;

	g_cihaz_sayisi = 0;
	for (int i = 0; i < SATA_AHCI_MAX_PORTS; i++) {
		g_portlar[i].aktif = 0;
	}

	if (pci_ahci_bul(&abar) != SATA_AHCI_SUCCESS) {
		serial_yaz("[sata_ahci] AHCI denetleyici bulunamadi\n");
		return SATA_AHCI_ERR_NOT_FOUND;
	}

	g_abar = (volatile uint32_t *) (uintptr_t) abar;

	uint32_t ghc = mmio_oku32((volatile uint32_t *) ((uint8_t *) g_abar + HBA_GHC));
	ghc |= (1U << 31);
	mmio_yaz32((volatile uint32_t *) ((uint8_t *) g_abar + HBA_GHC), ghc);

	bekle_kisa();

	uint32_t uygulanan_portlar = mmio_oku32((volatile uint32_t *) ((uint8_t *) g_abar + HBA_PI));
	serial_yaz("[sata_ahci] AHCI denetleyici bulundu, portlar taranıyor\n");

	for (int port = 0; port < SATA_AHCI_MAX_PORTS; port++) {
		if (!(uygulanan_portlar & (1U << port))) {
			continue;
		}
		if (!port_hazir_mi(port)) {
			continue;
		}

		volatile uint32_t *sig = port_register(port, HBA_PxSIG);
		uint32_t imza = mmio_oku32(sig);
		if (imza != HBA_SIG_ATA) {
			continue;
		}

		if (port_baslat(port) != SATA_AHCI_SUCCESS) {
			serial_yaz("[sata_ahci] port baslatma basarisiz\n");
			continue;
		}

		struct sata_port_durumu *durum = &g_portlar[port];
		durum->port_no = port;
		durum->aktif = 0;

		if (identify_cihaz(port, durum) != SATA_AHCI_SUCCESS) {
			serial_yaz("[sata_ahci] IDENTIFY basarisiz\n");
			port_durdur(port);
			continue;
		}

		durum->aktif = 1;
		g_cihaz_sayisi++;

		serial_yaz("[sata_ahci] cihaz bulundu: ");
		serial_yaz(durum->model);
		serial_yaz(durum->tur == SATA_DEV_TUR_SSD ? " (SSD)\n" : " (HDD)\n");
	}

	if (g_cihaz_sayisi == 0) {
		serial_yaz("[sata_ahci] bagli SATA cihazi yok\n");
		return SATA_AHCI_ERR_NO_DEVICE;
	}

	serial_yaz("[sata_ahci] surucu hazir\n");
	return SATA_AHCI_SUCCESS;
}

void sata_ahci_surucu_kapat(void) {
	if (!g_abar) {
		return;
	}

	for (int port = 0; port < SATA_AHCI_MAX_PORTS; port++) {
		if (g_portlar[port].aktif) {
			port_durdur(port);
			g_portlar[port].aktif = 0;
		}
	}

	uint32_t ghc = mmio_oku32((volatile uint32_t *) ((uint8_t *) g_abar + HBA_GHC));
	ghc &= ~(1U << 31);
	mmio_yaz32((volatile uint32_t *) ((uint8_t *) g_abar + HBA_GHC), ghc);

	g_abar = NULL;
	g_cihaz_sayisi = 0;
}

int sata_ahci_cihaz_sayisi(void) {
	return g_cihaz_sayisi;
}

int sata_ahci_cihaz_bilgi_al(int indeks, sata_cihaz_bilgi_t *bilgi) {
	if (!bilgi || indeks < 0) {
		return SATA_AHCI_ERR_INVALID;
	}

	int bulunan = 0;
	for (int port = 0; port < SATA_AHCI_MAX_PORTS; port++) {
		if (!g_portlar[port].aktif) {
			continue;
		}
		if (bulunan == indeks) {
			bilgi->port_no = g_portlar[port].port_no;
			bilgi->tur = g_portlar[port].tur;
			bilgi->kapasite_sektor = g_portlar[port].kapasite_sektor;

			for (int i = 0; i < 41; i++) {
				bilgi->model[i] = g_portlar[port].model[i];
			}
			for (int i = 0; i < 21; i++) {
				bilgi->seri[i] = g_portlar[port].seri[i];
			}
			for (int i = 0; i < 9; i++) {
				bilgi->firmware[i] = g_portlar[port].firmware[i];
			}
			return SATA_AHCI_SUCCESS;
		}
		bulunan++;
	}

	return SATA_AHCI_ERR_NO_DEVICE;
}

int sata_ahci_sektor_oku(int port_no, uint64_t lba, uint32_t sektor_sayisi, void *tampon) {
	if (!tampon || sektor_sayisi == 0 || sektor_sayisi > AHCI_MAX_SEKTOR_TRANSFER) {
		return SATA_AHCI_ERR_INVALID;
	}

	int dogrulama = port_no_dogrula(port_no);
	if (dogrulama != SATA_AHCI_SUCCESS) {
		return dogrulama;
	}

	if (lba + sektor_sayisi > g_portlar[port_no].kapasite_sektor) {
		return SATA_AHCI_ERR_INVALID;
	}

	size_t bayt = (size_t) sektor_sayisi * SATA_SECTOR_SIZE;
	uint8_t *hedef = (uint8_t *) tampon;

	for (uint32_t offset = 0; offset < sektor_sayisi; offset += AHCI_MAX_SEKTOR_TRANSFER) {
		uint32_t parca = sektor_sayisi - offset;
		if (parca > AHCI_MAX_SEKTOR_TRANSFER) {
			parca = AHCI_MAX_SEKTOR_TRANSFER;
		}

		struct fis_reg_h2d fis = {0};
		lba48_fis_doldur(&fis, ATA_CMD_READ_DMA_EXT, lba + offset, (uint16_t) parca);

		int sonuc = komut_gonder(port_no, &fis, 1, g_dma_tampon, (size_t) parca * SATA_SECTOR_SIZE);
		if (sonuc != SATA_AHCI_SUCCESS) {
			return sonuc;
		}

		for (size_t i = 0; i < (size_t) parca * SATA_SECTOR_SIZE; i++) {
			hedef[offset * SATA_SECTOR_SIZE + i] = g_dma_tampon[i];
		}
	}

	return SATA_AHCI_SUCCESS;
}

int sata_ahci_sektor_yaz(int port_no, uint64_t lba, uint32_t sektor_sayisi, const void *tampon) {
	if (!tampon || sektor_sayisi == 0 || sektor_sayisi > AHCI_MAX_SEKTOR_TRANSFER) {
		return SATA_AHCI_ERR_INVALID;
	}

	int dogrulama = port_no_dogrula(port_no);
	if (dogrulama != SATA_AHCI_SUCCESS) {
		return dogrulama;
	}

	if (lba + sektor_sayisi > g_portlar[port_no].kapasite_sektor) {
		return SATA_AHCI_ERR_INVALID;
	}

	const uint8_t *kaynak = (const uint8_t *) tampon;

	for (uint32_t offset = 0; offset < sektor_sayisi; offset += AHCI_MAX_SEKTOR_TRANSFER) {
		uint32_t parca = sektor_sayisi - offset;
		if (parca > AHCI_MAX_SEKTOR_TRANSFER) {
			parca = AHCI_MAX_SEKTOR_TRANSFER;
		}

		size_t bayt = (size_t) parca * SATA_SECTOR_SIZE;
		for (size_t i = 0; i < bayt; i++) {
			g_dma_tampon[i] = kaynak[offset * SATA_SECTOR_SIZE + i];
		}

		struct fis_reg_h2d fis = {0};
		lba48_fis_doldur(&fis, ATA_CMD_WRITE_DMA_EXT, lba + offset, (uint16_t) parca);

		int sonuc = komut_gonder(port_no, &fis, 2, g_dma_tampon, bayt);
		if (sonuc != SATA_AHCI_SUCCESS) {
			return sonuc;
		}
	}

	return SATA_AHCI_SUCCESS;
}


