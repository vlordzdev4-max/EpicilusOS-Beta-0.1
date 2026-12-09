#ifndef SATA_AHCI_DRIVER_H
#define SATA_AHCI_DRIVER_H

#include <stdint.h>

#define SATA_SECTOR_SIZE       512
#define SATA_AHCI_MAX_PORTS    32
#define SATA_AHCI_MAX_DEVICES  32

#define SATA_AHCI_SUCCESS           0
#define SATA_AHCI_ERR_NOT_FOUND    -1
#define SATA_AHCI_ERR_NO_DEVICE    -2
#define SATA_AHCI_ERR_TIMEOUT      -3
#define SATA_AHCI_ERR_INVALID      -4
#define SATA_AHCI_ERR_IO           -5

typedef enum {
	SATA_DEV_TUR_YOK = 0,
	SATA_DEV_TUR_HDD,
	SATA_DEV_TUR_SSD
} sata_cihaz_turu_t;

typedef struct {
	int port_no;
	sata_cihaz_turu_t tur;
	uint64_t kapasite_sektor;
	char model[41];
	char seri[21];
	char firmware[9];
} sata_cihaz_bilgi_t;

int sata_ahci_surucu_baslat(void);
void sata_ahci_surucu_kapat(void);

int sata_ahci_cihaz_sayisi(void);
int sata_ahci_cihaz_bilgi_al(int indeks, sata_cihaz_bilgi_t *bilgi);

int sata_ahci_sektor_oku(int port_no, uint64_t lba, uint32_t sektor_sayisi, void *tampon);
int sata_ahci_sektor_yaz(int port_no, uint64_t lba, uint32_t sektor_sayisi, const void *tampon);

#endif


