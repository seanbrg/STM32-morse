# debug.gdb — loaded by `make gdb` (gdb-multiarch -x debug.gdb build/fw.elf)
# Named debug.gdb rather than .gdbinit to avoid GDB's auto-load safe-path restrictions.

# Connect to the GDB server started by `make openocd` (port 3333).
target extended-remote :3333

# Halt the core straight out of reset, write the ELF to flash, and stop at main.
monitor reset halt
load
break main

# `reload`: after rebuilding with `make`, reflash and restart without leaving GDB.
define reload
  monitor reset halt
  load
  monitor reset halt
end
document reload
Reflash the current ELF and halt at reset (run `make` first).
end

# `vt`: dump the first entries of the vector table.
define vt
  x/16xw 0x08000000
end
document vt
Show the first 16 words of the vector table (SP, Reset, NMI, HardFault, ...).
end

# Stop at Reset_Handler first so start-up (.data copy, .bss zeroing) can be
# stepped through; `continue` proceeds to main.
break Reset_Handler
continue
