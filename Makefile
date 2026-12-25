# Makefile — bare-metal STM32C031 build, no HAL, no CMSIS.
#
#   make            build build/fw.elf, .bin, .map, and print sizes
#   make disasm     write the full disassembly to build/fw.lst
#   make flash      program the board with OpenOCD
#   make openocd    start the OpenOCD GDB server (terminal 1)
#   make gdb        connect GDB, load the ELF, break at main (terminal 2)
#   make clean

TARGET   := fw
BUILD    := build

CROSS    ?= arm-none-eabi-
CC       := $(CROSS)gcc
OBJCOPY  := $(CROSS)objcopy
OBJDUMP  := $(CROSS)objdump
SIZE     := $(CROSS)size
# GDB: gdb-multiarch or arm-none-eabi-gdb
GDB      ?= gdb-multiarch

# OpenOCD configuration. OpenOCD 0.12.0 (the distribution package) lacks STM32C0
# support; a build from the upstream git repository is required. The board file
# includes interface/stlink.cfg and target/st/stm32c0x.cfg.
#   e.g.  make flash OPENOCD=/usr/local/bin/openocd
OPENOCD        ?= openocd
OPENOCD_ARGS   ?= -f board/st_nucleo_c0.cfg

SRCS := startup.c $(wildcard src/*.c)
OBJS := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))

# -mcpu/-mthumb : Cortex-M0+ only runs Thumb instructions
# -ffreestanding: no hosted C library is assumed (main's signature etc.)
# -ffunction-sections/-fdata-sections + --gc-sections: drop unused code
# -fno-tree-loop-distribute-patterns: stop GCC from turning the copy/zero
#     loops in Reset_Handler into calls to memcpy/memset (not linked)
# -g3 -O0       : full debug information, no optimisation (accurate source stepping)
CFLAGS  := -mcpu=cortex-m0plus -mthumb -std=c11 \
           -O0 -g3 -Wall -Wextra \
           -ffreestanding -ffunction-sections -fdata-sections \
           -fno-tree-loop-distribute-patterns \
           -Iinclude

# -nostdlib  : do not link libc or crt0; start-up code is in startup.c
# -lgcc      : the compiler's helper routines (e.g. __aeabi_uidiv, since
#              M0+ has no hardware divide instruction)
LDFLAGS := -mcpu=cortex-m0plus -mthumb -T linker.ld \
           -nostdlib -nostartfiles \
           -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map -Wl,--print-memory-usage
LDLIBS  := -lgcc

.PHONY: all clean disasm flash openocd gdb

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin
	$(SIZE) $<

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS) linker.ld
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

disasm: $(BUILD)/$(TARGET).elf
	$(OBJDUMP) -d -S $< > $(BUILD)/$(TARGET).lst
	@echo "Wrote $(BUILD)/$(TARGET).lst"

# Only one program can own the ST-LINK. If `make openocd` is already running
# (its command port 4444 answers), send the program command to THAT server.
# Otherwise start a one-shot OpenOCD that flashes and exits.
flash: $(BUILD)/$(TARGET).elf
	@if nc -z localhost 4444 2>/dev/null; then \
		echo "OpenOCD server already running: flashing through it (port 4444)"; \
		printf 'program $(abspath $<) verify reset\nexit\n' | nc -q 30 localhost 4444 \
			| tr -d '\000' | grep -E 'Verified|Error|error|fail' ; \
	else \
		$(OPENOCD) $(OPENOCD_ARGS) -c "program $< verify reset exit"; \
	fi

openocd:
	$(OPENOCD) $(OPENOCD_ARGS)

gdb: $(BUILD)/$(TARGET).elf
	$(GDB) -x debug.gdb $<

clean:
	rm -rf $(BUILD)
