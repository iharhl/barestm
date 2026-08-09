#include "crash_dump.h"


#if defined(CRASH_DUMP_HOST_TEST)

#define CRASH_DUMP_DMB()
#define CRASH_DUMP_DSB()
void system_halt(void);

#else /* CRASH_DUMP_HOST_TEST */

#include "system.h"

#define CRASH_DUMP_DMB() __asm__ volatile("dmb" ::: "memory")
#define CRASH_DUMP_DSB() __asm__ volatile("dsb" ::: "memory")

#endif /* !CRASH_DUMP_HOST_TEST */

extern uint32_t _estack;

#if !defined(CRASH_DUMP_HOST_TEST)
/* Build and publish one crash-dump record, then halt. */
void crash_dump_capture(const uint32_t *frame,
                        uint32_t exc_return,
                        uint32_t fault_type)
    __attribute__((noreturn, used));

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

#define CRASH_FAULT_HANDLER(name, fault_code) \
    __attribute__((naked)) void name(void) \
    { \
        __asm__ __volatile__( \
            "mov   r1, lr              \n" /* Copy EXC_RETURN before reusing lr. */      \
            "movs  r3, #4              \n" /* Build the EXC_RETURN bit-2 mask. */        \
            "tst   r3, r1              \n" /* Test whether PSP was active. */            \
            "bne   1f                  \n" /* Skip MSP selection when PSP was active. */ \
            "mrs   r0, msp             \n" /* Select the stacked frame on MSP. */        \
            "b     2f                  \n" /* Skip the alternate PSP selection. */       \
            "1:                        \n" /* PSP-active path. */                        \
            "mrs   r0, psp             \n" /* Select the stacked frame on PSP. */        \
            "2:                        \n" /* Common call path. */                       \
            "movs  r2, #" #fault_code "\n" /* Pass CRASH_FAULT_HARDFAULT/NMI. */         \
            "b     crash_dump_save     \n" /* Enter the safe-stack C bridge. */          \
        ); \
    }

CRASH_FAULT_HANDLER(HardFault_Handler, 1)
CRASH_FAULT_HANDLER(NMI_Handler, 2)

#endif /* !CRASH_DUMP_HOST_TEST */

void crash_dump_capture(const uint32_t *frame,
                        uint32_t exc_return,
                        uint32_t fault_type)
{
    volatile crash_dump_t *dump = (volatile crash_dump_t *)CRASH_DUMP_BASE;
    const uintptr_t fault_sp = (uintptr_t)frame;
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

    dump->timestamp = 0U; /* TODO: no time source is configured yet */
    dump->fault_type = fault_type;
    dump->exc_return = exc_return;
    dump->fault_sp = (uint32_t)fault_sp;
    dump->frame_status = frame_status;
    dump->reserved[0] = 0U;
    dump->reserved[1] = 0U;

    /* Publish the complete payload before exposing the magic. */
    CRASH_DUMP_DMB(); // Order payload writes before magic.
    dump->magic = CRASH_DUMP_MAGIC;
    CRASH_DUMP_DSB(); // Ensure magic reaches SRAM before halt.

#if CRASH_DUMP_UART_ENABLE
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
    CRASH_DUMP_DSB(); // Ensure invalidation reaches SRAM.
}
