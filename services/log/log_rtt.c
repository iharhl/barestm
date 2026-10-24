#include "log_rtt.h"

#include "SEGGER_RTT.h"

#define RTT_CHANNEL        0U
#define RTT_HEX_HIGH_SHIFT 28U
#define RTT_HEX_NIBBLE_BIT 4U

void log_rtt_write_str(const char *text)
{
    if (text == 0) {
        return;
    }

    (void)SEGGER_RTT_WriteString((unsigned)RTT_CHANNEL, text);
}

void log_rtt_write_strn(const char *text, size_t max_len)
{
    size_t len;

    if (text == 0) {
        return;
    }

    for (len = 0U; len < max_len && text[len] != '\0'; len++) {}

    (void)SEGGER_RTT_Write((unsigned)RTT_CHANNEL, text, len);
}

void log_rtt_write_hex32(uint32_t value)
{
    static const char hex[] = "0123456789ABCDEF";
    char out[2U + 8U];

    out[0] = '0';
    out[1] = 'x';
    for (unsigned shift = RTT_HEX_HIGH_SHIFT, i = 2U;;
         shift -= RTT_HEX_NIBBLE_BIT) {
        out[i] = hex[(value >> shift) & 0x0FU];
        i++;
        if (shift == 0U) {
            break;
        }
    }
    (void)SEGGER_RTT_Write(RTT_CHANNEL, out, sizeof(out));
}
