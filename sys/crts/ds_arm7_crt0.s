// SPDX-License-Identifier: MPL-2.0

    .syntax unified
    .section ".crt0","ax"
    .global  _start

    .balign 16
    .arm

// -----------------------------------------------------------------------------
// Startup code
// -----------------------------------------------------------------------------

_start:

    // Disable interrupts

    mov     r0, #0x04000000 // IME = 0
    str     r0, [r0, #0x208]

    // Setup stack pointers

    mov     r0, #0x12       // Switch to IRQ Mode
    msr     cpsr, r0
    ldr     sp, =__sp_irq   // Set IRQ stack

    mov     r0, #0x1B       // Switch to Undefined Mode
    msr     cpsr, r0
    ldr     lr, =#0xEFCDAB98   // Set a known value to make debugging easier
    ldr     sp, =__sp_irq_user // Set stack used for IRQ user handlers

    mov     r0, #0x13       // Switch to SVC Mode
    msr     cpsr, r0
    ldr     sp, =__sp_svc   // Set SVC stack

    mov     r0, #0x1F       // Switch to System Mode
    msr     cpsr, r0
    ldr     sp, =__sp_usr   // Set system and user stack

    // Run the rest of the initialization code in C

    ldr     r4, =__libnds_crt1
    bx      r4

    // The code should never return here

    .pool
    .end
