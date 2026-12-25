/*
 * uart.c — USART2 transmit, polled (no interrupts yet).
 *
 * "Polled" means the CPU sits in a loop reading a status flag until the
 * hardware is ready. That's simple but wastes CPU time. Milestone 4 adds an
 * interrupt for receiving, so the CPU never has to wait for incoming data.
 */
#include "uart.h"
#include "gpio.h"
#include "regs.h"

#define UART_TX_PIN  2u   /* PA2 = USART2_TX on AF1 (datasheet AF table) */
#define UART_RX_PIN  3u   /* PA3 = USART2_RX on AF1                      */
#define UART_AF      1u

/* BRR divider, worked out by the COMPILER, not the chip (both values are
 * constants). Adding baud/2 before dividing rounds to the nearest integer
 * instead of always rounding down:
 *   (12,000,000 + 57,600) / 115,200 = 104.67 → 104
 *   actual baud = 12,000,000 / 104 = 115,385  (+0.16% error, well under ~2%) */
#define UART_BRR_VALUE  ((UART_CLOCK_HZ + UART_BAUD / 2u) / UART_BAUD)

void uart_init(void)
{
    /* 1. Clocks: GPIOA (for the pins) and USART2 itself (APB bus). */
    gpio_porta_enable();
    RCC_APBENR1 |= RCC_APBENR1_USART2EN;
    (void)RCC_APBENR1;                     /* read back: make sure the clock is on */

    /* 2. Pins: hand PA2/PA3 over to the USART.
     *    Set the AF number BEFORE switching MODER to alternate function, so the
     *    pin is never briefly connected to the wrong peripheral (AF0). */
    gpio_set_af(UART_TX_PIN, UART_AF);
    gpio_set_af(UART_RX_PIN, UART_AF);
    gpio_set_mode(UART_TX_PIN, GPIO_MODE_AF);
    gpio_set_mode(UART_RX_PIN, GPIO_MODE_AF);

    /* 3. Baud rate. This must be set while UE = 0, which it still is. */
    USART2_BRR = UART_BRR_VALUE;

    /* 4. Turn it on. The defaults in CR1/CR2 already mean 8 data bits, no parity,
     *    1 stop bit, and oversampling by 16, so we only set the enable bits.
     *    RE (receiver) is switched on now too, ready for Milestone 4. */
    USART2_CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void uart_putc(char c)
{
    /* Wait until TDR is empty, meaning the previous byte has moved into the
     * shift register, which is sending it out bit by bit on PA2.
     * At 115200 baud one byte (start + 8 data + stop = 10 bits) takes
     * about 87 µs, roughly 1000 CPU cycles spent spinning here. */
    while ((USART2_ISR & USART_ISR_TXE) == 0u) {
        /* spin: this is "polling" */
    }

    /* Writing TDR clears TXE and starts the transmission. */
    USART2_TDR = (uint8_t)c;
}

void uart_puts(const char *s)
{
    /* A C string ends with a '\0' byte, so keep going until we reach it. */
    while (*s != '\0') {
        /* Terminals need "\r\n": \r = carriage return (back to column 0),
         * \n = line feed (down one line). Sending only \n makes text
         * "staircase" across the screen. */
        if (*s == '\n') {
            uart_putc('\r');
        }
        uart_putc(*s);
        s++;
    }
}

void uart_put_u32(uint32_t value)
{
    /* No printf here (we link with -nostdlib), so convert the number by hand.
     * Repeated % 10 gives the digits in REVERSE order (least significant first),
     * so collect them in a buffer and send them backwards.
     *
     * Note: the M0+ has no divide instruction. `/` and `%` call __aeabi_uidiv
     * from libgcc (that's why the Makefile links -lgcc). That's fine here, but
     * avoid it in time-critical interrupt handlers. */
    char buf[10];                     /* 2^32 - 1 = 4294967295 is 10 digits */
    uint32_t n = 0;

    do {
        buf[n++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value != 0u);            /* do-while so that 0 still prints "0" */

    while (n > 0u) {
        uart_putc(buf[--n]);
    }
}
