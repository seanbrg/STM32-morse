/*
 * hw.h — READABLE names for the hardware registers and bits.
 *
 * TWO FILES, TWO JOBS
 *   regs.h  The official names, copied exactly from RM0490 (e.g. USART_CR1_RXNEIE).
 *           Use these to search the reference manual or to check an address.
 *   hw.h    This file: plain-English names (e.g. UART_RX_INTERRUPT_ENABLE)
 *           that the drivers use, so the code reads like a sentence.
 *
 * Every readable name is just another name for an official one: the format is
 *     #define READABLE_NAME     OFFICIAL_NAME     // what it means
 * so they compile to exactly the same thing. If you're ever unsure what a
 * readable name really does, look up its official name in RM0490.
 *
 * Acronym building blocks (to decode the official names):
 *   EN = enable   IE = interrupt enable   F = flag   CF = clear flag
 *   R (at the end) = register   CR = control register   SR = status register
 *   RX/TX = receive/transmit   NE = not empty   U = update (timer wrapped)
 */
#ifndef HW_H
#define HW_H

#include "regs.h"

/* ======================================================================
 * Clock control (RCC): switch peripherals on. Everything starts OFF.
 * ====================================================================== */
#define CLOCK_ENABLE_GPIO           RCC_IOPENR            /* clock switches for GPIO ports       */
#define CLOCK_GPIOA                 RCC_IOPENR_GPIOAEN    /*   bit: port A                       */
#define CLOCK_GPIOB                 RCC_IOPENR_GPIOBEN    /*   bit: port B                       */
#define CLOCK_GPIOC                 RCC_IOPENR_GPIOCEN    /*   bit: port C (user button PC13)    */

#define CLOCK_ENABLE_PERIPHERALS    RCC_APBENR1           /* clock switches for APB peripherals  */
#define CLOCK_UART2                 RCC_APBENR1_USART2EN  /*   bit: USART2                       */
#define CLOCK_TIMER3                RCC_APBENR1_TIM3EN    /*   bit: TIM3                         */

/* ======================================================================
 * GPIO port A: the pins.
 * ====================================================================== */
#define GPIOA_PIN_MODE              GPIOA_MODER   /* 2 bits per pin: input/output/alt/analog */
#define GPIOA_OUTPUT_LEVEL          GPIOA_ODR     /* current output level of each pin        */
#define GPIOA_SET_CLEAR             GPIOA_BSRR    /* write-only: low half = set HIGH,
                                                     high half = set LOW                     */
#define GPIOA_ALT_FUNCTION_LOW      GPIOA_AFRL    /* which peripheral drives pins 0..7       */
#define GPIOA_ALT_FUNCTION_HIGH     GPIOA_AFRH    /* which peripheral drives pins 8..15      */

/* ======================================================================
 * UART2 (USART2): serial link to the PC through the ST-LINK.
 * ====================================================================== */
#define UART2_CONTROL               USART2_CR1          /* on/off switches                       */
#define UART_ENABLE                 USART_CR1_UE        /*   bit: master on/off                  */
#define UART_RX_ENABLE              USART_CR1_RE        /*   bit: receiver on                    */
#define UART_TX_ENABLE              USART_CR1_TE        /*   bit: transmitter on                 */
#define UART_RX_INTERRUPT_ENABLE    USART_CR1_RXNEIE    /*   bit: interrupt when a byte arrives  */

#define UART2_BAUD_DIVIDER          USART2_BRR          /* clock ticks per bit (12 MHz/115200)  */

#define UART2_STATUS                USART2_ISR          /* status flags (read-only)              */
#define UART_STATUS_OVERRUN         USART_ISR_ORE       /*   flag: a byte was lost               */
#define UART_STATUS_RX_READY        USART_ISR_RXNE      /*   flag: a received byte is waiting    */
#define UART_STATUS_TX_DONE         USART_ISR_TC        /*   flag: last bit has left the pin     */
#define UART_STATUS_TX_READY        USART_ISR_TXE       /*   flag: ready for the next byte       */

#define UART2_CLEAR_FLAGS           USART2_ICR          /* write 1 to clear a status flag        */
#define UART_CLEAR_OVERRUN          USART_ICR_ORECF     /*   bit: clear the overrun flag         */

#define UART2_RX_DATA               USART2_RDR          /* read: the received byte               */
#define UART2_TX_DATA               USART2_TDR          /* write: the byte to send               */

/* ======================================================================
 * Timer 3 (TIM3): hardware counter for exact timing.
 *   clock ÷ (PRESCALER+1) = ticks;  counts 0..PERIOD, then wraps → interrupt
 * ====================================================================== */
#define TIMER3_CONTROL              TIM3_CR1      /* on/off                                    */
#define TIMER_START                 TIM_CR1_CEN   /*   bit: counter running                    */

#define TIMER3_INTERRUPTS           TIM3_DIER     /* which events raise an interrupt           */
#define TIMER_INTERRUPT_ON_WRAP     TIM_DIER_UIE  /*   bit: interrupt when the counter wraps   */

#define TIMER3_STATUS               TIM3_SR       /* status flags: clear by writing 0!         */
#define TIMER_STATUS_WRAPPED        TIM_SR_UIF    /*   flag: the counter wrapped               */

#define TIMER3_FORCE_EVENT          TIM3_EGR      /* write-only: trigger events by software    */
#define TIMER_FORCE_RELOAD          TIM_EGR_UG    /*   bit: restart + load PRESCALER now       */

#define TIMER3_COUNT                TIM3_CNT      /* the current count                         */
#define TIMER3_PRESCALER            TIM3_PSC      /* clock divider: tick = clock / (value + 1) */
#define TIMER3_PERIOD               TIM3_ARR      /* wrap value: period = value + 1 ticks      */

/* ======================================================================
 * Interrupt controller (NVIC, inside the Arm core).
 * ====================================================================== */
#define INTERRUPT_ENABLE            NVIC_ISER     /* bit n = allow IRQ n through to the CPU    */
#define IRQ_TIMER3                  TIM3_IRQn     /* 16                                        */
#define IRQ_UART2                   USART2_IRQn   /* 28                                        */

#endif /* HW_H */
