#include "crash_dump.h"
#include "usart.h"

#ifndef STM32C011_USART_POLL_LIMIT
#define STM32C011_USART_POLL_LIMIT 100000U
#endif

static int crash_uart_write_field(const char *name, uint32_t value)
{
    return usart_write_str(name, STM32C011_USART_POLL_LIMIT) &&
           usart_write_str("=", STM32C011_USART_POLL_LIMIT) &&
           usart_write_hex32(value, STM32C011_USART_POLL_LIMIT) &&
           usart_write_str("\r\n", STM32C011_USART_POLL_LIMIT);
}

/*
 * Labeled hex wire format (readable in a serial terminal, hex-only to keep
 * the 4 KB bootloader debug build small):
 *
 *   CRASH
 *   type=0x00000001
 *   status=0x00000001
 *   pc=0x...
 *   lr=0x...
 *   sp=0x...
 *   eret=0x...
 *   r0=0x...
 *   ...
 *   r12=0x...
 *   xpsr=0x...
 */
int crash_dump_uart_report(const volatile crash_dump_t *dump)
{
    if (dump == 0) {
        return 0;
    }

    if (!usart_write_str("CRASH\r\n", STM32C011_USART_POLL_LIMIT) ||
        !crash_uart_write_field("type", dump->fault_type) ||
        !crash_uart_write_field("status", dump->frame_status) ||
        !crash_uart_write_field("pc", dump->frame[6]) ||
        !crash_uart_write_field("lr", dump->frame[5]) ||
        !crash_uart_write_field("sp", dump->fault_sp) ||
        !crash_uart_write_field("eret", dump->exc_return) ||
        !crash_uart_write_field("r0", dump->frame[0]) ||
        !crash_uart_write_field("r1", dump->frame[1]) ||
        !crash_uart_write_field("r2", dump->frame[2]) ||
        !crash_uart_write_field("r3", dump->frame[3]) ||
        !crash_uart_write_field("r12", dump->frame[4]) ||
        !crash_uart_write_field("xpsr", dump->frame[7])) {
        return 0;
    }

    return usart_flush_timeout(STM32C011_USART_POLL_LIMIT);
}
