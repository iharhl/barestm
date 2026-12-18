#ifndef SEGGER_RTT_CONF_H
#define SEGGER_RTT_CONF_H

/*
 * User configuration for the fetched SEGGER RTT sources. Used instead of the
 * RTT repo's Config/SEGGER_RTT_Conf.h, which is not on the include path of
 * barestm::log_rtt. Anything not defined here falls back to the defaults in
 * SEGGER_RTT_ConfDefaults.h.
 */

/* Byte-loop copy instead of libc memcpy (the target is freestanding). */
#define SEGGER_RTT_MEMCPY_USE_BYTELOOP 1

/*
 * The log uses channel 0. Up channels above it are for the application to set
 * up with SEGGER_RTT_ConfigUpBuffer(), e.g. for a trace recorder.
 */
#ifndef RTT_UP_BUFFERS
#define RTT_UP_BUFFERS 1
#endif
#define SEGGER_RTT_MAX_NUM_UP_BUFFERS   RTT_UP_BUFFERS
#define SEGGER_RTT_MAX_NUM_DOWN_BUFFERS 1

#ifndef RTT_BUFFER_SIZE
#define RTT_BUFFER_SIZE 256
#endif
#define BUFFER_SIZE_UP          RTT_BUFFER_SIZE

/* Skip an individual write if it does not fit. A line assembled from
   several writes can be partially dropped or interleaved. Never wait
   for a host: an unattended target must continue running. */
#define SEGGER_RTT_MODE_DEFAULT SEGGER_RTT_MODE_NO_BLOCK_SKIP

/* Private freestanding string helpers for the upstream RTT source. */
#include <stddef.h>

static inline size_t rtt_strlen(const char *s)
{
    const char *p = s;
    while (*p != '\0') {
        p++;
    }
    return (size_t)(p - s);
}

static inline char *rtt_strcpy(char *dest, const char *src)
{
    char *d = dest;
    while (*src != '\0') {
        *d++ = *src++;
    }
    *d = '\0';
    return dest;
}

#define STRLEN(a)         rtt_strlen((a))
#define STRCPY(dest, src) rtt_strcpy((dest), (src))

#endif /* SEGGER_RTT_CONF_H */
