CROSS ?= riscv64-unknown-elf-
CC := $(CROSS)gcc
FLAGS := -march=rv64im_zicsr -mabi=lp64 -mcmodel=medany -msmall-data-limit=0 -mno-relax \
         -ffreestanding -nostdlib -fno-stack-protector -fno-builtin -Wall -Wextra -Werror -O2 -g -T linker.ld
QEMU := qemu-system-riscv64 -machine virt -smp 1 -m 128M -bios none -display none -monitor none -serial stdio
.PHONY: all run test debug clean
all: build/diagnostics.elf
build/diagnostics.elf build/fault.elf: start.S diagnostics.c linker.ld
	mkdir -p build
	$(CC) $(FLAGS) $(if $(findstring fault,$@),-DINJECT_RAM_ERROR) start.S diagnostics.c -o $@
run: all
	$(QEMU) -kernel build/diagnostics.elf
debug: all
	$(QEMU) -S -gdb tcp:127.0.0.1:1234 -kernel build/diagnostics.elf
test: all build/fault.elf
	timeout 10 $(QEMU) -kernel build/diagnostics.elf > build/normal.log
	grep -Fx 'RESULT PASS' build/normal.log
	test "$$(grep -c '^\[PASS\]' build/normal.log)" = 3
	timeout 10 $(QEMU) -kernel build/fault.elf > build/fault.log || test $$? = 1
	grep -Fx '[FAIL] RAM' build/fault.log
	grep -Fx 'RESULT FAIL' build/fault.log
	test "$$(grep -c '^\[PASS\]' build/fault.log)" = 2
clean:
	rm -rf build
