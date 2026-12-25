/*
 * startup.c — reset entry point and vector table for the STM32C031.
 *
 * The firmware is linked without a C runtime (-nostdlib -nostartfiles), so
 * this file performs the start-up work normally done by crt0:
 *   1. Provides the vector table read by the core at reset.
 *   2. Copies initialised data (.data) from flash to RAM.
 *   3. Zeroes uninitialised data (.bss).
 *   4. Calls main().
 *
 * References: PM0223 (Cortex-M0+ programming manual), "Exception model" and
 * "Vector table"; RM0490, "Interrupts and events", for the STM32C031 IRQ list.
 */
#include <stdint.h>

/* Symbols defined in linker.ld. They mark addresses rather than storage,
   so only their address (&_sdata) is meaningful, never their value. */
extern uint32_t _estack;
extern uint32_t _sidata, _sdata, _edata;
extern uint32_t _sbss, _ebss;

int main(void);

void Reset_Handler(void);
void Default_Handler(void);

/* ---- Cortex-M0+ system exceptions -------------------------------------
 * Each handler is a weak alias of Default_Handler. A function with the same
 * name defined elsewhere (e.g. USART2_IRQHandler in uart.c) overrides the
 * alias at link time. A misspelt handler name is not an error: the alias
 * remains in place and the interrupt ends up in Default_Handler.
 */
void NMI_Handler(void)       __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)       __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)   __attribute__((weak, alias("Default_Handler")));

/* ---- STM32C031 peripheral IRQs ----------------------------------------
 * IRQ numbers follow the vector table in RM0490 (Rev 6). A handler placed in
 * the wrong slot is never called for its peripheral.
 */
void WWDG_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void RTC_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void FLASH_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void RCC_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void EXTI0_1_IRQHandler(void)       __attribute__((weak, alias("Default_Handler")));
void EXTI2_3_IRQHandler(void)       __attribute__((weak, alias("Default_Handler")));
void EXTI4_15_IRQHandler(void)      __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel2_3_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void DMAMUX1_IRQHandler(void)       __attribute__((weak, alias("Default_Handler")));
void ADC1_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void TIM1_BRK_UP_TRG_COM_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM1_CC_IRQHandler(void)       __attribute__((weak, alias("Default_Handler")));
void TIM3_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void TIM14_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void TIM16_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void TIM17_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void I2C1_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void SPI1_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void USART1_IRQHandler(void)        __attribute__((weak, alias("Default_Handler")));
void USART2_IRQHandler(void)        __attribute__((weak, alias("Default_Handler")));

/* ---- The vector table --------------------------------------------------
 * An array of 48 words placed in section .isr_vector, which linker.ld puts
 * at 0x0800_0000. Entry 0 is not a function but the initial stack
 * pointer — hence the cast. Entries 1..15 are core exceptions; 16+ are
 * peripheral IRQs (IRQ n lives at index 16 + n).
 *
 * Inspect with GDB: `x/2xw 0x08000000` shows _estack (0x20003000) followed by
 * the address of Reset_Handler with bit 0 set, which marks a Thumb-state
 * target (the only instruction set the Cortex-M0+ executes).
 */
typedef void (*vector_t)(void);

__attribute__((section(".isr_vector"), used))
const vector_t vector_table[16 + 32] = {
    (vector_t)&_estack,             /*  0: initial SP                          */
    Reset_Handler,                  /*  1: Reset                               */
    NMI_Handler,                    /*  2: NMI                                 */
    HardFault_Handler,              /*  3: HardFault                           */
    0, 0, 0, 0, 0, 0, 0,            /*  4-10: reserved on M0+ (no MemManage,
                                           BusFault, UsageFault like M3/M4) */
    SVC_Handler,                    /* 11: SVCall                              */
    0, 0,                           /* 12-13: reserved                         */
    PendSV_Handler,                 /* 14: PendSV                              */
    SysTick_Handler,                /* 15: SysTick                             */

    /* Peripheral IRQs: [16 + IRQn]                         IRQn (RM0490 Rev 6) */
    [16 + 0]  = WWDG_IRQHandler,                         /*  0 */
    [16 + 2]  = RTC_IRQHandler,                          /*  2 */
    [16 + 3]  = FLASH_IRQHandler,                        /*  3 */
    [16 + 4]  = RCC_IRQHandler,                          /*  4 */
    [16 + 5]  = EXTI0_1_IRQHandler,                      /*  5 */
    [16 + 6]  = EXTI2_3_IRQHandler,                      /*  6 */
    [16 + 7]  = EXTI4_15_IRQHandler,                     /*  7  (includes PC13, user button B1) */
    [16 + 9]  = DMA1_Channel1_IRQHandler,                /*  9 */
    [16 + 10] = DMA1_Channel2_3_IRQHandler,              /* 10 */
    [16 + 11] = DMAMUX1_IRQHandler,                      /* 11 */
    [16 + 12] = ADC1_IRQHandler,                         /* 12 */
    [16 + 13] = TIM1_BRK_UP_TRG_COM_IRQHandler,          /* 13 */
    [16 + 14] = TIM1_CC_IRQHandler,                      /* 14 */
    [16 + 16] = TIM3_IRQHandler,                         /* 16  <- Morse element timing */
    [16 + 19] = TIM14_IRQHandler,                        /* 19 */
    [16 + 21] = TIM16_IRQHandler,                        /* 21 */
    [16 + 22] = TIM17_IRQHandler,                        /* 22 */
    [16 + 23] = I2C1_IRQHandler,                         /* 23 */
    [16 + 25] = SPI1_IRQHandler,                         /* 25 */
    [16 + 27] = USART1_IRQHandler,                       /* 27 */
    [16 + 28] = USART2_IRQHandler,                       /* 28  <- UART receive */
    /* unlisted slots are reserved and default to 0 */
};

/* ---- Reset_Handler -----------------------------------------------------
 * The first code that runs. The CPU has already loaded SP from vector[0].
 * Global variables are not valid until the .data copy and .bss zeroing below
 * have completed, so this function must not depend on them.
 */
void Reset_Handler(void)
{
    /* 1. Copy .data initial values: flash (_sidata) -> RAM (_sdata.._edata) */
    uint32_t *src = &_sidata;
    for (uint32_t *dst = &_sdata; dst < &_edata; ) {
        *dst++ = *src++;
    }

    /* 2. Zero .bss (_sbss.._ebss), as required by the C standard for objects
          with static storage duration and no initialiser. */
    for (uint32_t *dst = &_sbss; dst < &_ebss; ) {
        *dst++ = 0;
    }

    /* 3. Enter the application. System clock configuration, if added, belongs here. */
    main();

    /* 4. main() is not expected to return; trap here if it does. */
    for (;;) { }
}

/* ---- Default_Handler ---------------------------------------------------
 * Catches every exception or IRQ without a dedicated handler. To identify the
 * source when halted here, read xPSR (`p/x $xpsr` in GDB): its low 6 bits
 * (IPSR) hold the active exception number (3 = HardFault, 16 + n = IRQ n).
 */
void Default_Handler(void)
{
    for (;;) { }
}
