# ------------------------------------------------------------------------------
# Reusable barestm startup package
#
# External firmware consumers FetchContent this repository and link one of:
#   barestm::firmware        - bootloader handoff
#   barestm::firmware_direct - direct-reset layout
#   barestm::startup         - vectors/C runtime/isr_reset + crash dump +
#                              memcpy/memset (custom linker)
#   barestm::malloc          - opt-in allocator
#   barestm::rtos_preempt    - opt-in preemptive kernel (not with malloc)
#   barestm::drivers         - low-layer peripherals
#   barestm::log_usart       - opt-in debug logging over USART1
#   barestm::log_rtt         - opt-in debug logging over SEGGER RTT
#
# Optional USART crash-dump diagnostics (set before FetchContent /
# add_subdirectory of this package):
#   CRASH_DUMP_UART_ENABLE
#   STARTUP_USART_BAUD_RATE / SYSTEM_CORE_CLOCK_HZ / STARTUP_USART_POLL_LIMIT
#
# Optional SEGGER RTT log backend (set before FetchContent /
# add_subdirectory of this package):
#   BARESTM_LOG_RTT
# ------------------------------------------------------------------------------

set(STACK_MARGIN 256 CACHE STRING
    "Bytes reserved below _estack for MSP")

# ------------------------------------------------------------------------------
# Optional USART crash-dump diagnostics
# ------------------------------------------------------------------------------
# Cache variables so a FetchContent consumer can opt in without editing this
# package. Crash-dump UART causes isr_reset to initialise USART1 before
# C runtime.
option(CRASH_DUMP_UART_ENABLE
       "Transmit crash dumps immediately over USART1" OFF)

set(STARTUP_USART_BAUD_RATE 115200 CACHE STRING
    "USART1 baud rate for the default reset clock")
set(STARTUP_USART_POLL_LIMIT 100000 CACHE STRING
    "Per-wait polling budget for bounded UART crash output")

# Clock default comes from the device pack (HSI48/4 on C011).
if(NOT DEFINED SYSTEM_CORE_CLOCK_HZ)
    message(FATAL_ERROR
        "SYSTEM_CORE_CLOCK_HZ must be set by the device pack "
        "(device/${STM32_DEVICE}/device.cmake)")
endif()

if(STARTUP_USART_BAUD_RATE LESS 1 OR SYSTEM_CORE_CLOCK_HZ LESS 1 OR
   STARTUP_USART_POLL_LIMIT LESS 1)
    message(FATAL_ERROR
        "USART clock, baud rate, and poll limit must be positive")
endif()

# Precompute USARTDIV at configure time so the firmware never needs a
# software divider (especially costly under -O0 debug builds).
math(EXPR STARTUP_USART_BRR
     "(${SYSTEM_CORE_CLOCK_HZ} + ${STARTUP_USART_BAUD_RATE} / 2) / ${STARTUP_USART_BAUD_RATE}")
if(STARTUP_USART_BRR LESS 1 OR STARTUP_USART_BRR GREATER 65535)
    message(FATAL_ERROR
        "USART BRR ${STARTUP_USART_BRR} is out of range for "
        "${SYSTEM_CORE_CLOCK_HZ} Hz / ${STARTUP_USART_BAUD_RATE} baud")
endif()

# ------------------------------------------------------------------------------
# barestm::startup - vectors, isr_reset, C runtime, crash dump
# ------------------------------------------------------------------------------
add_library(barestm_startup INTERFACE)
add_library(barestm::startup ALIAS barestm_startup)

target_sources(barestm_startup INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/startup.c
    ${CMAKE_CURRENT_SOURCE_DIR}/crash_dump.c
    ${CMAKE_CURRENT_SOURCE_DIR}/crash_dump_entry.c
    ${CMAKE_CURRENT_SOURCE_DIR}/system.c
    ${CMAKE_CURRENT_SOURCE_DIR}/mem.c
    ${STM32_DEVICE_DIR}/vectors.c
)
if(CRASH_DUMP_UART_ENABLE)
    target_sources(barestm_startup INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/crash_dump_uart.c
    )
endif()
target_include_directories(barestm_startup INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${STM32_DEVICE_DIR}
)
target_link_libraries(barestm_startup INTERFACE barestm::compile_options)
target_compile_definitions(barestm_startup INTERFACE
    CRASH_DUMP_UART_ENABLE=$<BOOL:${CRASH_DUMP_UART_ENABLE}>
    STARTUP_USART_BRR=${STARTUP_USART_BRR}U
    STARTUP_USART_POLL_LIMIT=${STARTUP_USART_POLL_LIMIT}U
)

# Crash-dump UART pulls the USART driver into every startup consumer.
if(CRASH_DUMP_UART_ENABLE)
    target_link_libraries(barestm_startup INTERFACE barestm::drivers)
endif()

# ------------------------------------------------------------------------------
# barestm::log_usart - opt-in debug logging over USART1 (bootloader or firmware)
# ------------------------------------------------------------------------------
# Linking this library enables the LOG_* macros from log.h and pulls the USART
# driver into the target.
add_library(barestm_log_usart INTERFACE)
add_library(barestm::log_usart ALIAS barestm_log_usart)

target_include_directories(barestm_log_usart INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(barestm_log_usart INTERFACE
    barestm::drivers
    barestm::compile_options
)
target_compile_definitions(barestm_log_usart INTERFACE
    BARESTM_LOG_ENABLE=1
    BARESTM_LOG_BACKEND_UART=1
)

# ------------------------------------------------------------------------------
# barestm::log_rtt - opt-in debug logging over SEGGER RTT (bootloader or
# firmware)
# ------------------------------------------------------------------------------
# Linking this library enables the LOG_* macros from log.h on RTT channel 0.
# The SEGGER RTT sources are fetched at configure time from SEGGER's official
# GitHub mirror (nothing is fetched unless this backend is enabled). Our
# SEGGER_RTT_Conf.h shadows the fetched configuration because core/ comes
# first in the include path. No peripherals are needed.
option(BARESTM_LOG_RTT
       "Opt-in SEGGER RTT debug log backend (fetches SEGGER RTT sources at configure time)" OFF)

if(BARESTM_LOG_RTT OR (DEFINED BL_DEBUG_LOG AND BL_DEBUG_LOG STREQUAL "rtt"))
    include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/segger_rtt.cmake)

    add_library(barestm_log_rtt INTERFACE)
    add_library(barestm::log_rtt ALIAS barestm_log_rtt)

    target_sources(barestm_log_rtt INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/log_rtt.c
        ${SEGGER_RTT_SOURCE_DIR}/RTT/SEGGER_RTT.c
    )
    target_include_directories(barestm_log_rtt INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${SEGGER_RTT_SOURCE_DIR}/RTT
    )
    target_link_libraries(barestm_log_rtt INTERFACE
        barestm::compile_options
    )
    target_compile_definitions(barestm_log_rtt INTERFACE
        BARESTM_LOG_ENABLE=1
        BARESTM_LOG_BACKEND_RTT=1
        BARESTM_RTT_BUFFER_SIZE=${BARESTM_RTT_BUFFER_SIZE}
    )
endif()

# ------------------------------------------------------------------------------
# barestm::malloc - lightweight allocator (opt-in)
# ------------------------------------------------------------------------------
add_library(barestm_malloc INTERFACE)
add_library(barestm::malloc ALIAS barestm_malloc)

target_sources(barestm_malloc INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/malloc.c
)
target_include_directories(barestm_malloc INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${STM32_DEVICE_DIR}
)
target_link_libraries(barestm_malloc INTERFACE barestm::compile_options)
target_compile_definitions(barestm_malloc INTERFACE
    BARESTM_HAS_MALLOC=1
    STACK_MARGIN=${STACK_MARGIN}U
)

# ------------------------------------------------------------------------------
# barestm::firmware - handoff layout (after the bootloader)
# ------------------------------------------------------------------------------
add_library(barestm_firmware INTERFACE)
add_library(barestm::firmware ALIAS barestm_firmware)
target_link_libraries(barestm_firmware INTERFACE barestm_startup)
target_link_options(barestm_firmware INTERFACE
    -T ${STM32_DEVICE_LINKER_DIR}/handoff.ld
    -L${BARESTM_CORE_LINKER_DIR}
    -L${STM32_DEVICE_LINKER_DIR}
    -Wl,--defsym=_stack_margin=${STACK_MARGIN}
    -Wl,--gc-sections
    -Wl,--print-memory-usage
    -nostdlib
)

# ------------------------------------------------------------------------------
# barestm::firmware_direct - full flash, no bootloader
# ------------------------------------------------------------------------------
add_library(barestm_firmware_direct INTERFACE)
add_library(barestm::firmware_direct ALIAS barestm_firmware_direct)
target_link_libraries(barestm_firmware_direct INTERFACE barestm_startup)
target_link_options(barestm_firmware_direct INTERFACE
    -T ${STM32_DEVICE_LINKER_DIR}/direct.ld
    -L${BARESTM_CORE_LINKER_DIR}
    -L${STM32_DEVICE_LINKER_DIR}
    -Wl,--defsym=_stack_margin=${STACK_MARGIN}
    -Wl,--gc-sections
    -Wl,--print-memory-usage
    -nostdlib
)
