# ------------------------------------------------------------------------------
# Reusable barestm startup package
#
# External firmware consumers FetchContent this repository and link one of:
#   barestm::firmware_handoff - bootloader handoff
#   barestm::firmware_direct  - direct-reset layout
#   barestm::startup          - vectors/C runtime/isr_reset + crash dump +
#                               memcpy/memset (custom linker)
#
# USART1 console and optional UART crash-dump diagnostics (set before
# FetchContent / add_subdirectory of this package):
#   CONSOLE_BAUD_RATE / SYSTEM_CORE_CLOCK_HZ
#   CRASH_DUMP_UART_ENABLED / CRASH_DUMP_UART_POLL_LIMIT
# ------------------------------------------------------------------------------

set(STACK_MARGIN 256 CACHE STRING
    "Bytes reserved below _estack for MSP")
if(NOT STACK_MARGIN MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "STACK_MARGIN must be a positive multiple of 8")
endif()
math(EXPR _stack_margin_alignment "${STACK_MARGIN} % 8")
if(NOT _stack_margin_alignment EQUAL 0)
    message(FATAL_ERROR "STACK_MARGIN must be a positive multiple of 8")
endif()

# ------------------------------------------------------------------------------
# USART1 console and optional UART crash-dump diagnostics
# ------------------------------------------------------------------------------
# Cache variables so a FetchContent consumer can opt in without editing this
# package.
option(CRASH_DUMP_UART_ENABLED
       "Send crash dumps over the USART1 console at fault time" OFF)

set(CONSOLE_BAUD_RATE 115200 CACHE STRING
    "USART1 console baud rate for the default reset clock")
set(CRASH_DUMP_UART_POLL_LIMIT 100000 CACHE STRING
    "Per-wait polling budget for bounded UART crash output")

# Clock default comes from the device pack (HSI48/4 on C011).
if(NOT DEFINED SYSTEM_CORE_CLOCK_HZ)
    message(FATAL_ERROR
        "SYSTEM_CORE_CLOCK_HZ must be set by the device pack "
        "(device/${STM32_DEVICE}/device.cmake)")
endif()

if(CONSOLE_BAUD_RATE LESS 1 OR SYSTEM_CORE_CLOCK_HZ LESS 1 OR
   CRASH_DUMP_UART_POLL_LIMIT LESS 1)
    message(FATAL_ERROR
        "USART clock, baud rate, and poll limit must be positive")
endif()

# Precompute USARTDIV at configure time so the firmware never needs a
# software divider (especially costly under -O0 debug builds).
math(EXPR CONSOLE_USART_BRR
     "(${SYSTEM_CORE_CLOCK_HZ} + ${CONSOLE_BAUD_RATE} / 2) / ${CONSOLE_BAUD_RATE}")
if(CONSOLE_USART_BRR LESS 1 OR CONSOLE_USART_BRR GREATER 65535)
    message(FATAL_ERROR
        "USART BRR ${CONSOLE_USART_BRR} is out of range for "
        "${SYSTEM_CORE_CLOCK_HZ} Hz / ${CONSOLE_BAUD_RATE} baud")
endif()

# ------------------------------------------------------------------------------
# barestm::startup - vectors, isr_reset, C runtime, crash dump
# ------------------------------------------------------------------------------
add_library(barestm_startup INTERFACE)
add_library(barestm::startup ALIAS barestm_startup)

target_sources(barestm_startup INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/startup.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bootdata.c
    ${CMAKE_CURRENT_SOURCE_DIR}/crash_dump.c
    ${STM32_ARCH_DIR}/exc_entry.S
    ${CMAKE_CURRENT_SOURCE_DIR}/system.c
    ${CMAKE_CURRENT_SOURCE_DIR}/mem.c
    ${STM32_DEVICE_DIR}/vectors.c
)
if(CRASH_DUMP_UART_ENABLED)
    target_sources(barestm_startup INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/crash_dump_uart.c
    )
endif()
target_include_directories(barestm_startup INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(barestm_startup INTERFACE barestm::device)
target_compile_definitions(barestm_startup INTERFACE
    $<$<BOOL:${CRASH_DUMP_UART_ENABLED}>:CRASH_DUMP_UART_ENABLED>
    CRASH_DUMP_UART_POLL_LIMIT=${CRASH_DUMP_UART_POLL_LIMIT}U
    CONSOLE_USART_BRR=${CONSOLE_USART_BRR}U
)

# Crash-dump UART pulls the USART driver into every startup consumer.
if(CRASH_DUMP_UART_ENABLED)
    target_link_libraries(barestm_startup INTERFACE barestm::drivers)
endif()

# ------------------------------------------------------------------------------
# barestm::firmware_handoff - handoff layout (after the bootloader)
# ------------------------------------------------------------------------------
add_library(barestm_firmware_handoff INTERFACE)
add_library(barestm::firmware_handoff ALIAS barestm_firmware_handoff)
target_link_libraries(barestm_firmware_handoff INTERFACE barestm_startup)
# Handoff images need the CRC footer; see barestm_target_image(FOOTER).
set_target_properties(barestm_firmware_handoff PROPERTIES
    INTERFACE_GEN_FW_FOOTER ON
    COMPATIBLE_INTERFACE_BOOL GEN_FW_FOOTER
)
target_link_options(barestm_firmware_handoff INTERFACE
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
