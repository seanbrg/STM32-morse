/*
 * timer.h — TIM3 as a restartable one-shot millisecond timer.
 *
 * The timer ticks once per millisecond. timer_start_ms(n) means "interrupt me
 * in n ms". Each time it fires, the handler calls morse_timer_tick(), which
 * decides the next Morse element and restarts the timer for that element's length.
 */
#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

/* TIM3's input clock is PCLK = 12 MHz after reset (the same clock as USART2). */
#define TIMER_CLOCK_HZ 12000000u
#define TIMER_TICK_HZ  1000u            /* 1 tick = 1 ms */
#define TIMER_MAX_MS   65536u           /* TIMER3_PERIOD is 16-bit         */

/* Counts timer interrupts: `p timer_updates` in GDB. */
extern volatile uint32_t timer_updates;

void timer_init(void);                  /* configure without starting      */
void timer_start_ms(uint32_t ms);       /* (re)start: interrupt in `ms` ms (min 2) */
void timer_stop(void);                  /* stop counting, so no more interrupts */

#endif /* TIMER_H */
