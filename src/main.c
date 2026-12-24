/*
 * main.c — Milestone 1: no peripherals, just proof that startup works.
 *
 * Things to check in GDB:
 *   - `p magic`   should print 0xC0FFEE42. If it prints 0 or garbage,
 *                 the .data copy in Reset_Handler is broken.
 *   - `p counter` should start at 0 (.bss zeroed) and increase each time
 *                 you `continue` and Ctrl-C.
 */
#include <stdint.h>

/* .data: initialised global. Its initial value is stored in flash and
   copied to RAM by Reset_Handler. */
volatile uint32_t magic = 0xC0FFEE42;

/* .bss: zero-initialised global. It takes no flash space.
   `volatile` makes the compiler really perform every read and write. Without it,
   -O2 may optimise the loop down to nothing. Try both and compare `make disasm`. */
volatile uint32_t counter;

int main(void)
{
    /* Reading `magic` here keeps it alive: --gc-sections would otherwise drop
       an unreferenced variable. It also acts as a self-test. If the .data copy
       failed, we park in this loop, and halting in GDB shows you're here. */
    if (magic != 0xC0FFEE42)
    {
        while (1)
        {
        }
    }

    while (1)
    {
        counter++;
    }
}
