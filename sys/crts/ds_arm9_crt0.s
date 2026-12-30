// SPDX-License-Identifier: MPL-2.0

    .syntax unified
    .arch   armv5te
    .cpu    arm946e-s

    .section ".crt0","ax"
    .global  _start

    .balign 16
    .arm

// -----------------------------------------------------------------------------
// Startup code
// -----------------------------------------------------------------------------

_start:

    mov     r0, #0x04000000 // IME = 0
    str     r0, [r0, #0x208]

    // Setup a temporary stack at the top of VRAM A

    mov     r1, #(1 << 7)
    strb    r1, [r0, #0x240] // VRAM_A_CR = VRAM_ENABLE | VRAM_A_LCDC

    ldr     r2, =#0x6820000 // Top of VRAM A

    mov     r0, #0x13       // Switch to SVC Mode
    msr     cpsr, r0
    mov     sp, r2          // Set SVC stack

    sub     r2, r2, #0x1000

    mov     r0, #0x1F       // Switch to System Mode
    msr     cpsr, r0
    mov     sp, r2          // Set user stack

    // Run the rest of the initialization code in C

    ldr     r3, =__libnds_crt0
    bx      r3

    // The code should never return here

    .pool

// -----------------------------------------------------------------------------
// Reference symbols
// -----------------------------------------------------------------------------

// The references below are never used by the code, they are symbols that the
// garbage collector of the linker should never remove.

    ldr     r0, =__secure_area__
    .pool

    .end
