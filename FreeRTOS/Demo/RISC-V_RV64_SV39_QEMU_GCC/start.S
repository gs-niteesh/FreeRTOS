/* QEMU virt reset entry (-bios none), M-mode. */

#include "platform.h"

    .section .text.init
    .globl _start
    .type _start,@function
_start:
    .cfi_startproc
    .cfi_undefined ra
.option push
.option norelax
    la      gp, __global_pointer$
.option pop

#ifdef __riscv_flen
    li      t0, (1 << 13)               /* FS = Initial. */
    csrs    mstatus, t0
#endif

    csrr    a0, mhartid
    li      a1, PRIM_HART
    bne     a0, a1, secondary

    la      sp, __stack_top

    la      a0, __bss_start
    la      a1, __bss_end
    bgeu    a0, a1, 2f
1:
    sd      zero, 0( a0 )
    addi    a0, a0, 8
    bltu    a0, a1, 1b
2:

    la      a0, main
    li      a1, MTIMECMP_BASE
    tail    vPortMShimBoot

secondary:
    wfi
    j       secondary
    .cfi_endproc
