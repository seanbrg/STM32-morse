/*
 * main.c — Milestone 2: blink the user LED (LD4 on PA5) with a busy-wait delay.
 *
 * Flow:
 *   1. Switch on GPIOA's clock (RCC_IOPENR).
 *   2. Make PA5 an output (GPIOA_MODER).
 *   3. Forever: toggle the LED (GPIOA_BSRR), then waste time in a loop.
 *
 * The delay loop is deliberately crude. Its timing depends on the CPU
 * clock (12 MHz after reset) AND on how the compiler translates the loop
 * (-O0 vs -O2). Milestone 5 replaces it with a hardware timer.
 */
#include <stdint.h>
#include "gpio.h"

/* Kept from Milestone 1: proves Reset_Handler copied .data correctly. */
volatile uint32_t magic = 0xC0FFEE42;

/* Counts blinks so you can watch it in GDB: `p blink_count`. */
volatile uint32_t blink_count;

/* Roughly how many loop iterations make ~0.5 s at 12 MHz with -O0.
 * Each iteration costs about a dozen instructions (load i, add, store,
 * compare, branch...), so 12,000,000 cycles/s / ~12 ≈ 1,000,000 per second.
 * This is an estimate: time 10 blinks and adjust it. */
#define DELAY_COUNT  500000u

static void delay(uint32_t count)
{
    /* `volatile` forces the compiler to keep every increment of i.
     * Without it, -O2 sees a loop with no visible effect and deletes it,
     * and then the LED toggles so fast it just looks dimly lit. */
    for (volatile uint32_t i = 0; i < count; i++) {
        /* do nothing: just burn CPU cycles */
    }
}

int main(void)
{
    if (magic != 0xC0FFEE42) {
        while (1) { }   /* .data copy failed. Halt in GDB and you'll be here. */
    }

    gpio_porta_enable();                        /* step 1: power on GPIOA */
    gpio_set_mode(LED_PIN, GPIO_MODE_OUTPUT);   /* step 2: PA5 = output   */

    while (1) {                                 /* step 3: blink forever  */
        gpio_toggle(LED_PIN);
        blink_count++;
        delay(DELAY_COUNT);
    }
}
