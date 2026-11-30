#include "device.h"
#include "rcc.h"
#include "usart.h"

#define USART_RX_ERROR_MASK \
    (USART_ISR_PE | USART_ISR_FE | USART_ISR_NE | USART_ISR_ORE)
#define USART_RX_ERROR_CLEAR_MASK \
    (USART_ICR_PECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_ORECF)
#define USART_DEINIT_POLL_LIMIT     100000U

/* PA0/PA1 MODER and PUPDR fields (2 bits per pin). */
#define USART_CONSOLE_TX_MODE_SHIFT 0U
#define USART_CONSOLE_RX_MODE_SHIFT 2U
#define USART_HEX_NIBBLE_BITS       4U
#define USART_HEX_HIGH_NIBBLE_SHIFT 28U

/*
 * Poll USART1_ISR until flag is set. poll_limit 0 waits forever. Returns false
 * when the limit runs out.
 */
static bool usart_wait_for(uint32_t flag, uint32_t poll_limit)
{
    for (;;) {
        if ((USART1_ISR & flag) != 0U) {
            return true;
        }
        if (poll_limit != 0U && --poll_limit == 0U) {
            return false;
        }
    }
}

bool usart_enable(uint32_t brr)
{
    if (brr == 0U || brr > USART_BRR_MAX) {
        return false;
    }

    rcc_enable_usart1_clock();

    /* Disable before changing BRR, FIFO, and frame configuration. */
    USART1_CR1 = 0U; /* 8 data bits, no parity, 16x oversampling. */
    USART1_CR2 = 0U; /* 1 stop bit. */
    USART1_CR3 = 0U; /* No flow control or DMA. */
    USART1_BRR = brr;
    /* Discard receive errors left over from any earlier use. */
    USART1_ICR = USART_RX_ERROR_CLEAR_MASK;

    /*
     * Enable the 8-entry FIFOs so a polling reader can afford slow work
     * between reads. The bootloader needs this as programming one 64-bit
     * flash word takes up to 125 us (see DS13866 tprog) while the host keeps
     * sending a byte every 86.8 us at 115200 baud, which would overrun
     * the single-byte RDR.
     *
     * FIFOEN is only writable while the USART is disabled, so it is set
     * before UE.
     */
    USART1_CR1 = USART_CR1_FIFOEN;
    USART1_CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_FIFOEN;

    return true;
}

bool usart_console_init(uint32_t brr)
{
    if (brr == 0U || brr > USART_BRR_MAX) {
        return false;
    }

    rcc_enable_gpioa_clock();

    /* Console wiring: USART1 AF4 on PA0 (TX) / PA1 (RX). */
    GPIOA_MODER = (GPIOA_MODER & ~(GPIOA_PA0_MODE_MASK | GPIOA_PA1_MODE_MASK)) |
                  (GPIO_MODER_ALTERNATE << USART_CONSOLE_TX_MODE_SHIFT) |
                  (GPIO_MODER_ALTERNATE << USART_CONSOLE_RX_MODE_SHIFT);
    GPIOA_OTYPER &= ~(GPIOA_PA0_PIN | GPIOA_PA1_PIN);
    GPIOA_PUPDR = (GPIOA_PUPDR & ~(GPIOA_PA0_MODE_MASK | GPIOA_PA1_MODE_MASK)) |
                  (GPIO_PUPDR_PULLUP << USART_CONSOLE_RX_MODE_SHIFT);
    GPIOA_AFRL  = (GPIOA_AFRL & ~(GPIOA_PA0_AFR_MASK | GPIOA_PA1_AFR_MASK)) |
                  GPIOA_PA0_AF4 | GPIOA_PA1_AF4;

    return usart_enable(brr);
}

void usart_console_deinit(void)
{
    if ((RCC_APBENR2 & RCC_APBENR2_USART1EN) == 0U) {
        return;
    }

    (void)usart_flush(USART_DEINIT_POLL_LIMIT);
    USART1_CR1 = 0U;

    if ((RCC_IOPENR & RCC_IOPENR_GPIOAEN) != 0U) {
        GPIOA_MODER =
            (GPIOA_MODER & ~(GPIOA_PA0_MODE_MASK | GPIOA_PA1_MODE_MASK)) |
            (GPIO_MODER_ANALOG << USART_CONSOLE_TX_MODE_SHIFT) |
            (GPIO_MODER_ANALOG << USART_CONSOLE_RX_MODE_SHIFT);
        GPIOA_AFRL &= ~(GPIOA_PA0_AFR_MASK | GPIOA_PA1_AFR_MASK);
        rcc_disable_gpioa_clock();
    }

    rcc_disable_usart1_clock();
}

bool usart_write_byte(uint8_t byte, uint32_t poll_limit)
{
    if (!usart_wait_for(USART_ISR_TXE, poll_limit)) {
        return false;
    }

    USART1_TDR = byte;
    return true;
}

bool usart_write(const uint8_t *data, size_t byte_count, uint32_t poll_limit)
{
    size_t i;

    for (i = 0U; i < byte_count; i++) {
        if (!usart_write_byte(data[i], poll_limit)) {
            return false;
        }
    }

    return true;
}

usart_rx_status_t usart_read_byte(uint8_t *byte)
{
    const uint32_t status = USART1_ISR;

    if ((status & USART_RX_ERROR_MASK) != 0U) {
        USART1_ICR = USART_RX_ERROR_CLEAR_MASK;
        /* Drop the corrupt byte still in RDR. */
        if ((status & USART_ISR_RXNE) != 0U) {
            (void)USART1_RDR;
        }
        return USART_RX_ERROR;
    }

    if ((status & USART_ISR_RXNE) == 0U) {
        return USART_RX_EMPTY;
    }

    if (byte == 0) {
        (void)USART1_RDR;
        return USART_RX_ERROR;
    }

    *byte = (uint8_t)USART1_RDR;
    return USART_RX_DATA;
}

bool usart_write_str(const char *text, uint32_t poll_limit)
{
    /* ~(size_t)0 == SIZE_MAX */
    return usart_write_strn(text, ~(size_t)0, poll_limit);
}

bool usart_write_strn(const char *text, size_t max_len, uint32_t poll_limit)
{
    size_t i;

    if (text == 0) {
        return false;
    }

    for (i = 0U; i < max_len && text[i] != '\0'; i++) {
        if (!usart_write_byte((uint8_t)text[i], poll_limit)) {
            return false;
        }
    }

    return true;
}

bool usart_write_hex32(uint32_t value, uint32_t poll_limit)
{
    static const char hex[] = "0123456789ABCDEF";
    unsigned shift;

    if (!usart_write_str("0x", poll_limit)) {
        return false;
    }

    for (shift = USART_HEX_HIGH_NIBBLE_SHIFT;; shift -= USART_HEX_NIBBLE_BITS) {
        if (!usart_write_byte((uint8_t)hex[(value >> shift) & 0x0FU],
                              poll_limit)) {
            return false;
        }
        if (shift == 0U) {
            break;
        }
    }

    return true;
}

bool usart_flush(uint32_t poll_limit)
{
    return usart_wait_for(USART_ISR_TC, poll_limit);
}
