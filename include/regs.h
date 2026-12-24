/*
 * regs.h — hand-written register definitions for the STM32C031C6.
 *
 * Every value here comes from RM0490 Rev 6 (the STM32C0 reference manual).
 * There's no HAL or CMSIS: this file is the only "library" we have.
 *
 * HOW A REGISTER MACRO WORKS
 * --------------------------
 *   #define GPIOA_BSRR  REG32(GPIOA_BASE + 0x18)
 *
 *   GPIOA_BASE + 0x18            -> a number: the register's address, 0x50000018
 *   (volatile uint32_t *) ...    -> "treat that number as a pointer to a 32-bit value"
 *   *( ... )                     -> "the value stored at that address"
 *
 * So `GPIOA_BSRR = 1u << 5;` compiles to one store instruction to 0x50000018.
 *
 * WHY `volatile`?
 *   It tells the compiler this memory is hardware and can change, or have side
 *   effects, outside the program's control. Without it, the optimiser may merge,
 *   reorder or delete accesses it thinks are pointless, such as two writes in a
 *   row to the same address, which is exactly what blinking an LED looks like.
 *
 * WHY `1u` AND NOT `1`?
 *   `1 << 31` on a signed int is undefined behaviour in C. The `u` suffix
 *   makes it unsigned, so every shift is well defined. It's a good habit for
 *   bit masks.
 */
#ifndef REGS_H
#define REGS_H

#include <stdint.h>

#define REG32(addr)  (*(volatile uint32_t *)(addr))

/* ======================================================================
 * RCC: reset and clock control.                RM0490 §6, base 0x4002 1000
 * Controls the clock, and so the power, of every peripheral. All
 * peripherals start with their clock OFF after reset.
 * ====================================================================== */
#define RCC_BASE        0x40021000u

/* RCC_IOPENR: I/O port clock enable register.   §6.4.12, offset 0x34
 * One bit per GPIO port. 1 = clock on (port works), 0 = off (port ignores writes). */
#define RCC_IOPENR      REG32(RCC_BASE + 0x34)
#define RCC_IOPENR_GPIOAEN   (1u << 0)
#define RCC_IOPENR_GPIOBEN   (1u << 1)
#define RCC_IOPENR_GPIOCEN   (1u << 2)   /* needed later for the user button on PC13 */

/* ======================================================================
 * GPIOA: general-purpose I/O, port A.          RM0490 §8, base 0x5000 0000
 * Connected to the core through the fast IOPORT bus, not APB, which is
 * why its address looks different from the other peripherals' 0x4xxx_xxxx.
 * ====================================================================== */
#define GPIOA_BASE      0x50000000u

/* MODER: mode register.                         §8.5.1, offset 0x00
 * 2 bits per pin; pin n uses bits [2n+1 : 2n].
 *   00 = input   01 = output   10 = alternate function   11 = analog
 * Reset value for port A is 0xEBFF FFFF: nearly everything is analog (11).
 * PA13/PA14 are the SWD debug pins GDB is using, so don't reconfigure them! */
#define GPIOA_MODER     REG32(GPIOA_BASE + 0x00)

/* ODR: output data register.                    §8.5.6, offset 0x14
 * Bit n = current output level of pin n. It can be read to see the state.
 * Writing it means read-modify-write, so prefer BSRR for changing pins. */
#define GPIOA_ODR       REG32(GPIOA_BASE + 0x14)

/* BSRR: bit set/reset register.                 §8.5.7, offset 0x18, write-only
 *   Bits 15:0  BSn: writing 1 sets pin n HIGH
 *   Bits 31:16 BRn: writing 1 sets pin n LOW   (bit 16+n)
 *   Writing 0 does nothing, so you can change one pin without touching others.
 *   It's a single write with no read, so it's atomic (safe even with interrupts). */
#define GPIOA_BSRR      REG32(GPIOA_BASE + 0x18)

#endif /* REGS_H */
