/*
 * gpio.c — GPIO port A driver, written directly against the registers.
 */
#include "gpio.h"
#include "hw.h"   /* readable register names (official ones in regs.h) */

void gpio_porta_enable(void)
{
    /* Set GPIOAEN (bit 0) and leave the other ports' bits unchanged.
     *   |=  means "read the register, OR in the bit, write it back".
     * Until this runs, writes to any GPIOA register are ignored.
     * (Experiment: comment this line out and look at GPIOA_MODER in GDB.) */
    CLOCK_ENABLE_GPIO |= CLOCK_GPIOA;

    /* Read it back once. Right after a clock is enabled, the peripheral may
     * need a couple of cycles before it responds. A read of the same register
     * is a common, cheap way to make sure the write has finished before we
     * touch GPIOA. (Some STM32 errata recommend exactly this.) */
    (void)CLOCK_ENABLE_GPIO;
}

void gpio_set_mode(uint32_t pin, uint32_t mode)
{
    /* Each pin owns 2 bits in MODER, starting at bit 2*pin.
     * For PA5: shift = 10, so we edit bits 11:10.
     *
     * Read-modify-write in three steps:
     *   1. read the whole register
     *   2. CLEAR this pin's 2 bits   (& ~(0b11 << shift))
     *   3. SET the new mode          (| (mode << shift))
     *
     * Step 2 matters: PA5 resets to 11 (analog). OR-ing in 01 alone
     * would leave 11, and the pin would stay analog. */
    uint32_t shift = pin * 2u;
    uint32_t moder = GPIOA_PIN_MODE;            /* 1. read                  */
    moder &= ~(3u << shift);                 /* 2. clear the two bits    */
    moder |= (mode & 3u) << shift;           /* 3. set the new mode      */
    GPIOA_PIN_MODE = moder;                     /*    write it back once    */
}

void gpio_set_af(uint32_t pin, uint32_t af)
{
    /* Same read-modify-write pattern as gpio_set_mode, but with 4 bits per pin.
     * Pins 0..7 are in AFRL and pins 8..15 in AFRH.
     * For PA2: shift = 8, so AF1 goes into bits 11:8 of AFRL. */
    uint32_t shift = (pin % 8u) * 4u;
    if (pin < 8u) {
        uint32_t afr = GPIOA_ALT_FUNCTION_LOW;
        afr &= ~(0xFu << shift);          /* clear this pin's 4 bits  */
        afr |= (af & 0xFu) << shift;      /* set the AF number        */
        GPIOA_ALT_FUNCTION_LOW = afr;
    } else {
        uint32_t afr = GPIOA_ALT_FUNCTION_HIGH;
        afr &= ~(0xFu << shift);
        afr |= (af & 0xFu) << shift;
        GPIOA_ALT_FUNCTION_HIGH = afr;
    }
}

void gpio_set(uint32_t pin)
{
    /* BSRR low half (BS bits): writing a 1 drives the pin HIGH. */
    GPIOA_SET_CLEAR = 1u << pin;
}

void gpio_clear(uint32_t pin)
{
    /* BSRR high half (BR bits, offset by 16): writing a 1 drives the pin LOW. */
    GPIOA_SET_CLEAR = 1u << (pin + 16u);
}

void gpio_toggle(uint32_t pin)
{
    /* Read the pin's current output level from ODR, then use BSRR to write the
     * opposite. The pin change itself is still a single atomic write. */
    if (GPIOA_OUTPUT_LEVEL & (1u << pin)) {
        gpio_clear(pin);
    } else {
        gpio_set(pin);
    }
}
