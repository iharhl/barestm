#ifndef FW_FOOTER_H
#define FW_FOOTER_H

#include <stdint.h>

#include "layout.h"

/*
 * Firmware image footer - sits at the end of the firmware region
 * and is read by the bootloader before jumping.
 */

/*
 * Magic number identifying a valid firmware image.
 * Value 0x31313043 = ASCII "C011" as a little-endian 32-bit integer.
 * The bootloader rejects any image whose footer magic does not match.
 */
#define FW_MAGIC   0x31313043U

#define FW_VERSION_LEN 8U

/*
 * ASCII SemVer written into the FW_VERSION_LEN footer field
 * (fits up to "99.99.99") when packaging omits --version.
 */
#define FW_VERSION_DEFAULT "1.0.0"

/* Firmware image footer structure. */
typedef struct {
    uint32_t magic;                    /* FW_MAGIC                         */
    uint32_t image_size;               /* firmware image size in bytes     */
    uint32_t image_crc;                /* CRC-32/MPEG2 of the image        */
    char version[FW_VERSION_LEN];      /* ASCII SemVer "MAJOR.MINOR.PATCH" */
    uint32_t reserved[11];             /* reserved for future use          */
} fw_footer_t;

_Static_assert(sizeof(fw_footer_t) == FW_FOOTER_SIZE,
               "fw_footer_t must match the 64-byte partition footer");

#endif /* FW_FOOTER_H */
