#include "flash.h"
#include "device.h"

/*
 * Word store into the flash array. Host tests override it before
 * including this file.
 */
#ifndef FLASH_WRITE_WORD
#define FLASH_WRITE_WORD(addr, word) (*(volatile uint32_t *)(addr) = (word))
#endif

#define FLASH_SR_ERRORS                                                      \
    (FLASH_SR_OPERR | FLASH_SR_PROGERR | FLASH_SR_WRPERR | FLASH_SR_PGAERR | \
     FLASH_SR_SIZERR | FLASH_SR_PGSERR)

/* This driver is the C0 family implementation of the granule contract. */
_Static_assert(FLASH_PROGRAM_SIZE == 8U, "C0 flash programs 64-bit words");

/*
 * PG enables programming while EOPIE is set only because the C0 raises
 * SR.EOP only while EOPIE is set. The program checks EOP to confirm the
 * write finished.
 */
#define FLASH_CR_PROGRAM (FLASH_CR_PG | FLASH_CR_EOPIE)

/* Software hang guard for flash wait. */
#define FLASH_WAIT_SPINS 1000000U

/*
 * Wait until flash is idle, then check error flags.
 * Returns false on timeout or sticky SR errors.
 */
static bool flash_wait(void)
{
    uint32_t spins = FLASH_WAIT_SPINS;

    while ((FLASH_SR & (FLASH_SR_BSY1 | FLASH_SR_CFGBSY)) != 0U) {
        if (--spins == 0U) {
            return false;
        }
    }

    return (FLASH_SR & FLASH_SR_ERRORS) == 0U;
}

/* Clear the error flags and EOP left by an earlier operation. */
static void flash_clear_errors(void)
{
    FLASH_SR = FLASH_SR_ERRORS | FLASH_SR_EOP;
}

bool flash_unlock(void)
{
    if ((FLASH_CR & FLASH_CR_LOCK) == 0U) {
        return true;
    }

    FLASH_KEYR = FLASH_KEY1;
    FLASH_KEYR = FLASH_KEY2;

    return (FLASH_CR & FLASH_CR_LOCK) == 0U;
}

void flash_lock(void)
{
    FLASH_CR |= FLASH_CR_LOCK;
}

bool flash_erase_page(uint32_t page)
{
    if (page >= FLASH_PAGE_COUNT) {
        return false;
    }

    if ((FLASH_CR & FLASH_CR_LOCK) != 0U) {
        return false;
    }

    /* RM0490 Rev6 p.61: steps 1-3. */
    flash_clear_errors();
    if (!flash_wait()) {
        return false;
    }

    /* RM0490 Rev6 p.61: steps 4-5. */
    FLASH_CR = ((page << FLASH_CR_PNB_POS) & FLASH_CR_PNB) | FLASH_CR_PER;
    FLASH_CR |= FLASH_CR_STRT;

    /* RM0490 Rev6 p.61: step 6. */
    if (!flash_wait()) {
        FLASH_CR &= ~FLASH_CR_PER;
        return false;
    }

    FLASH_CR &= ~FLASH_CR_PER;
    return true;
}

bool flash_program(uint32_t addr, const uint8_t buf[FLASH_PROGRAM_SIZE])
{
    if ((addr < FLASH_BASE) ||
        (addr + FLASH_PROGRAM_SIZE) > (FLASH_BASE + FLASH_SIZE) ||
        (addr % FLASH_PROGRAM_SIZE) != 0U) {
        return false;
    }

    if ((FLASH_CR & FLASH_CR_LOCK) != 0U) {
        return false;
    }

    /* Assemble the 64-bit word. */
    uint32_t lo = (uint32_t)buf[0] | (uint32_t)buf[1] << 8 |
                  (uint32_t)buf[2] << 16 | (uint32_t)buf[3] << 24;
    uint32_t hi = (uint32_t)buf[4] | (uint32_t)buf[5] << 8 |
                  (uint32_t)buf[6] << 16 | (uint32_t)buf[7] << 24;

    /* RM0490 Rev6 p.63: steps 1-3. */
    flash_clear_errors();
    if (!flash_wait()) {
        return false;
    }

    /* RM0490 Rev6 p.63: steps 4-5. */
    FLASH_CR |= FLASH_CR_PROGRAM;
    FLASH_WRITE_WORD(addr, lo);
    FLASH_WRITE_WORD(addr + sizeof(uint32_t), hi);

    /* RM0490 Rev6 p.63: steps 6-8. */
    if (!flash_wait()) {
        FLASH_CR &= ~FLASH_CR_PROGRAM;
        return false;
    }
    if ((FLASH_SR & FLASH_SR_EOP) == 0U) {
        FLASH_CR &= ~FLASH_CR_PROGRAM;
        return false;
    }
    flash_clear_errors();

    /* RM0490 Rev6 p.63: step 9. */
    FLASH_CR &= ~FLASH_CR_PROGRAM;

    return true;
}
