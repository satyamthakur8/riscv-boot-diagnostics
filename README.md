# Bare-metal RISC-V SoC boot and diagnostics

A freestanding RV64 machine-mode program for one hart on the QEMU virt platform. No OS, firmware, or C library is required.

## Build and run

On Debian or Ubuntu, install GNU Make, the bare-metal RISC-V GCC and binutils packages, and the package providing qemu-system-riscv64. GDB Multiarch is optional.

```sh
make run
make test
```

The default cross-compiler prefix is riscv64-unknown-elf-. Override CROSS on the make command line if required.

Expected serial output for the normal boot

```text
S [BOOT] stack ready, BSS cleared, entered C
[PASS] RAM
[PASS] UART loopback
[PASS] timer interrupt
RESULT PASS
```

The test target also compiles a second ELF with INJECT_RAM_ERROR, flips a bit at scratch word 17, and checks that the RAM test fails while the other diagnostics complete. Both serial logs are under build/.

## Execution

1. QEMU loads the ELF into 128 MiB of RAM starting at 0x80000000. The linker separates executable and writable segments and reserves space for a downward-growing stack.
2. Assembly sets the stack pointer, prints the S checkpoint, zeros the aligned BSS, installs the trap handler and calls main. Initialized data is loaded directly into RAM by the ELF loader.
3. C verifies the initial values of static objects and tests a dedicated 1 KiB scratch region with address-dependent patterns. It does not overwrite the running program or test all system RAM.
4. UART0 at 0x10000000 runs a local 16550 loopback check and restores the modem control register.
5. The timer test sets the hart 0 compare register, enables the machine timer interrupt and verifies delivery. The handler moves the deadline into the future. The program reports the result to the QEMU test finisher.

## Debug

In one terminal run `make debug`. In another run `gdb-multiarch build/diagnostics.elf`, then enter

```gdb
target remote 127.0.0.1:1234
break main
continue
info registers sp pc
break machine_trap
continue
detach
```

Validated in simulation with GCC 14.2, QEMU 10.0.13 and GDB 16.3. Device addresses and the exit mechanism are specific to the emulated board.
