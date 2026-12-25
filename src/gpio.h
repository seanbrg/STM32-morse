/*
 * gpio.h — minimal GPIO driver for port A.
 *
 * `pin` is the pin number 0..15 (e.g. 5 for PA5, the user LED LD4).
 * Only port A is supported for now. Later milestones need port C for the
 * button; extending this is a good exercise (hint: pass the port's base address).
 */
#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>

#define LED_PIN  5u   /* LD4 on the NUCLEO-C031C6 is PA5, active high (UM2953) */

/* Values for a pin's 2-bit MODER field (RM0490 §8.5.1) */
#define GPIO_MODE_INPUT   0u
#define GPIO_MODE_OUTPUT  1u
#define GPIO_MODE_AF      2u   /* alternate function: e.g. UART in Milestone 3 */
#define GPIO_MODE_ANALOG  3u   /* reset default for most pins */

void gpio_porta_enable(void);            /* turn on GPIOA's clock in RCC        */
void gpio_set_mode(uint32_t pin, uint32_t mode);  /* mode = GPIO_MODE_*         */
void gpio_set_af(uint32_t pin, uint32_t af);      /* af = 0..7, see datasheet   */
void gpio_set(uint32_t pin);             /* drive pin HIGH                      */
void gpio_clear(uint32_t pin);           /* drive pin LOW                       */
void gpio_toggle(uint32_t pin);          /* flip pin                            */

#endif /* GPIO_H */
