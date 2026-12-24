# STM32 Morse Transmitter (bare-metal, NUCLEO-C031C6)

No HAL, no CMSIS, no RTOS. The full roadmap is in the study plan, and this repo is
built up one milestone at a time.

## Toolchain (Ubuntu/Debian)
```sh
sudo apt install gcc-arm-none-eabi binutils-arm-none-eabi gdb-multiarch openocd make picocom
```
The apt OpenOCD (0.12.0) **does not support STM32C0**. Build it from git, which has
`board/st_nucleo_c0.cfg`:
```sh
sudo apt install libtool autoconf automake texinfo pkg-config libusb-1.0-0-dev
git clone https://github.com/openocd-org/openocd.git ~/src/openocd && cd ~/src/openocd
./bootstrap && ./configure --enable-stlink && make -j$(nproc) && sudo make install   # -> /usr/local/bin/openocd
sudo cp contrib/60-openocd.rules /etc/udev/rules.d/ && sudo udevadm control --reload  # ST-LINK access without sudo
```
`/usr/local/bin` normally comes before `/usr/bin` in PATH, so `openocd --version` should
now report a version newer than 0.12.0. Instead of OpenOCD you can also use STM32CubeCLT's
`ST-LINK_gdbserver -p 3333`, because `make gdb` works with any GDB server listening on :3333.

## Build / flash / debug
```sh
make            # build/fw.elf + .bin + .map, prints memory usage
make disasm     # build/fw.lst (C source interleaved with the assembly)
make flash
make openocd    # terminal 1
make gdb        # terminal 2: stops in Reset_Handler, then `continue` to reach main
```

## Milestone 1 checklist: make sure you can explain each item
- [ ] `arm-none-eabi-objdump -h build/fw.elf`: why does `.data` have a VMA in RAM
      (0x2000xxxx) but an LMA in flash (0x0800xxxx)? Why does `.bss` have no LMA contents?
- [ ] `vt` in GDB: word 0 = `0x20003000` (= `_estack`). Why is word 1 an **odd** address?
- [ ] `arm-none-eabi-nm -n build/fw.elf`: find `_sidata`, `_sdata`, `_edata`, `_sbss`, `_ebss`.
- [ ] Step through `Reset_Handler`: `p magic` before and after the copy loop, and the same for `counter`.
- [ ] `build/fw.map`: where did `vector_table`, `main`, `magic` and `counter` end up, and why?
- [ ] Change `-O0` to `-O2`, remove `volatile` from `counter`, `make disasm`. What happened to the loop?
- [ ] Comment out the `.bss` zeroing loop, and initialise RAM with garbage first
      (`monitor mww 0x20000000 0xdeadbeef 16`) before running. What does `counter` start at?
