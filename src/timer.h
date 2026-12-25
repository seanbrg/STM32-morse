/*
 * timer.h — TIM3 as a periodic interrupt (Milestone 5).
 *
 * The timer ticks once per millisecond and interrupts every `period_ms` ticks.
 * For now the interrupt toggles the LED. In Milestone 6 it will drive the
 * Morse dot/dash/gap timing instead.
 */
#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

/* TIM3's input clock is PCLK = 12 MHz after reset (the same clock as USART2). */
#define TIMER_CLOCK_HZ 12000000u
#define TIMER_TICK_HZ  1000u            /* 1 tick = 1 ms */

/* Updated by the timer interrupt: `p timer_updates` in GDB. */
extern volatile uint32_t timer_updates;

void timer_init(uint32_t period_ms);    /* 1..65536 ms (ARR is 16-bit)      */
void timer_set_period(uint32_t period_ms);

#endif /* TIMER_H */
