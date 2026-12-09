/* boot.s
   EpicilusOS - GRUB Multiboot 2 baslangici.
   32-bit baslangictan 64-bit long mode'a gecis.
*/

.set ALIGN,    1<<0
.set MEMINFO,  1<<1

.section .multiboot
.align 8
multiboot_header:
    .long 0xE85250D6            /* Multiboot 2 magic */
    .long 0                     /* Architecture: i386 (32-bit) */
    .long multiboot_header_end - multiboot_header
    .long -(0xE85250D6 + 0 + (multiboot_header_end - multiboot_header))

    /* Framebuffer tag (optional) */
    .align 8
    .short 5                    /* MB2_TAG_TYPE_FRAMEBUFFER */
    .short 0                    /* flags */
    .long 20                    /* size */
    .long 1024                  /* width */
    .long 768                   /* height */
    .long 32                    /* depth */

    /* End tag */
    .align 8
    .short 0                    /* MB2_TAG_TYPE_END */
    .short 0
    .long 8
multiboot_header_end:

.section .bss
.align 16

stack_bottom:
.skip 16384
stack_top:

multiboot_info_ptr:
.skip 4

.align 4096
pml4_tablo:
.skip 4096

pdpt_tablo:
.skip 4096

pd_tablo:
.skip 4096

.section .text
.code32
.global _start
.type _start, @function

_start:
    cli
    mov $stack_top, %esp

    /* Multiboot bilgi adresini sakla */
    mov %ebx, multiboot_info_ptr

    /* Sayfalama tablolarini temizle */
    mov $pml4_tablo, %edi
    xor %eax, %eax
    mov $(4096 * 3 / 4), %ecx
    rep stosl

    /* PML4 -> PDPT */
    mov $pdpt_tablo, %eax
    or $0x3, %eax
    mov %eax, pml4_tablo

    /* PDPT -> PD */
    mov $pd_tablo, %eax
    or $0x3, %eax
    mov %eax, pdpt_tablo

    /* Ilk 1 GiB icin 2 MiB sayfalar */
    mov $pd_tablo, %edi
    xor %ebx, %ebx
    mov $512, %ecx

doldur_pd:
    mov %ebx, %eax
    or $0x83, %eax
    mov %eax, (%edi)
    mov $0, 4(%edi)

    add $0x200000, %ebx
    add $8, %edi
    loop doldur_pd

    /* PML4 adresini CR3'e yukle */
    mov $pml4_tablo, %eax
    mov %eax, %cr3

    /* PAE etkinlestir */
    mov %cr4, %eax
    or $0x20, %eax
    mov %eax, %cr4

    /* Long mode etkinlestir */
    mov $0xC0000080, %ecx
    rdmsr
    or $0x100, %eax
    wrmsr

    /* Paging etkinlestir */
    mov %cr0, %eax
    or $0x80000000, %eax
    mov %eax, %cr0

    lgdt gdt64_pointer
    ljmp $0x08, $long_mode_giris

.section .rodata
.align 16

gdt64:
    .quad 0
    .quad 0x00209A0000000000
    .quad 0x0000920000000000

gdt64_pointer:
    .word gdt64_end - gdt64 - 1
    .long gdt64
gdt64_end:

.section .text
.code64

.extern kernel_main

long_mode_giris:
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss

    /* Stack hizalamasi */
    and $-16, %rsp

    /* Multiboot bilgi adresini ilk parametreye aktar */
    mov multiboot_info_ptr(%rip), %edi

    call kernel_main

    cli

1:
    hlt
    jmp 1b

.size _start, . - _start