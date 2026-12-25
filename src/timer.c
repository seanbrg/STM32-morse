/*
 * timer.c — TIM3 driver: a restartable one-shot millisecond timer.
 *
 * The same three-step interrupt pattern as the UART:
 *   1. the peripheral asks    -> TIMER_INTERRUPT_ON_WRAP   (TIM3_DIER.UIE)
 *   2. the NVIC allows        -> INTERRUPT_ENABLE bit 16   (NVIC_ISER, TIM3_IRQn)
 *   3. the handler clears     -> write 0 to TIMER_STATUS_WRAPPED (TIM3_SR.UIF)
 *
 * The driver only provides start, stop and the interrupt; the meaning of each
 * expiry is defined by the Morse sender (morse_timer_tick).
 */
#include "timer.h"
#include "hw.h"     /* readable register names (official ones in regs.h) */
#include "morse.h"  /* morse_timer_tick(): action taken on each expiry */

/* Prescaler: divide 12 MHz down to 1 kHz. The hardware divides by (value + 1):
 *   12,000,000 / (11999 + 1) = 1000 ticks per second */
#define TIMER_PRESCALER_VALUE ((TIMER_CLOCK_HZ / TIMER_TICK_HZ) - 1u)

volatile uint32_t timer_updates;

void timer_init(void)
{
    /* 1. Clock on. TIM3 sits on the APB bus, like USART2. */
    CLOCK_ENABLE_PERIPHERALS |= CLOCK_TIMER3;
    (void)CLOCK_ENABLE_PERIPHERALS;

    /* 2. 1 ms ticks. The prescaler is "buffered" (it only takes effect at the
     *    next update event), so force an update to load it now. That also sets
     *    the wrapped flag, which is cleared to avoid a spurious interrupt. */
    TIMER3_PRESCALER = TIMER_PRESCALER_VALUE;
    TIMER3_FORCE_EVENT = TIMER_FORCE_RELOAD;
    TIMER3_STATUS = ~TIMER_STATUS_WRAPPED;

    /* 3. Interrupt: the peripheral asks, and the NVIC allows (bit 16). */
    TIMER3_INTERRUPTS = TIMER_INTERRUPT_ON_WRAP;
    INTERRUPT_ENABLE = 1u << IRQ_TIMER3;

    /* Not started: the counter stays stopped until timer_start_ms(). */
}

void timer_start_ms(uint32_t ms)
{
    /* Minimum 2 ms. 1 ms would mean PERIOD = 0, and RM0490 (TIMx_ARR) says:
     * "The counter is blocked while the auto-reload value is null". The timer
     * would never wrap and the interrupt would never be raised. */
    if (ms < 2u) {
        ms = 2u;
    }
    if (ms > TIMER_MAX_MS) {
        ms = TIMER_MAX_MS;               /* the 16-bit limit: about 65 s       */
    }

    /* Period first, then restart the count from 0. Resetting the count avoids
     * the case where it is already past a new, shorter period, which would make
     * it run all the way to 65535 before wrapping. */
    TIMER3_PERIOD = ms - 1u;             /* counts 0..ms-1 = ms ticks          */
    TIMER3_COUNT = 0u;
    TIMER3_CONTROL = TIMER_START;        /* no effect if already running       */
}

void timer_stop(void)
{
    TIMER3_CONTROL = 0u;                 /* the counter freezes, so no more wraps */
    TIMER3_STATUS = ~TIMER_STATUS_WRAPPED;
}

/* ---- Interrupt handler -------------------------------------------------
 * Vector table slot 16 + 16 = 32. The name must match startup.c exactly.
 * It fires when the time set by timer_start_ms() has passed.
 */
void TIM3_IRQHandler(void)
{
    if (TIMER3_STATUS & TIMER_STATUS_WRAPPED) {
        /* Clear the flag FIRST, so a late-arriving write cannot make the
         * handler run twice for one event. Write 0 to clear (writing 1 does nothing). */
        TIMER3_STATUS = ~TIMER_STATUS_WRAPPED;
        timer_updates++;

        /* "The current Morse element is over. What's next?" */
        morse_timer_tick();
    }
}
