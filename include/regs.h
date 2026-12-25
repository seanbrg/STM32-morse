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

#define REG32(addr) (*(volatile uint32_t *)(addr))

/* ======================================================================
 * RCC: reset and clock control.                RM0490 §6, base 0x4002 1000
 * Controls the clock, and so the power, of every peripheral. All
 * peripherals start with their clock OFF after reset.
 * ====================================================================== */
#define RCC_BASE 0x40021000u

/* RCC_IOPENR: I/O port clock enable register.   §6.4.12, offset 0x34
 * One bit per GPIO port. 1 = clock on (port works), 0 = off (port ignores writes). */
#define RCC_IOPENR REG32(RCC_BASE + 0x34)
#define RCC_IOPENR_GPIOAEN (1u << 0)
#define RCC_IOPENR_GPIOBEN (1u << 1)
#define RCC_IOPENR_GPIOCEN (1u << 2) /* needed later for the user button on PC13 */

/* RCC_APBENR1: APB peripheral clock enable register 1.   §6.4.14, offset 0x3C
 * GPIO sits on the IOPORT bus (above), but most peripherals, including USART2
 * and TIM3, sit on the APB bus and are switched on here instead. */
#define RCC_APBENR1 REG32(RCC_BASE + 0x3C)
#define RCC_APBENR1_USART2EN (1u << 17)
#define RCC_APBENR1_TIM3EN (1u << 1)

/* ======================================================================
 * GPIOA: general-purpose I/O, port A.          RM0490 §8, base 0x5000 0000
 * Connected to the core through the fast IOPORT bus, not APB, which is
 * why its address looks different from the other peripherals' 0x4xxx_xxxx.
 * ====================================================================== */
#define GPIOA_BASE 0x50000000u

/* MODER: mode register.                         §8.5.1, offset 0x00
 * 2 bits per pin; pin n uses bits [2n+1 : 2n].
 *   00 = input   01 = output   10 = alternate function   11 = analog
 * Reset value for port A is 0xEBFF FFFF: nearly everything is analog (11).
 * PA13/PA14 are the SWD debug pins GDB is using, so don't reconfigure them! */
#define GPIOA_MODER REG32(GPIOA_BASE + 0x00)

/* ODR: output data register.                    §8.5.6, offset 0x14
 * Bit n = current output level of pin n. It can be read to see the state.
 * Writing it means read-modify-write, so prefer BSRR for changing pins. */
#define GPIOA_ODR REG32(GPIOA_BASE + 0x14)

/* BSRR: bit set/reset register.                 §8.5.7, offset 0x18, write-only
 *   Bits 15:0  BSn: writing 1 sets pin n HIGH
 *   Bits 31:16 BRn: writing 1 sets pin n LOW   (bit 16+n)
 *   Writing 0 does nothing, so you can change one pin without touching others.
 *   It's a single write with no read, so it's atomic (safe even with interrupts). */
#define GPIOA_BSRR REG32(GPIOA_BASE + 0x18)

/* AFRL / AFRH: alternate function low/high registers.   §8.5.9 / §8.5.10
 * When a pin's MODER is 10 (alternate function), these choose WHICH
 * peripheral drives it. 4 bits per pin, value 0..7 = AF0..AF7.
 *   AFRL (offset 0x20): pins 0..7,  pin n uses bits [4n+3 : 4n]
 *   AFRH (offset 0x24): pins 8..15, pin n uses bits [4(n-8)+3 : 4(n-8)]
 * The AF number for each pin/peripheral pair comes from the DATASHEET's
 * "alternate function" table: PA2 AF1 = USART2_TX, PA3 AF1 = USART2_RX. */
#define GPIOA_AFRL REG32(GPIOA_BASE + 0x20)
#define GPIOA_AFRH REG32(GPIOA_BASE + 0x24)

/* ======================================================================
 * USART2: universal synchronous/asynchronous receiver transmitter.
 *                                              RM0490 §26, base 0x4000 4400
 * Its TX/RX pins (PA2/PA3) are wired to the ST-LINK, which shows up on
 * the PC as /dev/ttyACM0 (the "virtual COM port").
 * ====================================================================== */
#define USART2_BASE 0x40004400u

/* CR1: control register 1.                      §26.8.1, offset 0x00
 * Most format settings in CR1 (word length, parity, oversampling) can only
 * be changed while UE = 0, so configure everything first and set UE last. */
#define USART2_CR1 REG32(USART2_BASE + 0x00)
#define USART_CR1_UE (1u << 0)     /* USART enable: master on/off switch          */
#define USART_CR1_RE (1u << 2)     /* receiver enable                             */
#define USART_CR1_TE (1u << 3)     /* transmitter enable                          */
#define USART_CR1_RXNEIE (1u << 5) /* RX-not-empty interrupt enable (Milestone 4) */

/* BRR: baud rate register.                      §26.8.5, offset 0x0C
 * With oversampling by 16 (the default): BRR = clock / baud. */
#define USART2_BRR REG32(USART2_BASE + 0x0C)

/* ISR: interrupt and status register.           §26.8.9, offset 0x1C, read-only
 * Status flags that the hardware sets and clears. We POLL these (read them in a loop). */
#define USART2_ISR REG32(USART2_BASE + 0x1C)
#define USART_ISR_ORE (1u << 3)  /* overrun: a byte arrived before RDR was read        */
#define USART_ISR_RXNE (1u << 5) /* a received byte is waiting in RDR (M4)             */
#define USART_ISR_TC (1u << 6)   /* transmission complete: last bit has left the pin   */
#define USART_ISR_TXE (1u << 7)  /* TDR empty: safe to write the next byte             */

/* RDR / TDR: receive / transmit data registers.  §26.8.12 / §26.8.13
 * Writing TDR starts sending a byte. Reading RDR takes a received byte. */
#define USART2_RDR REG32(USART2_BASE + 0x24)
#define USART2_TDR REG32(USART2_BASE + 0x28)

/* ICR: interrupt flag clear register.           §26.8.11, offset 0x20, write-only
 * Some ISR flags can't be cleared by reading. You clear them by writing 1 to
 * the matching bit here. ORE is one of them, and while it stays set it keeps
 * re-triggering the RX interrupt. */
#define USART2_ICR REG32(USART2_BASE + 0x20)
#define USART_ICR_ORECF (1u << 3) /* write 1: clear the overrun flag */

/* ======================================================================
 * TIM3: general-purpose timer (16-bit).        RM0490 §18, base 0x4000 0400
 * A hardware counter. Its input clock (12 MHz) goes through a prescaler, and
 * the counter counts the slowed-down ticks from 0 up to ARR, then wraps to 0
 * and sets UIF (the "update event"). That counting happens in hardware, so the
 * timing is exact no matter what the CPU is doing.
 *
 *   12 MHz ─► PSC (÷ PSC+1) ─► tick ─► CNT: 0,1,2..ARR ─► wrap: UIF=1 ─► IRQ 16
 *
 *   period = (PSC + 1) * (ARR + 1) / 12,000,000 seconds
 * ====================================================================== */
#define TIM3_BASE 0x40000400u

/* CR1: control register 1.                      §18.4.1, offset 0x00 */
#define TIM3_CR1 REG32(TIM3_BASE + 0x00)
#define TIM_CR1_CEN (1u << 0) /* counter enable: 1 = counting, 0 = stopped */

/* DIER: DMA/interrupt enable register.          offset 0x0C */
#define TIM3_DIER REG32(TIM3_BASE + 0x0C)
#define TIM_DIER_UIE (1u << 0) /* request an interrupt on every update event */

/* SR: status register.                          offset 0x10
 * The flags are "rc_w0": the hardware sets them, and you clear one by writing 0
 * to it. Writing 1 has no effect, so `TIM3_SR = ~TIM_SR_UIF;` clears
 * ONLY UIF and leaves any other flag alone. */
#define TIM3_SR REG32(TIM3_BASE + 0x10)
#define TIM_SR_UIF (1u << 0) /* update interrupt flag: the counter wrapped */

/* EGR: event generation register.               offset 0x14, write-only
 * Writing UG forces an update event by software: the counter restarts and the
 * PSC/ARR values are loaded into the "real" (shadow) registers right away.
 * Side effect: it also sets UIF, so clear UIF afterwards. */
#define TIM3_EGR REG32(TIM3_BASE + 0x14)
#define TIM_EGR_UG (1u << 0)

/* CNT / PSC / ARR: counter, prescaler, auto-reload.  offsets 0x24 / 0x28 / 0x2C
 * All 16-bit on TIM3 (0..65535).
 *   PSC: the timer clock is divided by (PSC + 1)
 *   ARR: the counter counts 0..ARR, so the period is (ARR + 1) ticks */
#define TIM3_CNT REG32(TIM3_BASE + 0x24)
#define TIM3_PSC REG32(TIM3_BASE + 0x28)
#define TIM3_ARR REG32(TIM3_BASE + 0x2C)

/* ======================================================================
 * NVIC: nested vectored interrupt controller.   PM0223 (Cortex-M0+ manual)
 * Part of the Arm CPU core itself, not an ST peripheral, so its address is
 * the same on every Cortex-M0+ chip. It decides which interrupts may reach
 * the CPU. A peripheral raising an interrupt does nothing unless its line
 * is enabled here too.
 * ====================================================================== */

/* ISER: interrupt set-enable register, 0xE000 E100.
 * Bit n = IRQ n. Writing 1 enables that IRQ, and writing 0 has NO effect,
 * so `NVIC_ISER = 1u << n;` is safe and doesn't disable the others.
 * (Disabling goes through the separate ICER register at 0xE000 E180.) */
#define NVIC_ISER REG32(0xE000E100u)

/* IRQ numbers: position in the vector table minus 16 (RM0490 vector table). */
#define TIM3_IRQn 16u
#define USART2_IRQn 28u

#endif /* REGS_H */
