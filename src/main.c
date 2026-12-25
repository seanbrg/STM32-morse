/*
 * main.c — application: receives text over UART and transmits it in Morse code on LD4.
 *
 * Terminal: picocom -b 115200 /dev/ttyACM0   (exit: Ctrl-A Ctrl-X)
 * Each line entered is echoed, printed as Morse, and flashed on LD4; "[sent]"
 * is printed on completion. Further lines may be entered during transmission
 * and are queued.
 *
 * Who does what (everything driven by interrupts):
 *     UART2 interrupt   ──► receive buffer ──► main: collects the message, then on
 *                                              Enter hands each character to
 *                                              morse_send()
 *     TIMER3 interrupt  ──► morse_timer_tick(): runs the Morse state machine,
 *                           switches the LED, and restarts the timer per element
 *     main              ──► sleeps (wfi) whenever there is nothing to do
 */
#include <stdbool.h>
#include <stdint.h>
#include "gpio.h"
#include "morse.h"
#include "timer.h"
#include "uart.h"

/* Start-up self-test: a known value in .data verifies that Reset_Handler
 * copied initialised data correctly. */
volatile uint32_t magic = 0xC0FFEE42;

/* Diagnostic counters, readable from GDB: `p rx_count`, `p wakeups`, `p timer_updates`. */
volatile uint32_t rx_count;
volatile uint32_t wakeups;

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
 * Without masking, a byte arriving between the check and wfi would be stored by
 * its handler while the CPU then sleeps until the next interrupt (a "lost
 * wakeup"). A pending interrupt still wakes wfi while PRIMASK is set; its handler
 * runs as soon as interrupts are re-enabled. */
static void sleep_until_interrupt(void)
{
    __asm volatile("cpsid i" ::: "memory");   /* hold off interrupts               */
    if (!uart_rx_pending())
    {
        __asm volatile("wfi");                /* sleep until an interrupt is pending */
    }
    __asm volatile("cpsie i" ::: "memory");   /* the pending handler runs now      */
}

/* Show what will be flashed: "... --- ..." with " / " between words. */
static void print_morse(const char *text)
{
    uart_puts("  morse:   ");
    for (const char *p = text; *p != '\0'; p++)
    {
        if (*p == ' ')
        {
            uart_puts("/ ");
            continue;
        }
        const char *pattern = morse_lookup(*p);
        if (pattern != 0)
        {
            uart_puts(pattern);
            uart_putc(' ');
        }
        else
        {
            uart_puts("? ");                  /* no Morse code: it will be skipped */
        }
    }
    uart_puts("\n");
}

/* Hand the whole message to the Morse sender. Returns how many characters fit. */
static uint32_t queue_message(const char *text)
{
    uint32_t queued = 0;
    for (const char *p = text; *p != '\0'; p++)
    {
        if (!morse_send(*p))
        {
            return queued;                    /* queue full: the rest is lost */
        }
        queued++;
    }
    /* A trailing space produces a word gap, so consecutive messages are kept
     * apart. If it does not fit, only the pause is lost. */
    (void)morse_send(' ');
    return queued;
}

int main(void)
{
    if (magic != 0xC0FFEE42)
    {
        while (1)
        {
        } /* .data initialisation failed: halt here */
    }

    gpio_porta_enable();
    gpio_set_mode(LED_PIN, GPIO_MODE_OUTPUT);

    uart_init();                  /* received bytes arrive by interrupt         */
    timer_init();                 /* timer ready, but stopped until Morse needs it */
    morse_init();                 /* LED off, idle, 12 WPM                      */

    uart_puts("\n=== STM32C031 Morse transmitter ===\n");
    uart_puts("Enter a message to transmit in Morse code on LD4.\n> ");

    uint8_t c;
    char message[64];
    uint32_t len = 0;
    bool was_busy = false;

    while (1)
    {
        /* 1. Drain the receive buffer (everything the UART interrupt stored). */
        while (uart_getc(&c))
        {
            rx_count++;
            if (c == '\r')
            {                                 /* Enter: send the message */
                message[len] = '\0';
                if (len > 0)
                {
                    uart_puts("\n  sending: ");
                    uart_puts(message);
                    uart_puts("\n");
                    print_morse(message);

                    uint32_t queued = queue_message(message);
                    was_busy = true;          /* so "[sent]" always follows, even if
                                                 sending completes before the next check */
                    if (queued < len)
                    {
                        uart_puts("  queue full: only ");
                        uart_put_u32(queued);
                        uart_puts(" characters queued\n");
                    }
                }
                else
                {
                    uart_puts("\n> ");
                }
                len = 0;
            }
            else if (len < sizeof(message) - 1)
            {
                message[len++] = (char)c;     /* add the letter to the message */
                echo(c);                      /* echo the character               */
            }
        }

        /* 2. Report completion. The timer interrupt cannot print (printing is
         *    slow and does not belong in an interrupt handler), so main
         *    watches for busy → idle. Every timer interrupt wakes main, so it notices
         *    straight away. */
        bool busy = morse_busy();
        if (was_busy && !busy)
        {
            uart_puts("  [sent]\n> ");
        }
        was_busy = busy;

        /* 3. Nothing left to do: sleep until the next interrupt. */
        sleep_until_interrupt();
        wakeups++;
    }
}
