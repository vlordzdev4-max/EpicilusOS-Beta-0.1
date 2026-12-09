#ifndef IDT_H
#define IDT_H

#include <stdint.h>

// --- Yapı Tanımları (Structures) ---

struct idt_girisi {
    uint16_t offset_dusuk;
    uint16_t secici;
    uint8_t ist;
    uint8_t tip_ozellik;
    uint16_t offset_orta;
    uint32_t offset_yuksek;
    uint32_t ayrilmis;
} __attribute__((packed));

struct idt_pointer {
    uint16_t sinir;
    uint64_t taban;
} __attribute__((packed));

// --- Harici Assembly Fonksiyonları ---
extern void isr_ortak_giris(void);
extern void timer_isr_giris(void);

// --- Fonksiyon Bildirimleri (Prototypes) ---
void idt_giris_ayarla(uint8_t numara, uint64_t fonksiyon_adresi);
void idt_kur(void);
void isr_c_isleyici(void);

#endif // IDT_H

