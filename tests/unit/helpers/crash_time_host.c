#include "crash_time_host.h"

#include "crash_dump.h"

uint32_t crash_dump_timestamp_cb(void)
{
    return CRASH_TIME_HOST_VALUE;
}
