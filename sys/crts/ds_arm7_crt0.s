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

#ifdef VRAM_OR_IWRAM

    // The ARM7 binary must already be in VRAM or WRAM, no need to copy it

    // Run the rest of the initialization code in C
    mov     r0, #0 // Don't load TWL sections
    ldr     r4, =__libnds_crt0
    bx      r4

    // The code should never return here

#else

    // Copy ARM7 binary from LMA to VMA (Main RAM to WRAM)

    adr     r0, arm7lma // Calculate ARM7 LMA
    ldr     r1, [r0]
    add     r1, r1, r0
    ldr     r2, =__arm7_start__
    ldr     r3, =__arm7_size__
    bl      CopyMem

    // Run the rest of the initialization code in C

    mov     r0, #1 // Load TWL sections
    ldr     r4, =__libnds_crt0
    bx      r4

    // The code should never return here

arm7lma:
    .word   __arm7_lma__ - .

// -----------------------------------------------------------------------------
// Copy memory
//  r1 = Source Address
//  r2 = Dest Address
//  r3 = Length
// -----------------------------------------------------------------------------

CopyMem:

    mov     r0, #3          // These commands are used in cases where
    add     r3, r3, r0      // the length is not a multiple of 4,
    bics    r3, r3, r0      // even though it should be.
    bxeq    lr              // Length is zero, so exit
1:
    ldmia   r1!, {r0}
    stmia   r2!, {r0}
    subs    r3, r3, #4
    bne     1b
    bx      lr

#endif // VRAM_OR_IWRAM

    .balign 4
    .pool
    .end
