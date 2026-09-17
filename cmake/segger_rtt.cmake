# ------------------------------------------------------------------------------
# Fetch the SEGGER RTT sources at configure time.
#
# Included only when the RTT backend is enabled (core/CMakeLists.txt or the
# host unit tests), so default builds stay fully offline.
#
# Sets SEGGER_RTT_SOURCE_DIR in the caller's scope (the fetched checkout).
#
# Override for offline / vendored use:
#   -DFETCHCONTENT_SOURCE_DIR_SEGGER_RTT=<path-to-RTT-checkout>
# ------------------------------------------------------------------------------

include_guard(GLOBAL)

include(FetchContent)

set(BARESTM_RTT_BUFFER_SIZE 256 CACHE STRING "RTT channel 0 output buffer bytes")
if(NOT BARESTM_RTT_BUFFER_SIZE MATCHES "^[0-9]+$" OR
   BARESTM_RTT_BUFFER_SIZE LESS 2 OR BARESTM_RTT_BUFFER_SIZE GREATER 4294967295)
    message(FATAL_ERROR "BARESTM_RTT_BUFFER_SIZE must be an integer from 2 to 4294967295")
endif()

FetchContent_Declare(segger_rtt
    GIT_REPOSITORY https://github.com/SEGGERMicro/RTT.git
    GIT_TAG        V8.58.0
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(segger_rtt)

# The fetched repo has no CMakeLists.txt, so MakeAvailable only populates.
set(SEGGER_RTT_SOURCE_DIR "${segger_rtt_SOURCE_DIR}")
