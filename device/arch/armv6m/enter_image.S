/*
 * void cpu_enter_image(uint32_t msp, uint32_t entry)
 */

    .syntax unified
    .thumb

    .section .text.cpu_enter_image, "ax", %progbits
    .global cpu_enter_image
    .type   cpu_enter_image, %function
    .thumb_func
cpu_enter_image:
    dsb                                 /* Commit VTOR and peripheral writes. */
    isb                                 /* Flush the prefetch pipeline. */
    msr     msp, r0                     /* Install the image's stack. */
    movs    r2, #0
    msr     control, r2                 /* Privileged Thread mode, use MSP. */
    isb                                 /* Apply the CONTROL change. */
    bx      r1                          /* Enter the image's reset handler. */
    .size   cpu_enter_image, . - cpu_enter_image
