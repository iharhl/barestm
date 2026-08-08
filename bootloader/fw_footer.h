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
#define FW_MAGIC        0x31313043U

/*
 * Firmware/footer version, stored as ASCII SemVer in the 8-byte field
 * (fits up to "99.99.99").
 */
#define FW_VERSION      "1.0.0"

/* Placeholder: accept any version until a minimum/exact policy is chosen. */
#define FW_VERSION_ACCEPT(v)  (1)

/* Firmware image footer structure. */
typedef struct {
    uint32_t magic;             /* FW_MAGIC                         */             
    uint32_t image_size;        /* firmware image size in bytes     */
    uint32_t image_crc;         /* CRC-32/MPEG2 of the image        */
    char     version[8];        /* ASCII SemVer "MAJOR.MINOR.PATCH" */
    uint32_t reserved[11];      /* reserved for future use          */
} fw_footer_t;

_Static_assert(sizeof(fw_footer_t) == FW_FOOTER_SIZE,
               "fw_footer_t must match the 64-byte partition footer");

#endif
