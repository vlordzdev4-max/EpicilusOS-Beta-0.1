#include "idt.h"

static struct idt_girisi idt[256];
static struct idt_pointer idtp;

void idt_giris_ayarla(uint8_t numara, uint64_t fonksiyon_adresi) {
    idt[numara].offset_dusuk = fonksiyon_adresi & 0xFFFF;
    idt[numara].secici = 0x08; // Kernel Kod Segmenti
    idt[numara].ist = 0;
    idt[numara].tip_ozellik = 0x8E; // Interrupt Gate (Present, Ring 0)
    idt[numara].offset_orta = (fonksiyon_adresi >> 16) & 0xFFFF;
    idt[numara].offset_yuksek = (fonksiyon_adresi >> 32) & 0xFFFFFFFF;
    idt[numara].ayrilmis = 0;
}

void idt_kur(void) {
    idtp.sinir = sizeof(idt) - 1;
    idtp.taban = (uint64_t)&idt;

    for (int i = 0; i < 256; i++) {
        idt_giris_ayarla(i, (uint64_t)isr_ortak_giris);
    }
    idt_giris_ayarla(32, (uint64_t)timer_isr_giris);

    __asm__ volatile ("lidt %0" : : "m"(idtp));
    __asm__ volatile ("sti");
}

void isr_c_isleyici(void) {
    /* TODO: Bilinmeyen veya özel işlenmeyen kesmeler için C handler */
}

