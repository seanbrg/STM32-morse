/*
 * uart.h — polled USART2 driver (Milestone 3).
 *
 * USART2 TX = PA2, RX = PA3, both on AF1, wired to the ST-LINK virtual COM
 * port. On the PC:  picocom -b 115200 /dev/ttyACM0   (exit: Ctrl-A Ctrl-X)
 * Frame format: 115200 baud, 8 data bits, no parity, 1 stop bit ("8N1").
 */
#ifndef UART_H
#define UART_H

#include <stdint.h>

/* The USART2 input clock is PCLK. After reset that's HSI48 / 4 = 12 MHz
 * (RM0490: HSIDIV reset value = divide by 4). If you change the system
 * clock later (Milestone 8), change this and BRR follows automatically. */
#define UART_CLOCK_HZ  12000000u
#define UART_BAUD      115200u

void uart_init(void);                 /* clocks, pins, baud, enable          */
void uart_putc(char c);               /* send one byte (waits until ready)   */
void uart_puts(const char *s);        /* send a string; "\n" becomes "\r\n"  */
void uart_put_u32(uint32_t value);    /* send a number in decimal            */

#endif /* UART_H */
