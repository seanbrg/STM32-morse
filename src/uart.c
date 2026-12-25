/*
 * uart.c — USART2 driver.
 *   TX: polled (Milestone 3). The CPU waits for TXE before each byte.
 *   RX: interrupt-driven (Milestone 4). The hardware interrupts the CPU when a
 *       byte arrives, USART2_IRQHandler stores it in a ring buffer, and main
 *       collects it whenever it's ready. Nobody ever waits for input.
 */
#include "uart.h"
#include "gpio.h"
#include "hw.h"   /* readable register names (official ones in regs.h) */
#include "ringbuf.h"

/* The mailbox between the ISR (writer) and main (reader).
 * `static` = private to this file: main can only reach it via uart_getc(). */
static ringbuf_t rx_buf;

/* Error counters: not needed for operation, but great to inspect in GDB
 * (`p uart_rx_overruns`). Non-zero values mean bytes were lost. */
volatile uint32_t uart_rx_overruns;   /* hardware: byte arrived before RDR was read   */
volatile uint32_t uart_rx_dropped;    /* software: ring buffer was full               */

#define UART_TX_PIN  2u   /* PA2 = USART2_TX on AF1 (datasheet AF table) */
#define UART_RX_PIN  3u   /* PA3 = USART2_RX on AF1                      */
#define UART_AF      1u

/* BRR divider, worked out by the COMPILER, not the chip (both values are
 * constants). Adding baud/2 before dividing rounds to the nearest integer
 * instead of always rounding down:
 *   (12,000,000 + 57,600) / 115,200 = 104.67 → 104
 *   actual baud = 12,000,000 / 104 = 115,385  (+0.16% error, well under ~2%) */
#define UART_BAUD_DIVIDER_VALUE  ((UART_CLOCK_HZ + UART_BAUD / 2u) / UART_BAUD)

void uart_init(void)
{
    /* 1. Clocks: GPIOA (for the pins) and USART2 itself (APB bus). */
    gpio_porta_enable();
    CLOCK_ENABLE_PERIPHERALS |= CLOCK_UART2;
    (void)CLOCK_ENABLE_PERIPHERALS;                     /* read back: make sure the clock is on */

    /* 2. Pins: hand PA2/PA3 over to the USART.
     *    Set the AF number BEFORE switching MODER to alternate function, so the
     *    pin is never briefly connected to the wrong peripheral (AF0). */
    gpio_set_af(UART_TX_PIN, UART_AF);
    gpio_set_af(UART_RX_PIN, UART_AF);
    gpio_set_mode(UART_TX_PIN, GPIO_MODE_AF);
    gpio_set_mode(UART_RX_PIN, GPIO_MODE_AF);

    /* 3. Baud rate. This must be set while UE = 0, which it still is. */
    UART2_BAUD_DIVIDER = UART_BAUD_DIVIDER_VALUE;

    /* 4. Turn it on. The defaults in CR1/CR2 already mean 8 data bits, no parity,
     *    1 stop bit, and oversampling by 16, so we only set the enable bits.
     *    RXNEIE: "raise an interrupt whenever RXNE (a byte arrived) is set".
     *    This also fires on ORE (overrun), which the handler must clear. */
    UART2_CONTROL = UART_TX_ENABLE | UART_RX_ENABLE | UART_RX_INTERRUPT_ENABLE | UART_ENABLE;

    /* 5. Let the interrupt through to the CPU. RXNEIE makes the USART *request*
     *    an interrupt, but the NVIC (inside the Cortex-M core) only passes it on
     *    if IRQ 28 is enabled here. Interrupts are globally enabled after reset
     *    (PRIMASK = 0), so nothing else is needed. */
    INTERRUPT_ENABLE = 1u << IRQ_UART2;
}

/* ---- Interrupt handler ------------------------------------------------
 * The name must match the vector table in startup.c EXACTLY (slot 16 + 28).
 * This definition replaces the weak alias to Default_Handler.
 *
 * The hardware calls this, never your code. When it runs, the CPU has already
 * saved r0-r3, r12, lr, pc and xPSR on the stack, so it's an ordinary C function.
 *
 * Rules for interrupt handlers:
 *   - Be FAST: grab the data, store it, and leave. No printing and no delays.
 *   - Clear the cause, or the interrupt fires again as soon as you return.
 */
void USART2_IRQHandler(void)
{
    /* Read ISR once into a local variable, then test the copy. */
    uint32_t isr = UART2_STATUS;

    /* Overrun: a new byte arrived while the old one was still in RDR, and the new
     * one was lost. ORE is NOT cleared by reading RDR; we must write ORECF.
     * Forget this and the handler runs again forever (try it, as an experiment!). */
    if (isr & UART_STATUS_OVERRUN) {
        UART2_CLEAR_FLAGS = UART_CLEAR_OVERRUN;
        uart_rx_overruns++;
    }

    /* A byte is waiting. Reading RDR returns it AND clears RXNE, which is
     * what stops this interrupt from firing again. */
    if (isr & UART_STATUS_RX_READY) {
        uint8_t byte = (uint8_t)UART2_RX_DATA;
        if (!ringbuf_put(&rx_buf, byte)) {
            uart_rx_dropped++;          /* main isn't keeping up: buffer full */
        }
    }
}

bool uart_rx_pending(void)
{
    /* head != tail means unread bytes are waiting. This only reads, so it's safe from main. */
    return rx_buf.head != rx_buf.tail;
}

bool uart_getc(uint8_t *byte)
{
    /* Called from main: never waits. It returns false right away if nothing arrived. */
    return ringbuf_get(&rx_buf, byte);
}

void uart_putc(char c)
{
    /* Wait until TDR is empty, meaning the previous byte has moved into the
     * shift register, which is sending it out bit by bit on PA2.
     * At 115200 baud one byte (start + 8 data + stop = 10 bits) takes
     * about 87 µs, roughly 1000 CPU cycles spent spinning here. */
    while ((UART2_STATUS & UART_STATUS_TX_READY) == 0u) {
        /* spin: this is "polling" */
    }

    /* Writing TDR clears TXE and starts the transmission. */
    UART2_TX_DATA = (uint8_t)c;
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
