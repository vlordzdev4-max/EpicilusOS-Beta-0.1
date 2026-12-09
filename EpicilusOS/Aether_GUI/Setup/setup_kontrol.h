#ifndef SETUP_KONTROL_H
#define SETUP_KONTROL_H

#include <stdint.h>
#include <stdbool.h>

// Kurulum adımlarını tanımlayalım
typedef enum {
    SETUP_ADIM_KARSILAMA = 0,
    SETUP_ADIM_DISK,
    SETUP_ADIM_TERCIHLER,
    SETUP_ADIM_TAMAMLANDI
} SetupAdimi;

typedef struct {
    SetupAdimi simdiki_adim;
    bool disk_hazir_mi;
    bool kurulum_bitti_mi;
} SetupYoneticisi;

// Kurulum yöneticisini sıfırlar
static inline void setup_baslat(SetupYoneticisi* yonetici) {
    yonetici->simdiki_adim = SETUP_ADIM_KARSILAMA;
    yonetici->disk_hazir_mi = false;
    yonetici->kurulum_bitti_mi = false;
}

// İleri adıma geçiş kontrolü
static inline void setup_sonraki_adim(SetupYoneticisi* yonetici) {
    switch (yonetici->simdiki_adim) {
        case SETUP_ADIM_KARSILAMA:
            yonetici->simdiki_adim = SETUP_ADIM_DISK;
            break;
        case SETUP_ADIM_DISK:
            yonetici->disk_hazir_mi = true;
            yonetici->simdiki_adim = SETUP_ADIM_TERCIHLER;
            break;
        case SETUP_ADIM_TERCIHLER:
            yonetici->simdiki_adim = SETUP_ADIM_TAMAMLANDI;
            yonetici->kurulum_bitti_mi = true;
            break;
        case SETUP_ADIM_TAMAMLANDI:
            // Kurulum zaten bitti
            break;
    }
}

#endif // SETUP_KONTROL_H

