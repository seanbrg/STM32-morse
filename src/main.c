/*
 * main.c — Milestone 4: interrupt-driven UART receive with echo.
 *
 * Open a terminal:   picocom -b 115200 /dev/ttyACM0   (exit: Ctrl-A Ctrl-X)
 * Type: every character comes back (echo) while LD4 keeps blinking.
 *
 * WHAT CHANGED SINCE MILESTONE 3
 * The old loop spent ~0.5 s stuck inside delay(), and nothing else could happen
 * during that time. Now the main loop never blocks. Each pass it:
 *   1. empties whatever the ISR has put in the receive buffer (echoing it), then
 *   2. counts one "tick", and toggles the LED every BLINK_LOOPS passes.
 * Characters arrive by INTERRUPT at any moment, even in the middle of step 2.
 * The ISR stores them, and step 1 picks them up on the next pass.
 *
 * Counting loop passes is still a crude way to keep time. Milestone 5 replaces
 * it with a hardware timer.
 */
#include <stdint.h>
#include "gpio.h"
#include "uart.h"

/* Kept from Milestone 1: proves Reset_Handler copied .data correctly. */
volatile uint32_t magic = 0xC0FFEE42;

/* Counters you can inspect in GDB: `p blink_count`, `p rx_count`. */
volatile uint32_t blink_count;
volatile uint32_t rx_count;

/* Main-loop passes between LED toggles. One pass with an empty buffer costs
 * a few dozen cycles at -O0, so this gives roughly 0.5 s at 12 MHz. It's a rough
 * estimate; tune it by eye. */
#define BLINK_LOOPS 60000u

static void echo(uint8_t c)
{
    /* Pressing Enter in picocom sends '\r' only. Turn it into a full new line. */
    if (c == '\r')
    {
        uart_puts("\n");
    }
    else
    {
        uart_putc((char)c);
    }
}

int main(void)
{
    if (magic != 0xC0FFEE42)
    {
        while (1)
        {
        } /* .data copy failed. Halt in GDB and you'll be here. */
    }

    gpio_porta_enable();
    gpio_set_mode(LED_PIN, GPIO_MODE_OUTPUT);

    uart_init(); /* from here on, received bytes arrive by interrupt */
    uart_puts("\n=== STM32C031 Morse transmitter ===\n");
    uart_puts("Milestone 4: type something, it will be echoed back\n> ");

    uint32_t loops = 0;
    uint8_t c;
    char message[64];
    uint32_t len = 0;

    while (1)
    {
        /* 1. Drain the receive buffer. `while`, not `if`: if several bytes
         *    arrived (a paste), handle all of them now. */

        while (uart_getc(&c))
        {
            if (c == '\r')
            {                        // end of a word
                message[len] = '\0'; // terminate the string
                uart_puts("\nmessage: ");
                uart_puts(message);
                uart_puts(" (");
                uart_put_u32(len);
                uart_puts(" letters)\n");
                len = 0; // start the next word
            }
            else if (len < sizeof(message) - 1)
            {
                message[len++] = (char)c; // add the letter to the message
                echo((char)c);            // show the letter as you type it
            }
        }

        /* 2. Software "timer" for the LED. It doesn't block: one count per pass. */
        if (++loops >= BLINK_LOOPS)
        {
            loops = 0;
            gpio_toggle(LED_PIN);
            blink_count++;
        }
    }
}
