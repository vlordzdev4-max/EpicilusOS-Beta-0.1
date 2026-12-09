#include <stdint.h>
#include <stddef.h>
   
 #include "Scheduler/Scheduler.h"
 #include "../startup_sound.h"
 #include "drivers/USB_Driver/usb_driver.h"
 #include "drivers/Video/framebuffer.h"
 #include "drivers/Disk/Sata_Ahci/Sata_Ahci_Driver.h"
 #include "Graphics/graphics_api.h"
 #include "drivers/Battery/battery_driver.h"
 #include "drivers/Input/klavye/keyboard_driver.h"
 #include "IDT/idt.h"
 #include "Aether_GUI/Setup/setup.h"
 #include "Aether_GUI/Setup/setup_kontrol.h"
 #include "Aether_GUI/Cursor/cursor.h"
   
   extern void desktop_draw(void);
   
   /* ============================================================
	  BOLUM 1: Multiboot bilgi yapisi (GRUB'un bize verdigi bilgiler)
	  ============================================================ */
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
	   uint8_t  framebuffer_bpp;
	   uint8_t  framebuffer_type;
	   uint8_t  color_info[6];
   } __attribute__((packed));
   
   #define MULTIBOOT_FLAG_FRAMEBUFFER (1 << 12)
   
   /* ============================================================
	  BOLUM 2: Seri port (COM1) - hata ayiklama / log icin
	  ============================================================ */
   #define COM1 0x3F8
	
   static inline void port_yaz(uint16_t port, uint8_t deger) {
	   __asm__ volatile ("outb %0, %1" : : "a"(deger), "Nd"(port));
   }
	
   static inline uint8_t port_oku(uint16_t port) {
	   uint8_t deger;
	   __asm__ volatile ("inb %1, %0" : "=a"(deger) : "Nd"(port));
	   return deger;
   }
	
   static void serial_kur(void) {
	   port_yaz(COM1 + 1, 0x00);
	   port_yaz(COM1 + 3, 0x80);
	   port_yaz(COM1 + 0, 0x03);
	   port_yaz(COM1 + 1, 0x00);
	   port_yaz(COM1 + 3, 0x03);
	   port_yaz(COM1 + 2, 0xC7);
	   port_yaz(COM1 + 4, 0x0B);
   }
   
   static int gonderme_hazir_mi(void) {
	  return port_oku(COM1 + 5) & 0x20;
   }
   
   void serial_yaz(const char* metin) {
	  for (int i = 0; metin[i] != '\0'; i++) {
		  while (!gonderme_hazir_mi());
		  port_yaz(COM1, metin[i]);
	  }
   }
   

   /* ============================================================
	  BOLUM 4: PIC (8259) - donanim kesme denetleyicisi
	  ============================================================ */
   #define PIC1_KOMUT 0x20
   #define PIC1_VERI 0x21
   #define PIC2_KOMUT 0xA0
   #define PIC2_VERI 0xA1
   
   static void pic_kur(void) {
	  port_yaz(PIC1_KOMUT, 0x11);
	   port_yaz(PIC2_KOMUT, 0x11);
	   port_yaz(PIC1_VERI, 32);
	   port_yaz(PIC2_VERI, 40);
	   port_yaz(PIC1_VERI, 0x04);
	   port_yaz(PIC2_VERI, 0x02);
	   port_yaz(PIC1_VERI, 0x01);
	   port_yaz(PIC2_VERI, 0x01);
	   port_yaz(PIC1_VERI, 0xFE); /* sadece IRQ0 (timer) acik */
	   port_yaz(PIC2_VERI, 0xFF);
   }
   
   static void pic_eoi_gonder(uint8_t irq_no) {
	   if (irq_no >= 8) port_yaz(PIC2_KOMUT, 0x20);
	   port_yaz(PIC1_KOMUT, 0x20);
   }
	
   /* ============================================================
	  BOLUM 5: PIT (zamanlayici) - kesmelerin calistigini kanitlar
	  ============================================================ */
   #define PIT_KOMUT 0x43
   #define PIT_KANAL0 0x40
   #define PIT_FREKANS 1193182
	
   static volatile uint64_t tik_sayaci = 0;
	
   static void timer_kur(void) {
	   uint32_t bolen = PIT_FREKANS / 100;
	   port_yaz(PIT_KOMUT, 0x36);
	   port_yaz(PIT_KANAL0, bolen & 0xFF);
	   port_yaz(PIT_KANAL0, (bolen >> 8) & 0xFF);
   }
	
   void timer_isleyici(void) {
	   tik_sayaci++;
	   telemetri_tik_isle();
	   if (tik_sayaci % 100 == 0) {
		   serial_yaz("[kernel] canliyim, tik sayisi artiyor\n");
	   }
	   pic_eoi_gonder(0);
   }
	
   
    /* ============================================================
      DOSYA SİSTEMİ BAŞLATMA (Global Alana Taşındı)
      ============================================================ */
   static void dosya_sistemi_baslat(void) {
       sata_cihaz_bilgi_t bilgi;
       if (sata_ahci_cihaz_bilgi_al(0, &bilgi) != SATA_AHCI_SUCCESS) {
           serial_yaz("[epfs] disk cihazi bulunamadi\n");
           return;
       }
       if (epfs_baslat(bilgi.port_no) != epfs_OK) {
           serial_yaz("[epfs] bulunamadi, bicimlendiriliyor\n");
           epfs_bicimlendir(bilgi.port_no);
       } else {
           serial_yaz("[epfs] baglandildi\n");
       }
   }

   /* ============================================================
      BOLUM 7: kernel_main - her seyin baslangic noktasi
      ============================================================ */
   void kernel_main(uint32_t multiboot_addr) {
       serial_kur();
       serial_yaz("EpicilusOS  Start\n");
    
       struct multiboot_info* mb = (struct multiboot_info*)(uintptr_t) multiboot_addr;
       framebuffer_kur(mb);
   
       gfx_init();
       desktop_draw();
    
       pic_kur();
       idt_kur();
       timer_kur();
       
       // Kesmeleri şimdi açıyoruz ki timer ve donanım kesmeleri çalışabilsin
       __asm__ volatile ("sti");

       disk_suruculeri_baslat();
       dosya_sistemi_baslat();
       ai_motoru_baslat();

       serial_yaz("[kernel] EpicilusOS Tamamen Hazir ve Calisiyor\n");

       // Güvenli sonsuz döngü (CPU'yu yormaz, kesme geldikçe uyanır)
       while (1) {
           __asm__ volatile ("hlt");
       }
   }

