#include "flash.h"
#include "device.h"

#ifdef FLASH_HOST_TEST
#include <string.h>
extern uint8_t flash_host_mem[FLASH_SIZE];
/* OR'd into FLASH_SR after a host-emulated erase/program, before wait. */
extern uint32_t flash_host_sr_or;
#endif /* FLASH_HOST_TEST */

#define FLASH_SR_ERRORS                                                      \
    (FLASH_SR_OPERR | FLASH_SR_PROGERR | FLASH_SR_WRPERR | FLASH_SR_PGAERR | \
     FLASH_SR_SIZERR | FLASH_SR_PGSERR)

/* This driver is the C0 family implementation of the granule contract. */
_Static_assert(FLASH_PROGRAM_SIZE == 8U, "C0 flash programs 64-bit words");

/* Software hang guard for flash wait. */
#define FLASH_WAIT_SPINS 1000000U

/*
 * Wait until flash is idle, then check error flags.
 * Returns 0 on timeout or sticky SR errors.
 */
static int flash_wait(void)
{
    uint32_t spins = FLASH_WAIT_SPINS;

    while ((FLASH_SR & (FLASH_SR_BSY1 | FLASH_SR_CFGBSY)) != 0U) {
        if (--spins == 0U) {
            return 0;
        }
    }

    return (FLASH_SR & FLASH_SR_ERRORS) == 0U;
}

static void flash_clear_errors(void)
{
#ifdef FLASH_HOST_TEST
    /* SR error bits are cleared by writing 1 on the MCU. The host
       test has to do the reverse as it is a plain uint32_t value. */
    FLASH_SR &= ~(FLASH_SR_ERRORS | FLASH_SR_EOP);
#else
    FLASH_SR = FLASH_SR_ERRORS | FLASH_SR_EOP;
#endif
}

int flash_unlock(void)
{
    if ((FLASH_CR & FLASH_CR_LOCK) == 0U) {
        return 1;
    }

    FLASH_KEYR = FLASH_KEY1;
    FLASH_KEYR = FLASH_KEY2;

#ifdef FLASH_HOST_TEST
    /* Fake the HW op for host tests. */
    FLASH_CR &= ~FLASH_CR_LOCK;
#endif

    return (FLASH_CR & FLASH_CR_LOCK) == 0U;
}

void flash_lock(void)
{
    FLASH_CR |= FLASH_CR_LOCK;
}

int flash_erase_page(uint32_t page)
{
    if (page >= FLASH_PAGE_COUNT) {
        return 0;
    }

    if ((FLASH_CR & FLASH_CR_LOCK) != 0U) {
        return 0;
    }

    /* RM0490 Rev6 p.61: steps 1-3. */
    flash_clear_errors();
    if (!flash_wait()) {
        return 0;
    }

    /* RM0490 Rev6 p.61: steps 4-5. */
    FLASH_CR = ((page << FLASH_CR_PNB_POS) & FLASH_CR_PNB) | FLASH_CR_PER;
    FLASH_CR |= FLASH_CR_STRT;

#ifdef FLASH_HOST_TEST
    /* Fake the HW erase op for host tests. */
    memset(flash_host_mem + page * FLASH_PAGE_SIZE, FLASH_ERASED_BYTE,
           FLASH_PAGE_SIZE);
    FLASH_SR |= flash_host_sr_or;
#endif

    /* RM0490 Rev6 p.61: step 6. */
    if (!flash_wait()) {
        FLASH_CR &= ~FLASH_CR_PER;
        return 0;
    }

    FLASH_CR &= ~FLASH_CR_PER;
    return 1;
}

int flash_program(uint32_t addr, const uint8_t buf[FLASH_PROGRAM_SIZE])
{
    if ((addr < FLASH_BASE) ||
        (addr + FLASH_PROGRAM_SIZE) > (FLASH_BASE + FLASH_SIZE) ||
        (addr % FLASH_PROGRAM_SIZE) != 0U) {
        return 0;
    }

    if ((FLASH_CR & FLASH_CR_LOCK) != 0U) {
        return 0;
    }

    /* Assemble the 64-bit word; no alignment assumptions on buf. */
    uint32_t lo = (uint32_t)buf[0] | (uint32_t)buf[1] << 8 |
                  (uint32_t)buf[2] << 16 | (uint32_t)buf[3] << 24;
    uint32_t hi = (uint32_t)buf[4] | (uint32_t)buf[5] << 8 |
                  (uint32_t)buf[6] << 16 | (uint32_t)buf[7] << 24;

    /* RM0490 Rev6 p.63: steps 1-3. */
    flash_clear_errors();
    if (!flash_wait()) {
        return 0;
    }

    /* RM0490 Rev6 p.63: steps 4-5. */
    FLASH_CR |= FLASH_CR_PG;
#ifdef FLASH_HOST_TEST
    /* Fake the HW flash write op for host tests. */
    memcpy(flash_host_mem + (addr - FLASH_BASE), &lo, sizeof lo);
    memcpy(flash_host_mem + (addr - FLASH_BASE) + sizeof(uint32_t), &hi,
           sizeof hi);
    FLASH_SR |= FLASH_SR_EOP | flash_host_sr_or;
#else
    *(volatile uint32_t *)addr                      = lo;
    *(volatile uint32_t *)(addr + sizeof(uint32_t)) = hi;
#endif

    /* RM0490 Rev6 p.63: steps 6-8. */
    if (!flash_wait()) {
        FLASH_CR &= ~FLASH_CR_PG;
        return 0;
    }
    if ((FLASH_SR & FLASH_SR_EOP) == 0U) {
        FLASH_CR &= ~FLASH_CR_PG;
        return 0;
    }
    flash_clear_errors();

    /* RM0490 Rev6 p.63: step 9. */
    FLASH_CR &= ~FLASH_CR_PG;

    return 1;
}
