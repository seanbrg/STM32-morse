/*
 * timer.c — TIM3 periodic interrupt.
 *
 * The same three-step interrupt pattern as the USART in Milestone 4:
 *   1. the peripheral asks    -> TIM3_DIER.UIE
 *   2. the NVIC allows        -> NVIC_ISER bit 16 (TIM3_IRQn)
 *   3. the handler clears     -> write 0 to TIM3_SR.UIF
 */
#include "timer.h"
#include "gpio.h"
#include "regs.h"

/* PSC: divide 12 MHz down to 1 kHz. The hardware divides by PSC + 1, hence the -1:
 *   12,000,000 / (11999 + 1) = 1000 ticks per second */
#define TIMER_PSC_VALUE ((TIMER_CLOCK_HZ / TIMER_TICK_HZ) - 1u)

volatile uint32_t timer_updates;

void timer_init(uint32_t period_ms)
{
    /* 1. Clock on. TIM3 sits on the APB bus, like USART2. */
    RCC_APBENR1 |= RCC_APBENR1_TIM3EN;
    (void)RCC_APBENR1;

    /* 2. Timing. With 1 ms ticks, ARR = period_ms - 1 because the counter
     *    counts 0..ARR, which is ARR + 1 ticks. For 500 ms: ARR = 499. */
    TIM3_PSC = TIMER_PSC_VALUE;
    TIM3_ARR = period_ms - 1u;

    /* 3. Load PSC now. PSC is "buffered": a new value only takes effect at
     *    the NEXT update event. Without this, the very first period would
     *    run with PSC = 0 (12 MHz) and end after a few microseconds.
     *    UG forces an update immediately, which also sets UIF, so clear it, or we'd
     *    get one bogus interrupt the moment the interrupt is enabled. */
    TIM3_EGR = TIM_EGR_UG;
    TIM3_SR = ~TIM_SR_UIF;

    /* 4. Interrupt: the peripheral asks (UIE), and the NVIC allows (bit 16). */
    TIM3_DIER = TIM_DIER_UIE;
    NVIC_ISER = 1u << TIM3_IRQn;

    /* 5. Start counting. From here on the hardware keeps time by itself. */
    TIM3_CR1 = TIM_CR1_CEN;
}

void timer_set_period(uint32_t period_ms)
{
    /* Without ARR buffering (ARPE = 0, the default) a new ARR takes effect
     * immediately. Caveat: if the counter is already past the new value, it
     * counts all the way to 65535 and wraps before the next update. Milestone 6
     * restarts the counter for each Morse element, which avoids that. */
    TIM3_ARR = period_ms - 1u;
}

/* ---- Interrupt handler -------------------------------------------------
 * Vector table slot 16 + 16 = 32. The name must match startup.c exactly.
 * It runs every `period_ms` milliseconds, exactly, whatever main is doing.
 */
void TIM3_IRQHandler(void)
{
    if (TIM3_SR & TIM_SR_UIF) {
        /* Clear the flag FIRST. Writing a peripheral register takes a few cycles
         * to travel across the bus. If we cleared it as the LAST instruction, the
         * handler could return before the clear landed, the NVIC would still see
         * UIF set, and the handler would run a second time for the same event. */
        TIM3_SR = ~TIM_SR_UIF;

        gpio_toggle(LED_PIN);
        timer_updates++;
    }
}
