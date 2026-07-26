#ifndef FW_FOOTER_H
#define FW_FOOTER_H

#include <stdint.h>

/*
 * Firmware image footer — sits at the end of the firmware region
 * (FW_FOOTER = 0x08007FC0) and is read by the bootloader before jumping.
 *
 * MEMORY LAYOUT (flash):
 *   0x08000000  +-------------------------+
 *               | Bootloader (4 KB)       |
 *   0x08000FFF  |                         |
 *   0x08001000  +-------------------------+
 *               | Firmware vector table   |  <- FW_BASE (SCB_VTOR)
 *               | & code (.text, .rodata) |
 *               | & padding (0xFF)        |
 *   0x08007FBF  | (up to 28 KB - 64 B)    |
 *   0x08007FC0  +-------------------------+
 *               | fw_footer_t (64 B)      |  <- FW_FOOTER
 *   0x08007FFF  +-------------------------+
 *
 * The firmware image starts at FW_BASE, so SCB_VTOR points directly
 * there — no alignment padding is required before the vector table
 * (the flash page boundary is already 256-byte aligned).
 */

/*
 * Magic number identifying a valid firmware image.
 * Value 0x31313043 = ASCII "C011" as a little-endian 32-bit integer.
 * The bootloader rejects any image whose footer magic does not match.
 */
#define FW_MAGIC        0x31313043U

/*
 * Firmware/footer version, stored as NUL-terminated ASCII SemVer in the
 * 8-byte `version` field (fits up to "99.99.99"). Stored as bytes so it
 * is directly readable in a hex dump.
 */
#define FW_VERSION  "1.0.0"

/* Placeholder: accept any version until a minimum/exact policy is chosen. */
#define FW_VERSION_ACCEPT(v)  (1)

/* Base address of the firmware region in flash (after bootloader). */
#define FW_BASE         0x08001000U

/* Size of the firmware region in flash (28 KB = 32 KB - 4 KB). */
#define FW_SIZE         (32 * 1024 - 4 * 1024)

/* Size of the firmware footer in bytes. */
#define FW_FOOTER_SIZE  64

/* Address of the footer: last FW_FOOTER_SIZE bytes of the FW region. */
#define FW_FOOTER       (FW_BASE + FW_SIZE - FW_FOOTER_SIZE)

/*
 * Firmware image footer structure.
 * Total size: 64 bytes.
 */
typedef struct __attribute__((packed)) {
    uint32_t magic;          /* FW_MAGIC                                */
    uint32_t image_size;     /* firmware image size in bytes            */
    uint32_t image_crc;      /* CRC-32/MPEG2 of the image               */
    char     version[8];     /* ASCII SemVer "MAJOR.MINOR.PATCH" (NUL)  */
    uint32_t reserved[11];   /* reserved for future use                 */
} fw_footer_t;

#endif
