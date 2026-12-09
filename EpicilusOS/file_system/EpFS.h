#ifndef epfs_H
#define epfs_H

#include <stdint.h>
#include <stddef.h>

/* ============================================================
   epfs v1 - EpicilusOS icin minimal dosya sistemi
   NovaSystem Engineering

   v1 kapsami (bilincli olarak basit tutuldu):
   - Alt dizin YOK, tek duz dosya tablosu
   - Her dosyaya sabit slot ayrilir (epfs_DOSYA_MAX_SEKTOR)
   - Amac: setup.cfg gibi kucuk yapilandirma dosyalarini
     guvenilir sekilde saklayip okuyabilmek.

   Ileride eklenebilir: gercek blok tahsisi (bitmap),
   degisken boyutlu dosyalar, alt dizin yapisi.
   ============================================================ */

#define epfs_MAGIC                "epfs01"   /* 8 bayt imza */
#define epfs_SURUM                 1

/* Dosya sisteminin diskteki baslangic sektoru.
   Partition duzeninize gore ayarlayin (v1'de tum diski varsayar). */
#define epfs_BASLANGIC_LBA         2048

#define epfs_AD_UZUNLUK            32
#define epfs_MAX_DOSYA             32
#define epfs_DOSYA_TABLOSU_SEKTOR  3      /* 32 * 44 bayt = 1408 bayt -> 3 sektore sigar */
#define epfs_DOSYA_MAX_SEKTOR      8      /* dosya basina sabit slot: 8 sektor = 4KB */

#define epfs_OK                    0
#define epfs_HATA_BASLATILAMADI   -1
#define epfs_HATA_BULUNAMADI      -2
#define epfs_HATA_DOLU            -3
#define epfs_HATA_BOYUT           -4
#define epfs_HATA_IO              -5

typedef struct {
    char     ad[epfs_AD_UZUNLUK];
    uint32_t baslangic_lba;   /* dosyanin veri bolgesindeki mutlak LBA'si */
    uint32_t boyut_bayt;
    uint8_t  dolu;            /* 0 = bos slot, 1 = kullanimda */
    uint8_t  yedek[3];
} __attribute__((packed)) epfs_dosya_girisi_t;

typedef struct {
    char     imza[8];
    uint32_t surum;
    uint32_t toplam_dosya_slotu;
    uint32_t dosya_tablosu_lba;
    uint32_t veri_baslangic_lba;
    uint8_t  yedek[488];
} __attribute__((packed)) epfs_ustblok_t;

_Static_assert(sizeof(epfs_ustblok_t) == 512, "epfs_ustblok_t tam 512 bayt olmali (1 sektor)");

int epfs_bicimlendir(int port_no);   /* diski epfs ile bicimlendirir - MEVCUT VERIYI SILER */
int epfs_baslat(int port_no);        /* epfs'i mount eder, ustbloku okuyup dogrular */

int epfs_dosya_var_mi(const char* ad);
int epfs_dosya_oku(const char* ad, void* tampon, uint32_t tampon_boyutu, uint32_t* okunan_bayt);
int epfs_dosya_yaz(const char* ad, const void* veri, uint32_t boyut_bayt);
int epfs_dosya_sil(const char* ad);

#endif

