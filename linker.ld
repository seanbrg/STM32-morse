/*
 * linker.ld — memory map for the STM32C031C6 (NUCLEO-C031C6)
 *
 * The linker's job: take the sections the compiler produced (.text, .data, .bss,
 * ...) from every object file and decide WHERE in the chip's address space each
 * one lives. On a PC the OS loader does part of this; here, nobody helps us.
 *
 * Verify the sizes in the datasheet (DS13867, "Memory mapping"):
 *   Flash: 32 KiB starting at 0x0800_0000
 *   SRAM : 12 KiB starting at 0x2000_0000
 */

/* Tells the ELF (and GDB) where execution starts. The *hardware* doesn't read
   this — the CPU fetches the reset vector from address 0 (aliased to flash). */
ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 32K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 12K
}

/* The stack grows DOWN on Cortex-M, so the initial stack pointer is the
   address just past the end of RAM. This becomes word 0 of the vector table. */
_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    /* Vector table MUST be first in flash: on reset the core reads
       word 0 -> initial SP, word 1 -> address of Reset_Handler.
       KEEP() stops --gc-sections from discarding it (nothing "references" it). */
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > FLASH

    /* Code */
    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        . = ALIGN(4);
    } > FLASH

    /* Constants (string literals, const tables — e.g. your Morse table later) */
    .rodata :
    {
        . = ALIGN(4);
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    /* Initialised globals, e.g. `uint32_t x = 42;`
       They must live in RAM at run time (they're writable), but their INITIAL
       values must survive power-off, so they're stored in flash.
         VMA (run address)  = RAM      (the "> RAM" part)
         LMA (load address) = FLASH    (the "AT> FLASH" part)
       Reset_Handler copies LMA -> VMA before main() runs. */
    _sidata = LOADADDR(.data);      /* where the initial values sit in flash */
    .data :
    {
        . = ALIGN(4);
        _sdata = .;                 /* start of .data in RAM */
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;                 /* end of .data in RAM */
    } > RAM AT> FLASH

    /* Zero-initialised globals, e.g. `uint32_t counter;`
       Takes NO space in flash — Reset_Handler just zeroes this RAM range. */
    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /* Sanity check: leave at least 1 KiB between end of .bss and top of RAM
       for the stack. The link fails if globals eat too much RAM. */
    ASSERT(_ebss + 1K <= _estack, "Not enough RAM left for the stack")
}
