#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include <stdint.h>
#include <stddef.h>

/* Kernel'de tanımlı */
struct multiboot_info;

void framebuffer_kur(struct multiboot_info* mb);
void piksel_ciz(uint32_t x, uint32_t y, uint32_t renk);
void ekrani_doldur(uint32_t renk);

/* gercek ekran boyutunu ogrenmek icin - sabit sayi kullanmak yerine bunu cagir */
uint32_t fb_genislik_al(void);
uint32_t fb_yukseklik_al(void);

#endif

