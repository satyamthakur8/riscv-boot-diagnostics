.section .text.boot,"ax"
.globl _start
_start:
    csrr t0, mhartid
    bnez t0, .Lpark
    csrci mstatus, 8
    csrw mie, zero
    la sp, __stack_top
    li t0, 0x10000000
    li t1, 'S'
    sb t1, 0(t0)

    # This RAM-loaded ELF already has .data at its runtime address.
    la t0, __bss_start
    la t1, __bss_end
.Lzero:
    bgeu t0, t1, .Lenter
    sd zero, 0(t0)
    addi t0, t0, 8
    j .Lzero
.Lenter:
    la t0, machine_trap
    csrw mtvec, t0
    call main
.Lpark:
    wfi
    j .Lpark
