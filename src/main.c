/*
 * main.c — Milestone 5: hardware timer for the LED, sleep when idle.
 *
 * Open a terminal:   picocom -b 115200 /dev/ttyACM0   (exit: Ctrl-A Ctrl-X)
 * Type a message and press Enter; LD4 blinks at exactly 1 Hz the whole time.
 *
 * WHAT CHANGED SINCE MILESTONE 4
 * - The LED is no longer timed by counting loop passes. TIM3 interrupts every
 *   500 ms (exactly), and its handler toggles the LED. See timer.c.
 * - main contains NO timing code at all. It handles UART input, then puts the
 *   CPU to sleep with `wfi` until the next interrupt (a received byte or a
 *   timer tick) wakes it up.
 *
 * Everything is now driven by interrupts:
 *     USART2 IRQ ──► ring buffer ──► main (collects the message)
 *     TIM3 IRQ   ──► toggles the LED every 500 ms
 *     main       ──► sleeps (wfi) whenever there's nothing to do
 */
#include <stdint.h>
#include "gpio.h"
#include "timer.h"
#include "uart.h"

/* Kept from Milestone 1: proves Reset_Handler copied .data correctly. */
volatile uint32_t magic = 0xC0FFEE42;

/* Counters you can inspect in GDB: `p rx_count`, `p wakeups`, `p timer_updates`. */
volatile uint32_t rx_count;
volatile uint32_t wakeups;

#define LED_PERIOD_MS 500u   /* toggle every 500 ms → one full blink per second */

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

/* Sleep until an interrupt arrives, WITHOUT missing one that arrives just before.
 *
 * The naive version has a race:
 *     if (!uart_rx_pending())   // buffer empty...
 *         <-- a byte arrives HERE: the ISR runs and stores it -->
 *         wfi;                  // ...sleep anyway: the byte waits up to 500 ms
 *
 * The fix: disable interrupts (cpsid i), check, then wfi. A pending interrupt
 * still WAKES the CPU from wfi even while interrupts are disabled; it just
 * doesn't run its handler yet. After cpsie i, the handler runs immediately.
 * So no byte can slip in between the check and the sleep. */
static void sleep_until_interrupt(void)
{
    __asm volatile("cpsid i" ::: "memory");   /* PRIMASK = 1: hold off interrupts  */
    if (!uart_rx_pending())
    {
        __asm volatile("wfi");                /* sleep until an interrupt is pending */
    }
    __asm volatile("cpsie i" ::: "memory");   /* PRIMASK = 0: pending handler runs now */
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

    uart_init();                  /* received bytes now arrive by interrupt   */
    timer_init(LED_PERIOD_MS);    /* the LED now blinks by interrupt          */

    uart_puts("\n=== STM32C031 Morse transmitter ===\n");
    uart_puts("Milestone 5: LED timed by TIM3. Type a message + Enter\n> ");

    uint8_t c;
    char message[64];
    uint32_t len = 0;

    while (1)
    {
        /* 1. Drain the receive buffer (everything the USART ISR stored). */
        while (uart_getc(&c))
        {
            rx_count++;
            if (c == '\r')
            {                        /* Enter: end of the message */
                message[len] = '\0'; /* terminate the string */
                uart_puts("\nmessage: ");
                uart_puts(message);
                uart_puts(" (");
                uart_put_u32(len);
                uart_puts(" letters)\n> ");
                len = 0;             /* start the next message */
            }
            else if (len < sizeof(message) - 1)
            {
                message[len++] = (char)c; /* add the letter to the message */
                echo(c);                  /* show the letter as you type it */
            }
        }

        /* 2. Nothing left to do: sleep until the next interrupt.
         *    No LED code here any more. TIM3_IRQHandler does it. */
        sleep_until_interrupt();
        wakeups++;
    }
}
