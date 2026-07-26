#include "stm32c011xx.h"
#include "system.h"
#include "fw_footer.h"


void fw_jump(void)
{
    uint32_t msp;
    uint32_t addr;

    /* Disable SysTick timer and interrupt, clear the register and COUNTFLAG. */
    SYST_CSR = 0;
    SYST_CVR = 0;

    /* Clear pending SysTick and PendSV exceptions. */
    SCB_ICSR = SCB_ICSR_PENDSTCLR | SCB_ICSR_PENDSVCLR;

    /* Disable all NVIC peripheral interrupts and clear their pending
       state. On Cortex-M0+ a single 32-bit register covers IRQ 0-31. */
    NVIC_ICER[0] = 0xFFFFFFFFU;
    NVIC_ICPR[0] = 0xFFFFFFFFU;

    /* Remap vector table to the firmware image. */
    SCB_VTOR = FW_BASE;

    /* Read the firmware's initial MSP from its vector table
       entry 0. The pointer is volatile because this address lives
       in flash and must not be loaded earlier. */
    msp  = *(volatile uint32_t *)FW_BASE;

    /* Read the firmware's reset vector from entry 1.
       This is the entry point of the firmware. */
    addr = *(volatile uint32_t *)(FW_BASE + 4);

    /* Execute Data and Instruction Synchronization Barriers. 
       This ensures the VTOR write is fully committed to memory and the CPU 
       pipeline is flushed before branching. */
    __asm__ volatile(
        "dsb\n\t"           // Data Synchronization Barrier: tells CPU to wait until
                            // all pending memory writes are physically completed

        "isb\n\t"           // Instruction Synchronization Barrier: forces CPU to fetch
                            // fresh instructions from memory

        ::: "memory"        // Force C compiler to write any cached variables out of its
                            // registers and back into RAM, ensuring memory is consistent
                            // before the barrier executes.
    );

    /* Set MSP and branch to the reset handler.
       Using inline assembly to prevent C compiler from adding extra instructions
       (like pushing a return address onto the firmware's stack). */
    __asm__ volatile(
        "msr msp, %0\n\t"           // Move to Special Register: set MSP to 'msp'
        "bx  %1\n\t"                // Branch and Exchange: jump to memory in 'addr'
        :                           // Output operands - empty as no return expected
        : "r" (msp), "r" (addr)     // Input operands - store 'msp' in '%0' and 'addr' in '%1'
        : "memory"
    );

    /* Should never reach here - the branch above does not return. */
    system_halt();
}
