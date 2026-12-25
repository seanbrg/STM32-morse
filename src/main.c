/*
 * main.c — Milestone 3: blink LD4 (PA5) and report over UART.
 *
 * Open a terminal on the PC first:
 *     picocom -b 115200 /dev/ttyACM0      (exit: Ctrl-A then Ctrl-X)
 * then press the black RESET button (B2) to see the banner.
 *
 * The delay is still a crude busy-wait loop; Milestone 5 replaces it with
 * a hardware timer.
 */
#include <stdint.h>
#include "gpio.h"
#include "uart.h"

/* Kept from Milestone 1: proves Reset_Handler copied .data correctly. */
volatile uint32_t magic = 0xC0FFEE42;

/* Counts blinks: watch it in GDB (`p blink_count`) or in the terminal. */
volatile uint32_t blink_count;

/* About 0.5 s at 12 MHz with -O0 (an estimate: see the Milestone 2 notes). */
#define DELAY_COUNT  500000u

static void delay(uint32_t count)
{
    for (volatile uint32_t i = 0; i < count; i++) {
        /* burn CPU cycles */
    }
}

int main(void)
{
    if (magic != 0xC0FFEE42) {
        while (1) { }   /* .data copy failed. Halt in GDB and you'll be here. */
    }

    gpio_porta_enable();
    gpio_set_mode(LED_PIN, GPIO_MODE_OUTPUT);

    uart_init();
    uart_puts("\n=== STM32C031 Morse transmitter ===\n");
    uart_puts("Milestone 3: UART TX working\n");

    while (1) {
        gpio_toggle(LED_PIN);
        blink_count++;

        uart_puts("blink ");
        uart_put_u32(blink_count);
        uart_puts("\n");

        delay(DELAY_COUNT);
    }
}
