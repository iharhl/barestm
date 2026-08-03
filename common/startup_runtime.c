#include "startup.h"

/* Symbols supplied by each image's linker script. */
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sidata;
extern uint32_t _sbss;
extern uint32_t _ebss;

void runtime_init(void)
{
    const uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

    /* Copy initialised data from its flash load address into RAM. */
    while (dst != &_edata) {
        *dst++ = *src++;
    }

    /* Clear zero-initialised data in RAM. */
    dst = &_sbss;
    while (dst != &_ebss) {
        *dst++ = 0U;
    }
}
