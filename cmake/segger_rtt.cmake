# ------------------------------------------------------------------------------
# Fetch the SEGGER RTT sources at configure time for barestm::log_rtt.
#
# FetchContent_MakeAvailable implements (in order):
#   1. FETCHCONTENT_SOURCE_DIR_SEGGER_RTT points at a checkout (vendored)
#      - uses it, no network
#   2. the checkout is already populated in FETCHCONTENT_BASE_DIR by an
#      earlier configure - reuses it, no network
#   3. otherwise - clones from SEGGER's official GitHub mirror; an offline
#      first configure would fail
#
# Sets SEGGER_RTT_SOURCE_DIR in the caller's scope.
#
# Override for offline / vendored use:
#   -DFETCHCONTENT_SOURCE_DIR_SEGGER_RTT=<path-to-RTT-checkout>
# ------------------------------------------------------------------------------

include_guard(GLOBAL)

include(FetchContent)

set(RTT_BUFFER_SIZE 256 CACHE STRING "RTT channel 0 output buffer bytes")
if(NOT RTT_BUFFER_SIZE MATCHES "^[0-9]+$" OR
   RTT_BUFFER_SIZE LESS 2 OR RTT_BUFFER_SIZE GREATER 4294967295)
    message(FATAL_ERROR "RTT_BUFFER_SIZE must be an integer from 2 to 4294967295")
endif()
set(RTT_UP_BUFFERS 1 CACHE STRING
    "RTT up buffers, channel 0 is the log, the rest are for application")
if(NOT RTT_UP_BUFFERS MATCHES "^[0-9]+$" OR RTT_UP_BUFFERS LESS 1)
    message(FATAL_ERROR "RTT_UP_BUFFERS=${RTT_UP_BUFFERS} must be a positive integer")
endif()

FetchContent_Declare(segger_rtt
    GIT_REPOSITORY https://github.com/SEGGERMicro/RTT.git
    GIT_TAG        V8.58.0
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(segger_rtt)

# The fetched repo has no CMakeLists.txt, so MakeAvailable only populates.
set(SEGGER_RTT_SOURCE_DIR "${segger_rtt_SOURCE_DIR}")
