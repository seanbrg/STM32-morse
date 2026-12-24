/*
 * startup.c — everything that runs between power-on and main().
 *
 * There is no C runtime here (we link with -nostdlib -nostartfiles), so WE must:
 *   1. Provide the vector table the CPU reads at reset.
 *   2. Copy initial values of .data from flash to RAM.
 *   3. Zero .bss.
 *   4. Call main().
 *
 * Reading: PM0223 (Cortex-M0+ programming manual), "Exception model" and
 * "Vector table". RM0490, the "Interrupts and events" chapter, for the
 * STM32C031 IRQ list.
 */
#include <stdint.h>

/* Symbols defined in linker.ld. They are ADDRESSES, not variables —
   that's why we always use &_sdata, never _sdata. */
extern uint32_t _estack;
extern uint32_t _sidata, _sdata, _edata;
extern uint32_t _sbss, _ebss;

int main(void);

void Reset_Handler(void);
void Default_Handler(void);

/* ---- Cortex-M0+ system exceptions -------------------------------------
 * "weak alias" means: if no other file defines e.g. HardFault_Handler, the
 * name silently points at Default_Handler. When you later write
 * `void USART2_IRQHandler(void) { ... }` in uart.c, the strong definition wins
 * automatically. Misspell the name and yours is ignored -> Default_Handler.
 * (That's a deliberate debugging exercise in Milestone 4.)
 */
void NMI_Handler(void)       __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)       __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)   __attribute__((weak, alias("Default_Handler")));

/* ---- STM32C031 peripheral IRQs ----------------------------------------
 * TODO(you): check each IRQ number against the vector table in RM0490.
 * Getting this wrong means the right handler never runs.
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
 * at 0x0800_0000. Entry 0 is not a function — it's the initial stack
 * pointer — hence the cast. Entries 1..15 are core exceptions; 16+ are
 * peripheral IRQs (IRQ n lives at index 16 + n).
 *
 * In GDB:  x/2xw 0x08000000  -> first word = _estack (0x20003000),
 * second = &Reset_Handler with bit 0 SET (Thumb mode). Ask yourself why it's odd.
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

    /* Peripheral IRQs: [16 + IRQn]                         IRQn (VERIFY in RM0490) */
    [16 + 0]  = WWDG_IRQHandler,                         /*  0 */
    [16 + 2]  = RTC_IRQHandler,                          /*  2 */
    [16 + 3]  = FLASH_IRQHandler,                        /*  3 */
    [16 + 4]  = RCC_IRQHandler,                          /*  4 */
    [16 + 5]  = EXTI0_1_IRQHandler,                      /*  5 */
    [16 + 6]  = EXTI2_3_IRQHandler,                      /*  6 */
    [16 + 7]  = EXTI4_15_IRQHandler,                     /*  7  (user button PC13 later) */
    [16 + 9]  = DMA1_Channel1_IRQHandler,                /*  9 */
    [16 + 10] = DMA1_Channel2_3_IRQHandler,              /* 10 */
    [16 + 11] = DMAMUX1_IRQHandler,                      /* 11 */
    [16 + 12] = ADC1_IRQHandler,                         /* 12 */
    [16 + 13] = TIM1_BRK_UP_TRG_COM_IRQHandler,          /* 13 */
    [16 + 14] = TIM1_CC_IRQHandler,                      /* 14 */
    [16 + 16] = TIM3_IRQHandler,                         /* 16  <- Morse timing (M5) */
    [16 + 19] = TIM14_IRQHandler,                        /* 19 */
    [16 + 21] = TIM16_IRQHandler,                        /* 21 */
    [16 + 22] = TIM17_IRQHandler,                        /* 22 */
    [16 + 23] = I2C1_IRQHandler,                         /* 23 */
    [16 + 25] = SPI1_IRQHandler,                         /* 25 */
    [16 + 27] = USART1_IRQHandler,                       /* 27 */
    [16 + 28] = USART2_IRQHandler,                       /* 28  <- UART RX (M4) */
    /* unlisted slots are reserved and default to 0 */
};

/* ---- Reset_Handler -----------------------------------------------------
 * The first code that runs. The CPU has already loaded SP from vector[0].
 * Careful: .data/.bss aren't initialised yet, so don't use globals here.
 */
void Reset_Handler(void)
{
    /* 1. Copy .data initial values: flash (_sidata) -> RAM (_sdata.._edata) */
    uint32_t *src = &_sidata;
    for (uint32_t *dst = &_sdata; dst < &_edata; ) {
        *dst++ = *src++;
    }

    /* 2. Zero .bss (_sbss.._ebss). C guarantees that uninitialised globals start at 0,
          and here this loop is what makes that true. */
    for (uint32_t *dst = &_sbss; dst < &_ebss; ) {
        *dst++ = 0;
    }

    /* 3. Go. (Later milestones may add clock setup before this.) */
    main();

    /* 4. main() should never return on bare metal; if it does, park here. */
    for (;;) { }
}

/* ---- Default_Handler ---------------------------------------------------
 * Any exception/IRQ without its own handler ends up here. When you're
 * stuck here in GDB, run `p/x $xpsr`. The low 6 bits (IPSR) are the exception
 * number that fired (3 = HardFault, 16+n = IRQ n).
 */
void Default_Handler(void)
{
    for (;;) { }
}
