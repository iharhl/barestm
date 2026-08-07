#include "crash_dump.h"
#include "system.h"

extern uint32_t _estack;


/*
 * Build and publish one crash-dump record, then halt forever.
 *
 * This function runs only after crash_dump_save() has switched MSP to
 * _estack. It invalidates the old record, validates the fault-provided
 * stacked-frame pointer before reading it, copies a valid frame (or zeros
 * it when invalid), stores the fault metadata, publishes the magic last,
 * and never returns.
 */
void crash_dump_capture(const uint32_t *frame,
                        uint32_t exc_return,
                        uint32_t fault_type)
    __attribute__((noreturn, used));

/*
 * Establish the safe handler stack before entering C capture code.
 *
 * The exception stubs provide r0 = stacked-frame base, r1 = EXC_RETURN, and
 * r2 = fault type. This naked bridge must not use the interrupted stack: it
 * loads _estack into MSP and tail-branches to crash_dump_capture(), preserving
 * those three arguments. Never returns.
 */
__attribute__((naked, noinline, noreturn))
void crash_dump_save(const uint32_t *frame __attribute__((unused)),
                     uint32_t exc_return __attribute__((unused)),
                     uint32_t fault_type __attribute__((unused)))
{
    __asm__ __volatile__(
        /* C needs a valid stack before it can validate or read r0. */
        "ldr   r3, =_estack         \n" /* Load the linker-defined stack top. */
        "mov   sp, r3               \n" /* Replace the faulted MSP with it. */
        "b     crash_dump_capture   \n" /* Tail-call C while preserving r0-r2. */
    );
}

/*
 * NMI_Handler and HardFault_Handler are defined here as strong symbols so
 * they override the weak NMI/HardFault aliases in common/startup.c for both
 * the bootloader and firmware images.
 */

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm__ __volatile__(
        "mov   r1, lr          \n" /* Copy EXC_RETURN before reusing lr. */
        "movs  r3, #4          \n" /* Build the EXC_RETURN bit-2 mask. */
        "tst   r3, r1          \n" /* Test whether PSP was active. */
        "bne   1f              \n" /* Skip MSP selection when PSP was active. */
        "mrs   r0, msp         \n" /* Select the stacked frame on MSP. */
        "b     2f              \n" /* Skip the alternate PSP selection. */
        "1:                    \n" /* PSP-active path. */
        "mrs   r0, psp         \n" /* Select the stacked frame on PSP. */
        "2:                    \n" /* Common call path. */
        "movs  r2, #1          \n" /* Pass CRASH_FAULT_HARDFAULT. */
        "b     crash_dump_save \n" /* Enter the safe-stack C bridge. */
    );
}

__attribute__((naked)) void NMI_Handler(void)
{
    __asm__ __volatile__(
        "mov   r1, lr          \n" /* Copy EXC_RETURN before reusing lr. */
        "movs  r3, #4          \n" /* Build the EXC_RETURN bit-2 mask. */
        "tst   r3, r1          \n" /* Test whether PSP was active. */
        "bne   1f              \n" /* Skip MSP selection when PSP was active. */
        "mrs   r0, msp         \n" /* Select the stacked frame on MSP. */
        "b     2f              \n" /* Skip the alternate PSP selection. */
        "1:                    \n" /* PSP-active path. */
        "mrs   r0, psp         \n" /* Select the stacked frame on PSP. */
        "2:                    \n" /* Common call path. */
        "movs  r2, #2          \n" /* Pass CRASH_FAULT_NMI. */
        "b     crash_dump_save \n" /* Enter the safe-stack C bridge. */
    );
}

void crash_dump_capture(const uint32_t *frame,
                        uint32_t exc_return,
                        uint32_t fault_type)
{
    volatile crash_dump_t *dump = (volatile crash_dump_t *)CRASH_DUMP_BASE;
    const uint32_t fault_sp = (uint32_t)(uintptr_t)frame;
    uint32_t frame_status = CRASH_DUMP_FRAME_INVALID;

    /* Invalidate first; the old payload is not trusted during a recapture. */
    dump->magic = 0U;

    /* Never dereference the fault-provided pointer until this check passes. */
    if (crash_dump_frame_address_valid(fault_sp)) {
        const volatile uint32_t *safe_frame = frame;

        for (unsigned i = 0; i < 8; i++) {
            dump->frame[i] = safe_frame[i];
        }
        frame_status = CRASH_DUMP_FRAME_VALID;
    } else {
        for (unsigned i = 0; i < 8; i++) {
            dump->frame[i] = 0U;
        }
    }

    dump->timestamp = 0U; /* no time source is configured yet */
    dump->fault_type = fault_type;
    dump->exc_return = exc_return;
    dump->fault_sp = fault_sp;
    dump->frame_status = frame_status;
    dump->reserved[0] = 0U;
    dump->reserved[1] = 0U;

    /* Publish the complete payload before exposing the magic. */
    __asm__ volatile("dmb" ::: "memory"); /* Order payload writes before magic. */
    dump->magic = CRASH_DUMP_MAGIC;
    __asm__ volatile("dsb" ::: "memory"); /* Ensure magic reaches SRAM before halt. */

#if STM32C011_CRASH_DUMP_UART_ENABLE
    if (crash_dump_uart_report(dump)) {
        /* Mark the dump invalid in SRAM if already transfered via USART. */
        crash_dump_clear();
    }
#endif

    system_halt();
}

int crash_dump_present(void)
{
    const volatile uint32_t *v = (const volatile uint32_t *)CRASH_DUMP_BASE;

    return v[0] == CRASH_DUMP_MAGIC;
}

void crash_dump_clear(void)
{
    volatile uint32_t *v = (volatile uint32_t *)CRASH_DUMP_BASE;

    /* Invalidate first; leave the captured payload available to a debugger. */
    v[0] = 0U;
    __asm__ volatile("dsb" ::: "memory"); /* Ensure invalidation reaches SRAM. */
}
