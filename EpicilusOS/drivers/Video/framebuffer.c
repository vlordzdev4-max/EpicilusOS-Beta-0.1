/* ============================================================
   Framebuffer - dogrudan piksel piksel ekrana cizim
   ============================================================ */
#include <stdint.h>
#include <stddef.h>

#include "framebuffer.h"

struct multiboot_info {
   uint32_t flags;
   uint32_t mem_lower;
   uint32_t mem_upper;
   uint32_t boot_device;
   uint32_t cmdline;
   uint32_t mods_count;
   uint32_t mods_addr;
   uint32_t syms[4];
   uint32_t mmap_length;
   uint32_t mmap_addr;
   uint32_t drives_length;
   uint32_t drives_addr;
   uint32_t config_table;
   uint32_t boot_loader_name;
   uint32_t apm_table;
   uint32_t vbe_control_info;
   uint32_t vbe_mode_info;
   uint16_t vbe_mode;
   uint16_t vbe_interface_seg;
   uint16_t vbe_interface_off;
   uint16_t vbe_interface_len;
   uint64_t framebuffer_addr;
   uint32_t framebuffer_pitch;
   uint32_t framebuffer_width;
   uint32_t framebuffer_height;
   uint8_t framebuffer_bpp;
   uint8_t framebuffer_type;
   uint8_t color_info[6];
} __attribute__((packed));

#define MULTIBOOT_FLAG_FRAMEBUFFER (1 << 12)

extern void serial_yaz(const char*);

#include "framebuffer.h"
static uint32_t* fb_adres = NULL;
static uint32_t fb_genislik = 0;
static uint32_t fb_yukseklik = 0;
static uint32_t fb_pitch = 0;   /* bir satirin byte cinsinden uzunlugu */
 
void framebuffer_kur(struct multiboot_info* mb) {
	if (!(mb->flags & MULTIBOOT_FLAG_FRAMEBUFFER)) {
		serial_yaz("[framebuffer] HATA: GRUB framebuffer saglamadi\n");
		return;
	}
	fb_adres     = (uint32_t*) (uintptr_t) mb->framebuffer_addr;
	fb_genislik  = mb->framebuffer_width;
	fb_yukseklik = mb->framebuffer_height;
	fb_pitch     = mb->framebuffer_pitch;
 
	serial_yaz("[framebuffer] hazir\n");
}
 
void piksel_ciz(uint32_t x, uint32_t y, uint32_t renk) {
	if (!fb_adres || x >= fb_genislik || y >= fb_yukseklik) return;
	uint8_t* satir = (uint8_t*) fb_adres + y * fb_pitch;
	((uint32_t*) satir)[x] = renk;
}
 
void ekrani_doldur(uint32_t renk) {
	for (uint32_t y = 0; y < fb_yukseklik; y++) {
		for (uint32_t x = 0; x < fb_genislik; x++) {
			piksel_ciz(x, y, renk);
		}
	}
}

uint32_t fb_genislik_al(void) {
	return fb_genislik;
}

uint32_t fb_yukseklik_al(void) {
	return fb_yukseklik;
}

