#include "crash_dump.h"
#include "usart.h"

/* Converts struct field's byte offset into a 32-bit word index */
#define CRASH_DUMP_WORD(field) \
    (offsetof(crash_dump_t, field) / sizeof(uint32_t))

/* Table mapping register labels to word offsets in the crash dump struct. */
static const struct {
    const char *label;
    uint8_t word;
} crash_fields[] = {
    { "type=", CRASH_DUMP_WORD(fault_type) },
    { "status=", CRASH_DUMP_WORD(frame_status) },
    { "pc=", CRASH_DUMP_WORD(frame) + 6U },
    { "lr=", CRASH_DUMP_WORD(frame) + 5U },
    { "sp=", CRASH_DUMP_WORD(fault_sp) },
    { "eret=", CRASH_DUMP_WORD(exc_return) },
    { "r0=", CRASH_DUMP_WORD(frame) + 0U },
    { "r1=", CRASH_DUMP_WORD(frame) + 1U },
    { "r2=", CRASH_DUMP_WORD(frame) + 2U },
    { "r3=", CRASH_DUMP_WORD(frame) + 3U },
    { "r12=", CRASH_DUMP_WORD(frame) + 4U },
    { "xpsr=", CRASH_DUMP_WORD(frame) + 7U },
    { "aux=", CRASH_DUMP_WORD(aux) },
    { "cfsr=", CRASH_DUMP_WORD(cfsr) },
    { "hfsr=", CRASH_DUMP_WORD(hfsr) },
    { "mmfar=", CRASH_DUMP_WORD(mmfar) },
    { "bfar=", CRASH_DUMP_WORD(bfar) },
    { "r4=", CRASH_DUMP_WORD(callee) + 0U },
    { "r5=", CRASH_DUMP_WORD(callee) + 1U },
    { "r6=", CRASH_DUMP_WORD(callee) + 2U },
    { "r7=", CRASH_DUMP_WORD(callee) + 3U },
    { "r8=", CRASH_DUMP_WORD(callee) + 4U },
    { "r9=", CRASH_DUMP_WORD(callee) + 5U },
    { "r10=", CRASH_DUMP_WORD(callee) + 6U },
    { "r11=", CRASH_DUMP_WORD(callee) + 7U },
    { "msp=", CRASH_DUMP_WORD(msp) },
    { "psp=", CRASH_DUMP_WORD(psp) },
    { "icsr=", CRASH_DUMP_WORD(icsr) },
};

int crash_dump_uart_report(const volatile crash_dump_t *dump,
                           uint32_t reset_cause)
{
    /* Treat the struct as an array of words for indexed access. */
    const volatile uint32_t *words = (const volatile uint32_t *)dump;

    if (dump == 0) {
        return 0;
    }

    if (!usart_write_str("CRASH\r\n", CRASH_DUMP_UART_POLL_LIMIT)) {
        return 0;
    }

    for (unsigned i = 0U; i < sizeof(crash_fields) / sizeof(crash_fields[0]);
         i++) {
        if (!usart_write_str(crash_fields[i].label,
                             CRASH_DUMP_UART_POLL_LIMIT) ||
            !usart_write_hex32(words[crash_fields[i].word],
                               CRASH_DUMP_UART_POLL_LIMIT) ||
            !usart_write_str("\r\n", CRASH_DUMP_UART_POLL_LIMIT)) {
            return 0; /* Abort if any UART transfer times out. */
        }
    }

    if (!usart_write_str("reset=", CRASH_DUMP_UART_POLL_LIMIT) ||
        !usart_write_hex32(reset_cause, CRASH_DUMP_UART_POLL_LIMIT) ||
        !usart_write_str("\r\n", CRASH_DUMP_UART_POLL_LIMIT)) {
        return 0;
    }

    /* Ensure final UART bytes clear the HW transmission buffer. */
    return usart_flush(CRASH_DUMP_UART_POLL_LIMIT);
}
