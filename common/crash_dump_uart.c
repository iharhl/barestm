#include "crash_dump.h"
#include "usart.h"

#ifndef STM32C011_USART_POLL_LIMIT
#define STM32C011_USART_POLL_LIMIT 100000U
#endif

/* Converts struct field's byte offset into a 32-bit word index */
#define DUMP_WORD(field) (offsetof(crash_dump_t, field) / sizeof(uint32_t))

/* Table mapping register labels to word offsets in the crash dump struct. */
static const struct {
    const char *label;
    uint8_t word;
} crash_fields[] = {
    { "type=",   DUMP_WORD(fault_type)   },
    { "status=", DUMP_WORD(frame_status) },
    { "pc=",     DUMP_WORD(frame) + 6U   },
    { "lr=",     DUMP_WORD(frame) + 5U   },
    { "sp=",     DUMP_WORD(fault_sp)     },
    { "eret=",   DUMP_WORD(exc_return)   },
    { "r0=",     DUMP_WORD(frame) + 0U   },
    { "r1=",     DUMP_WORD(frame) + 1U   },
    { "r2=",     DUMP_WORD(frame) + 2U   },
    { "r3=",     DUMP_WORD(frame) + 3U   },
    { "r12=",    DUMP_WORD(frame) + 4U   },
    { "xpsr=",   DUMP_WORD(frame) + 7U   },
};

int crash_dump_uart_report(const volatile crash_dump_t *dump)
{
    /* Treat the struct as an array of words for indexed access. */
    const volatile uint32_t *words = (const volatile uint32_t *)dump;
    unsigned int i;

    if (dump == 0) {
        return 0;
    }

    if (!usart_write_str("CRASH\r\n", STM32C011_USART_POLL_LIMIT)) {
        return 0;
    }

    for (i = 0; i < sizeof(crash_fields) / sizeof(crash_fields[0]); i++)
    {
        if (!usart_write_str(crash_fields[i].label, STM32C011_USART_POLL_LIMIT) ||
            !usart_write_hex32(words[crash_fields[i].word], STM32C011_USART_POLL_LIMIT) ||
            !usart_write_str("\r\n", STM32C011_USART_POLL_LIMIT))
        {
            return 0; // Abort if any UART transfer times out
        }
    }

    /* Ensure final UART bytes clear the HW transmission buffer. */
    return usart_flush(STM32C011_USART_POLL_LIMIT);
}
