#include "stm32c011xx.h"
#include "rcc.h"
#include "usart.h"

#define USART_RX_ERROR_MASK \
    (USART_ISR_PE | USART_ISR_FE | USART_ISR_NE | USART_ISR_ORE)
#define USART_ERROR_CLEAR_MASK \
    (USART_ICR_PECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_ORECF)

static int usart_wait_for(uint32_t flag, uint32_t poll_limit)
{
    for (;;) {
        if ((USART1_ISR & flag) != 0U) {
            return 1;
        }
        if (poll_limit != 0U && --poll_limit == 0U) {
            return 0;
        }
    }
}

int usart_init(uint32_t brr)
{
    if (brr == 0U || brr > 0xFFFFU) {
        return 0;
    }

    rcc_enable_gpioa_clock();
    rcc_enable_usart1_clock();

    /* PA0/PA1: AF4, push-pull, no pull. */
    GPIOA_MODER = (GPIOA_MODER & ~(GPIOA_PA0_MODE_MASK | GPIOA_PA1_MODE_MASK)) |
                  (GPIO_MODER_ALTERNATE << 0) | (GPIO_MODER_ALTERNATE << 2);
    GPIOA_OTYPER &= ~(GPIOA_PA0_PIN | GPIOA_PA1_PIN);
    GPIOA_PUPDR &= ~(GPIOA_PA0_MODE_MASK | GPIOA_PA1_MODE_MASK);
    GPIOA_AFRL = (GPIOA_AFRL & ~(GPIOA_PA0_AFR_MASK | GPIOA_PA1_AFR_MASK)) |
                 GPIOA_PA0_AF4 | GPIOA_PA1_AF4;

    /* Disable before changing BRR and frame configuration. */
    USART1_CR1 = 0U; /* 8 data bits, no parity, 16x oversampling. */
    USART1_CR2 = 0U; /* 1 stop bit. */
    USART1_CR3 = 0U; /* No flow control, DMA, or FIFO. */
    USART1_BRR = brr;
    USART1_ICR = USART_ERROR_CLEAR_MASK | USART_ICR_TCCF;

    /* Enable USART transmitter & receiver. */
    USART1_CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;

    return 1;
}

void usart_deinit(void)
{
    if ((RCC_APBENR2 & RCC_APBENR2_USART1EN) == 0U) {
        return;
    }

    (void)usart_flush(0U);
    USART1_CR1 = 0U;

    if ((RCC_IOPENR & RCC_IOPENR_GPIOAEN) != 0U) {
        GPIOA_MODER =
            (GPIOA_MODER & ~(GPIOA_PA0_MODE_MASK | GPIOA_PA1_MODE_MASK)) |
            (GPIO_MODER_ANALOG << 0) | (GPIO_MODER_ANALOG << 2);
        GPIOA_AFRL &= ~(GPIOA_PA0_AFR_MASK | GPIOA_PA1_AFR_MASK);
        rcc_disable_gpioa_clock();
    }

    rcc_disable_usart1_clock();
}

int usart_write_byte(uint8_t byte, uint32_t poll_limit)
{
    if (!usart_wait_for(USART_ISR_TXE, poll_limit)) {
        return 0;
    }

    USART1_TDR = byte;
    return 1;
}

__attribute__((unused)) int usart_write(const uint8_t *data,
                                        size_t byte_count,
                                        uint32_t poll_limit)
{
    size_t i;

    for (i = 0; i < byte_count; i++) {
        if (!usart_write_byte(data[i], poll_limit)) {
            return 0;
        }
    }

    return 1;
}

usart_rx_status_t usart_read_byte(uint8_t *byte)
{
    const uint32_t status = USART1_ISR;

    if ((status & USART_RX_ERROR_MASK) != 0U) {
        USART1_ICR = USART_ERROR_CLEAR_MASK;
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

uint8_t usart_read_byte_blocking(void)
{
    uint8_t byte = 0U;

    for (;;) {
        if (usart_read_byte(&byte) == USART_RX_DATA) {
            return byte;
        }
    }
}

int usart_write_str(const char *text, uint32_t poll_limit)
{
    if (text == 0) {
        return 0;
    }

    while (*text != '\0') {
        if (!usart_write_byte((uint8_t)*text, poll_limit)) {
            return 0;
        }
        text++;
    }

    return 1;
}

int usart_write_hex32(uint32_t value, uint32_t poll_limit)
{
    static const char hex[] = "0123456789ABCDEF";
    unsigned int shift;

    if (!usart_write_str("0x", poll_limit)) {
        return 0;
    }

    for (shift = 28U;; shift -= 4U) {
        if (!usart_write_byte((uint8_t)hex[(value >> shift) & 0x0FU],
                              poll_limit)) {
            return 0;
        }
        if (shift == 0U) {
            break;
        }
    }

    return 1;
}

int usart_flush(uint32_t poll_limit)
{
    return usart_wait_for(USART_ISR_TC, poll_limit);
}
