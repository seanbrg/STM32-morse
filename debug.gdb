# debug.gdb — loaded by `make gdb` (gdb-multiarch -x debug.gdb build/fw.elf)
# (This isn't named .gdbinit, so GDB's auto-load safe-path doesn't get in the way.)

# Connect to the GDB server started by `make openocd` (port 3333).
target extended-remote :3333

# Halt the core straight out of reset, write the ELF to flash, and stop at main.
monitor reset halt
load
break main

# `reload`: after editing code, run `make` in another terminal, then type
# `reload` here. This reflashes and restarts without leaving GDB.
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

# Stop at the reset vector first, so you can step through Reset_Handler
# and watch .data/.bss get initialised. Type `continue` to reach main.
break Reset_Handler
continue
