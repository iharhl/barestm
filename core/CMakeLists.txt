# ------------------------------------------------------------------------------
# Reusable STM32 startup package
#
# External firmware consumers FetchContent this repository and link one of:
#   stm32::firmware        - bootloader handoff
#   stm32::firmware_direct - direct-reset layout
#   stm32::startup         - vectors/C runtime/isr_reset + crash dump
#                            (custom linker)
#   stm32::malloc          - opt-in allocator + freestanding memcpy/memset
#   stm32::drivers         - low-layer peripherals
#
# Optional USART crash-dump diagnostics (set before FetchContent /
# add_subdirectory of this package):
#   CRASH_DUMP_UART_ENABLE
#   STARTUP_USART_BAUD_RATE / STARTUP_USART_CLOCK_HZ / STARTUP_USART_POLL_LIMIT
# ------------------------------------------------------------------------------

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
if(NOT DEFINED STARTUP_USART_CLOCK_HZ)
    message(FATAL_ERROR
        "STARTUP_USART_CLOCK_HZ must be set by the device pack "
        "(device/${STM32_DEVICE}/device.cmake)")
endif()

if(STARTUP_USART_BAUD_RATE LESS 1 OR STARTUP_USART_CLOCK_HZ LESS 1 OR
   STARTUP_USART_POLL_LIMIT LESS 1)
    message(FATAL_ERROR
        "USART clock, baud rate, and poll limit must be positive")
endif()

# Precompute USARTDIV at configure time so the firmware never needs a
# software divider (especially costly under -O0 debug builds).
math(EXPR STARTUP_USART_BRR
     "(${STARTUP_USART_CLOCK_HZ} + ${STARTUP_USART_BAUD_RATE} / 2) / ${STARTUP_USART_BAUD_RATE}")
if(STARTUP_USART_BRR LESS 1 OR STARTUP_USART_BRR GREATER 65535)
    message(FATAL_ERROR
        "USART BRR ${STARTUP_USART_BRR} is out of range for "
        "${STARTUP_USART_CLOCK_HZ} Hz / ${STARTUP_USART_BAUD_RATE} baud")
endif()

set(_STM32_CORE_LINKER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/linker)

# ------------------------------------------------------------------------------
# stm32::startup - vectors, isr_reset, C runtime, crash dump
# ------------------------------------------------------------------------------
add_library(stm32_startup INTERFACE)
add_library(stm32::startup ALIAS stm32_startup)

target_sources(stm32_startup INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/startup.c
    ${CMAKE_CURRENT_SOURCE_DIR}/crash_dump.c
    ${CMAKE_CURRENT_SOURCE_DIR}/crash_dump_entry.c
    ${CMAKE_CURRENT_SOURCE_DIR}/system.c
    ${STM32_DEVICE_DIR}/vectors.c
)
if(CRASH_DUMP_UART_ENABLE)
    target_sources(stm32_startup INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/crash_dump_uart.c
    )
endif()
target_include_directories(stm32_startup INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${STM32_DEVICE_DIR}
)
target_link_libraries(stm32_startup INTERFACE stm32::compile_options)
target_compile_definitions(stm32_startup INTERFACE
    CRASH_DUMP_UART_ENABLE=$<BOOL:${CRASH_DUMP_UART_ENABLE}>
    STARTUP_USART_BRR=${STARTUP_USART_BRR}U
    STARTUP_USART_POLL_LIMIT=${STARTUP_USART_POLL_LIMIT}U
)

# Crash-dump UART pulls the USART driver into every startup consumer.
if(CRASH_DUMP_UART_ENABLE)
    target_link_libraries(stm32_startup INTERFACE stm32::drivers)
endif()

# ------------------------------------------------------------------------------
# stm32::malloc - lightweight allocator (opt-in)
# ------------------------------------------------------------------------------
set(MALLOC_STACK_MARGIN 256 CACHE STRING "Stack margin above heap (bytes)")

add_library(stm32_malloc INTERFACE)
add_library(stm32::malloc ALIAS stm32_malloc)

target_sources(stm32_malloc INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/malloc.c
    ${CMAKE_CURRENT_SOURCE_DIR}/memcpy.c
)
target_include_directories(stm32_malloc INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${STM32_DEVICE_DIR}
)
target_link_libraries(stm32_malloc INTERFACE stm32::compile_options)
target_compile_definitions(stm32_malloc INTERFACE
    MALLOC_STACK_MARGIN=${MALLOC_STACK_MARGIN}U
)

# ------------------------------------------------------------------------------
# stm32::firmware - handoff layout (after the bootloader)
# ------------------------------------------------------------------------------
add_library(stm32_firmware INTERFACE)
add_library(stm32::firmware ALIAS stm32_firmware)
target_link_libraries(stm32_firmware INTERFACE stm32_startup)
target_link_options(stm32_firmware INTERFACE
    -T ${STM32_DEVICE_LINKER_DIR}/handoff.ld
    -L${_STM32_CORE_LINKER_DIR}
    -L${STM32_DEVICE_LINKER_DIR}
    -Wl,--gc-sections
    -Wl,--print-memory-usage
    -nostdlib
)

# ------------------------------------------------------------------------------
# stm32::firmware_direct - full flash, no bootloader
# ------------------------------------------------------------------------------
add_library(stm32_firmware_direct INTERFACE)
add_library(stm32::firmware_direct ALIAS stm32_firmware_direct)
target_link_libraries(stm32_firmware_direct INTERFACE stm32_startup)
target_link_options(stm32_firmware_direct INTERFACE
    -T ${STM32_DEVICE_LINKER_DIR}/direct.ld
    -L${_STM32_CORE_LINKER_DIR}
    -L${STM32_DEVICE_LINKER_DIR}
    -Wl,--gc-sections
    -Wl,--print-memory-usage
    -nostdlib
)
