# EpicilusOS x86_64 Linker Script
# GRUB Multiboot2 yukleme icin 1MB'lik offset

OUTPUT_FORMAT("elf64-x86-64", "elf64-x86-64", "elf64-x86-64")
ENTRY(_start)

SECTIONS
{
  /* Multiboot header 1MB'luk alanda baslar */
  . = 1M;

  .multiboot : ALIGN(4K)
  {
    *(.multiboot)
  }

  .text : ALIGN(4K)
  {
    *(.text)
  }

  .rodata : ALIGN(4K)
  {
    *(.rodata)
  }

  .data : ALIGN(4K)
  {
    *(.data)
  }

  .bss : ALIGN(4K)
  {
    *(.bss)
    *(COMMON)
  }

  /DISCARD/ :
  {
    *(.comment)
    *(.note*)
  }
}