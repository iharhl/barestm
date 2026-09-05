#include "crash_dump.h"
#include "usart.h"

/* Converts struct field's byte offset into a 32-bit word index */
#define DUMP_WORD(field) (offsetof(crash_dump_t, field) / sizeof(uint32_t))

/* Table mapping register labels to word offsets in the crash dump struct. */
static const struct {
    const char *label;
    uint8_t word;
} crash_fields[] = {
    { "type=", DUMP_WORD(fault_type) }, { "status=", DUMP_WORD(frame_status) },
    { "pc=", DUMP_WORD(frame) + 6U },   { "lr=", DUMP_WORD(frame) + 5U },
    { "sp=", DUMP_WORD(fault_sp) },     { "eret=", DUMP_WORD(exc_return) },
    { "r0=", DUMP_WORD(frame) + 0U },   { "r1=", DUMP_WORD(frame) + 1U },
    { "r2=", DUMP_WORD(frame) + 2U },   { "r3=", DUMP_WORD(frame) + 3U },
    { "r12=", DUMP_WORD(frame) + 4U },  { "xpsr=", DUMP_WORD(frame) + 7U },
    { "aux=", DUMP_WORD(aux) },         { "cfsr=", DUMP_WORD(cfsr) },
    { "hfsr=", DUMP_WORD(hfsr) },       { "mmfar=", DUMP_WORD(mmfar) },
    { "bfar=", DUMP_WORD(bfar) },       { "r4=", DUMP_WORD(callee) + 0U },
    { "r5=", DUMP_WORD(callee) + 1U },  { "r6=", DUMP_WORD(callee) + 2U },
    { "r7=", DUMP_WORD(callee) + 3U },  { "r8=", DUMP_WORD(callee) + 4U },
    { "r9=", DUMP_WORD(callee) + 5U },  { "r10=", DUMP_WORD(callee) + 6U },
    { "r11=", DUMP_WORD(callee) + 7U }, { "msp=", DUMP_WORD(msp) },
    { "psp=", DUMP_WORD(psp) },         { "icsr=", DUMP_WORD(icsr) },
};

int crash_dump_uart_report(const volatile crash_dump_t *dump)
{
    /* Treat the struct as an array of words for indexed access. */
    const volatile uint32_t *words = (const volatile uint32_t *)dump;

    if (dump == 0) {
        return 0;
    }

    if (!usart_write_str("CRASH\r\n", STARTUP_USART_POLL_LIMIT)) {
        return 0;
    }

    for (unsigned i = 0U; i < sizeof(crash_fields) / sizeof(crash_fields[0]);
         i++) {
        if (!usart_write_str(crash_fields[i].label, STARTUP_USART_POLL_LIMIT) ||
            !usart_write_hex32(words[crash_fields[i].word],
                               STARTUP_USART_POLL_LIMIT) ||
            !usart_write_str("\r\n", STARTUP_USART_POLL_LIMIT)) {
            return 0; /* Abort if any UART transfer times out. */
        }
    }

    /* Ensure final UART bytes clear the HW transmission buffer. */
    return usart_flush(STARTUP_USART_POLL_LIMIT);
}
