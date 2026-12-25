/*
 * linker.ld — memory map for the STM32C031C6 (NUCLEO-C031C6)
 *
 * Places the sections produced by the compiler (.text, .rodata, .data, .bss)
 * at their addresses in the device memory map and defines the symbols used
 * by the start-up code in startup.c.
 *
 * Memory sizes (DS13867, "Memory mapping"):
 *   Flash: 32 KiB starting at 0x0800_0000
 *   SRAM : 12 KiB starting at 0x2000_0000
 */

/* Entry point recorded in the ELF for tools such as GDB. The hardware does not
   use it: the core fetches the reset vector from address 0 (aliased to flash). */
ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 32K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 12K
}

/* The Cortex-M stack grows downwards, so the initial stack pointer is the
   address just past the end of RAM. It is stored as word 0 of the vector table. */
_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    /* The vector table must be first in flash: at reset the core loads
       word 0 as the initial SP and word 1 as the Reset_Handler address.
       KEEP() prevents --gc-sections from discarding it, as no code references it. */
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

    /* Read-only data: string literals and const tables (e.g. the Morse code table) */
    .rodata :
    {
        . = ALIGN(4);
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    /* Initialised globals, e.g. `uint32_t x = 42;`
       They are writable, so they reside in RAM at run time, while their initial
       values must persist without power, so they are stored in flash.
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
       Occupies no flash: Reset_Handler zeroes this RAM range at start-up. */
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

    /* Reserve at least 1 KiB between the end of .bss and the top of RAM for
       the stack. The link fails if static data leaves less than that. */
    ASSERT(_ebss + 1K <= _estack, "Not enough RAM left for the stack")
}
