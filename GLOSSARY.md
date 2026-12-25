# Glossary

Definitions of the hardware, toolchain and firmware terms used in this
project, grouped by subsystem. Official register and bit names follow
RM0490 (STM32C0 reference manual); readable aliases are defined in
`include/hw.h`.

## Chip and memory
| Term | Meaning |
|---|---|
| **Flash** | Memory that keeps its contents without power. Holds the program and constants. Starts at `0x0800 0000` (32 KB). |
| **RAM / SRAM** | Fast memory that's lost at power-off. Holds variables and the stack. Starts at `0x2000 0000` (12 KB). |
| **Register** | A 32-bit location at a fixed address that controls or reports on hardware. It lives inside the peripheral, not the CPU. |
| **CPU registers** | Different from the above: r0–r12, sp, lr and pc inside the core (`info registers` in GDB). |
| **Memory-mapped I/O** | Peripheral registers are reached through ordinary addresses, just like RAM. |
| **Base address** | Where a peripheral's register block starts, e.g. USART2 = `0x4000 4400`. |
| **Offset** | How far a register is from the base. Address = base + offset. |
| **Bit / mask** | One of the 32 switches in a register. `1u << n` is a mask with only bit *n* set. |
| **Hexadecimal (`0x`)** | Base 16. Each hex digit is exactly 4 bits, e.g. `0xB` = `1011`. |
| **`volatile`** | Tells the compiler the value can change behind its back, so every read and write really happens. |
| **Peripheral** | A hardware block next to the CPU: GPIO, USART, timer, RCC… |

## Start-up and memory layout
| Term | Meaning |
|---|---|
| **Vector table** | List of addresses at the start of flash: initial SP, Reset_Handler, then one handler per exception or interrupt. |
| **Reset_Handler** | The first code that runs. It copies `.data`, zeroes `.bss` and calls `main`. |
| **`.text` / `.rodata`** | Code / constants, in flash. |
| **`.data`** | Variables with a starting value. They live in RAM, and the starting values are copied from flash. |
| **`.bss`** | Variables that start at zero. They live in RAM, zeroed at startup, and take no flash space. |
| **VMA / LMA** | The address a section runs at (VMA) / the address it's stored at (LMA). For `.data` they differ: RAM / flash. |
| **Linker script** | `linker.ld`: tells the linker where each section goes in memory. |
| **Thumb bit** | Bit 0 of a function address in the vector table = 1, meaning "Thumb instructions" (the only kind the M0+ runs). |
| **ELF / .bin / .map** | Program with debug info (for GDB) / raw flash image / report of where every symbol ended up. |

## Tools
| Term | Meaning |
|---|---|
| **ST-LINK** | The debug probe built into the Nucleo board. It also provides the virtual COM port. |
| **SWD** | Serial wire debug: the 2-wire debug link (PA13/PA14) between the ST-LINK and the CPU. |
| **OpenOCD** | Talks to the ST-LINK and acts as a GDB server on port 3333 (commands on 4444). |
| **GDB** | The debugger: breakpoints, stepping, reading memory and registers. |
| **picocom** | Serial terminal on the PC. It shows only what the board sends (no local echo). |
| **Virtual COM port** | `/dev/ttyACM0`: USART2 on the board, reached over USB through the ST-LINK. |

## Clocks and GPIO
| Term | Meaning |
|---|---|
| **RCC** | Reset and clock control: switches each peripheral's clock on or off. Everything starts off. |
| **`RCC_IOPENR`** | Clock enable for the GPIO ports (IOPORT bus). Bit 0 = GPIOA. |
| **`RCC_APBENR1`** | Clock enable for APB peripherals. Bit 17 = USART2. |
| **IOPORT / APB** | Buses connecting the CPU to peripherals. GPIO uses IOPORT; USART and timers use APB. |
| **GPIO** | General-purpose input/output: the pins. |
| **MODER** | 2 bits per pin: `00` input, `01` output, `10` alternate function, `11` analog (the reset default). |
| **ODR** | Output data register: the current output level of each pin. Readable. |
| **BSRR** | Bit set/reset register. Write-only (reads return 0), so writes are atomic: the low half sets a pin high, the high half sets it low. |
| **Read-modify-write** | Read a register, change some bits, write it back. Three steps, so an interrupt can get in between. |
| **Atomic** | Happens as one indivisible action, so it can't be interrupted halfway. |
| **Busy-wait / delay loop** | Wasting CPU cycles in a loop to pass time. The timing is imprecise and depends on the compiler. |

## UART
| Term | Meaning |
|---|---|
| **UART / USART** | Hardware that sends and receives bytes one bit at a time. USART2 is wired to the ST-LINK. |
| **Baud rate** | Bits per second. Both ends must agree, e.g. 115200 (about 8.7 µs per bit). |
| **8N1** | Frame format: 8 data bits, no parity, 1 stop bit (plus 1 start bit = 10 bits per byte). |
| **BRR** | Baud rate register = clock ÷ baud = clock ticks per bit (12 MHz / 115200 ≈ 104). |
| **Alternate function (AF)** | A pin mode where a peripheral drives the pin. **AFRL/AFRH** choose which one (AF1 = USART2 on PA2/PA3). |
| **TDR / RDR** | Transmit / receive data register: write the byte to send, read the byte received. |
| **ISR (the register)** | The USART's interrupt and status register: its status flags. Not the same as an ISR routine! |
| **TXE** | "TDR empty": the byte moved to the shift register, so it's safe to write the next one. |
| **TC** | "Transmission complete": the last bit has fully left the pin. |
| **Polling** | Reading a flag in a loop until it's ready. Simple, but wastes CPU time. |
| **`\r` / `\n`** | Carriage return (back to column 0 of the same line) / line feed (down one line). |

## Interrupts
| Term | Meaning |
|---|---|
| **Interrupt / IRQ** | Hardware makes the CPU pause `main` and run a handler. IRQ = interrupt request. |
| **ISR / handler** | Interrupt service routine, e.g. `USART2_IRQHandler`. Keep it short. |
| **IRQ number** | Which interrupt it is (USART2 = 28, TIM3 = 16). Its vector table slot is 16 + IRQn. |
| **NVIC** | Nested vectored interrupt controller, the CPU's interrupt gatekeeper (part of the Arm core). |
| **`NVIC_ISER`** | Interrupt set-enable register (`0xE000E100`). Writing 1 to bit *n* enables IRQ *n*; writing 0 does nothing. |
| **RXNEIE** | Bit 5 in USART CR1: "request an interrupt when a byte arrives". |
| **RXNE** | "Receive register not empty": a byte is waiting in RDR. Cleared by reading RDR. |
| **ORE / ORECF** | Overrun error (a byte was lost because RDR wasn't read in time) / the ICR bit that clears it. |
| **ICR** | Interrupt flag clear register. Write 1 to a bit to clear the matching ISR flag. |
| **Interrupt storm** | A flag that is never cleared re-triggers the handler forever, so `main` never runs. |
| **Weak alias** | The default handler name, which your own function with the exact same name replaces. |
| **Default_Handler** | Where unhandled interrupts end up: an infinite loop. |
| **xPSR / IPSR** | CPU status register. Its low bits (IPSR) give the number of the exception currently running. |
| **Ring buffer** | A circular queue: the producer writes at `head` and the consumer reads at `tail`. Empty when `head == tail`. |
| **Producer / consumer** | Who writes (the USART handler) and who reads (`main`). |
| **Blocking** | Code that waits and can't do anything else in the meantime. |
| **Overrun vs dropped** | Overrun: the *handler* was too slow (hardware lost the byte). Dropped: *main* was too slow (the buffer was full). |

## Timers
| Term | Meaning |
|---|---|
| **TIM3** | 16-bit general-purpose timer used for Morse element timing. |
| **Prescaler (PSC)** | Divides the timer clock: tick rate = clock / (PSC + 1). 11999 gives 1 ms ticks from 12 MHz. |
| **Counter (CNT)** | Increments once per tick, in hardware. |
| **Auto-reload (ARR)** | Wrap value: the counter counts 0..ARR (ARR + 1 ticks), then restarts. ARR = 0 blocks the counter. |
| **Update event / UIF** | The counter wrapping; it sets UIF (update interrupt flag), cleared by writing 0 to it. |
| **UIE** | Update interrupt enable, bit 0 in DIER: request an interrupt on each update event. |
| **UG** | Update generation, bit 0 in EGR: forces an update so a new PSC takes effect immediately. |
| **Buffered (preload) register** | A register whose new value only takes effect at the next update event (PSC always; ARR when ARPE = 1). |
| **wfi** | "Wait for interrupt": sleeps the core until an interrupt is pending. |
| **PRIMASK / cpsid / cpsie** | Global interrupt mask, set by `cpsid i` and cleared by `cpsie i`. |
| **Lost wakeup** | A race in which an event arrives between checking for work and sleeping, so it is not handled until the next interrupt. |

## Morse code
| Term | Meaning |
|---|---|
| **Unit** | The duration of a dot; every other element is a multiple of it. |
| **Element timing** | Dot 1 unit, dash 3 units, gap within a letter 1 unit, between letters 3 units, between words 7 units. |
| **WPM** | Words per minute; unit = 1200 / WPM ms (12 WPM gives 100 ms). |
| **State machine** | The logic in `morse_timer_tick()`, run on each timer expiry to select the next element and its duration. |
| **Morse queue** | Ring buffer between `main` (producer) and the timer interrupt (consumer). |
