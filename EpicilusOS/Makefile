# EpicilusOS 1.0 Beta 1 — Makefile
# x86_64 bare-metal OS derleme ve ISO olusturma

# Toolchain (x86_64-elf cross-compiler)
CC      ?= x86_64-elf-gcc
AS      ?= x86_64-elf-as
LD      ?= x86_64-elf-ld
OBJCOPY ?= x86_64-elf-objcopy
GRUB    ?= grub-mkrescue
XORRISO ?= xorriso

# Mimari bayraklar (bare-metal, x86_64, no standard library)
CFLAGS  = -std=gnu11 -ffreestanding -fno-builtin -fno-exceptions \
          -fno-leading-underscore -Wall -Wextra -O2 -m64 \
          -I. -Iinclude -IAether_GUI -IApps -Idrivers \
          -Ikernel -Ikernel/IDT -Ikernel/Scheduler \
          -Idrivers/Battery -Idrivers/Disk/M2_NVME -Idrivers/Disk/Sata_Ahci \
          -Idrivers/Input/Klavye -Idrivers/Input/Mouse -Idrivers/USB_Driver \
          -Idrivers/Video -Ifile_system -IGraphics
ASFLAGS = -f elf64
LDFLAGS = -T linker.ld -nostdlib -static -z max-page-size=0x1000

# Kaynak dosyaları
KERNEL_SRCS  = kernel/Kernel.c \
               kernel/IDT/idt.c \
               kernel/Scheduler/Scheduler.c \
               drivers/Battery/battery_driver.c \
               drivers/Disk/M2_NVME/M2_NVME_Driver.c \
               drivers/Disk/Sata_Ahci/Sata_Ahci_Driver.c \
               drivers/Input/Klavye/keyboard_driver.c \
               drivers/Input/Mouse/mouse_driver.c \
               drivers/USB_Driver/usb_driver.c \
               drivers/Video/framebuffer.c \
               file_system/EpFS.c \
               file_system/Epfs_disk_nvme.c \
               Graphics/graphics_api.c \
               Aether_GUI/boot_logo.c \
               Aether_GUI/Cursor/cursor.c \
               Aether_GUI/Desktop/DesktopWallpaper.c \
               Aether_GUI/Desktop/taskbar.c \
               Aether_GUI/Setup/setup.c \
               Aether_GUI/Setup/setup_kontrol.c \
               Aether_GUI/WindowsManager/WindowManager.c \
               APPS/file_expolerer.c \
               APPS/settings.c

ASM_SRCS     = boot/boot.s

# Nesne dosyaları
OBJ = $(KERNEL_SRCS:.c=.o) $(ASM_SRCS:.s=.o)

# Hedefler
.PHONY: all clean iso run

all: EpicilusOS.bin

# Kernel binary'si
EpicilusOS.bin: $(OBJ) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJ)

# .c -> .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# .s -> .o
%.o: %.s
	$(AS) $(ASFLAGS) $< -o $@

# ISO imaji (GRUB2 ile multiboot)
iso: EpicilusOS.bin
	mkdir -p iso_root/boot/grub
	cp EpicilusOS.bin iso_root/boot/
	echo 'set timeout=0' > iso_root/boot/grub/grub.cfg
	echo 'set default=0' >> iso_root/boot/grub/grub.cfg
	echo '' >> iso_root/boot/grub/grub.cfg
	echo 'menuentry "EpicilusOS" {' >> iso_root/boot/grub/grub.cfg
	echo '  multiboot /boot/EpicilusOS.bin' >> iso_root/boot/grub/grub.cfg
	echo '  boot' >> iso_root/boot/grub/grub.cfg
	echo '}' >> iso_root/boot/grub/grub.cfg
	$(GRUB) -o EpicilusOS.iso iso_root/

# QEMU ile calistirma (opsiyonel)
run: iso
	qemu-system-x86_64 -cdrom EpicilusOS.iso -m 512 -d guest_errors

# Temizle
clean:
	rm -f $(OBJ) EpicilusOS.bin EpicilusOS.iso
	rm -rf iso_root