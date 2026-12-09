#ifndef SETUP_H
#define SETUP_H

#include <stdint.h>
#include <stdbool.h>

// Kurulum Adımları
typedef enum {
    SETUP_LANG = 0,
    SETUP_KEYBOARD,
    SETUP_WELCOME,
    SETUP_DISK,
    SETUP_USER,
    SETUP_PASSWORD,
    SETUP_INSTALLING,
    SETUP_COMPLETE
} SetupStep;

// Fonksiyon Prototipleri (setup.c içinde tanımlananlar)
void setup_ekranini_ciz(int screen_w, int screen_h);
void setup_tus_isler(char c);
void setup_ileri_git(void);

#endif // SETUP_H

