# ------------------------------------------------------------------------------
# Reusable STM32C011 startup package
#
# External firmware consumers FetchContent this repository and link one of:
#   stm32c011::firmware        - bootloader handoff @ 0x08001000
#   stm32c011::firmware_direct - direct-reset layout @ 0x08000000
#   stm32c011::startup         - vectors/C runtime/Reset_Handler only (custom linker)
#
# Sources are INTERFACE so they compile into the consuming executable. That
# keeps strong crash-dump handlers from being dropped when weak vector aliases
# already satisfy the same symbols in a static archive.
#
# Optional USART crash-dump diagnostics (set before FetchContent /
# add_subdirectory of this package):
#   STM32C011_CRASH_DUMP_UART_ENABLE
#   STM32C011_USART_BAUD_RATE / STM32C011_USART_CLOCK_HZ / STM32C011_USART_POLL_LIMIT
# ------------------------------------------------------------------------------

# ------------------------------------------------------------------------------
# Optional USART crash-dump diagnostics
# ------------------------------------------------------------------------------
# Cache variables so a FetchContent consumer can opt in without editing this
# package. Crash-dump UART causes Reset_Handler to initialise USART1 before
# C runtime.
option(STM32C011_CRASH_DUMP_UART_ENABLE
       "Transmit crash dumps immediately over USART1" OFF)

set(STM32C011_USART_BAUD_RATE 115200 CACHE STRING
    "USART1 baud rate for the default 12 MHz reset clock")
set(STM32C011_USART_CLOCK_HZ 12000000 CACHE STRING
    "USART1 peripheral clock frequency")
set(STM32C011_USART_POLL_LIMIT 100000 CACHE STRING
    "Per-wait polling budget for bounded UART crash output")

if(STM32C011_USART_BAUD_RATE LESS 1 OR STM32C011_USART_CLOCK_HZ LESS 1 OR
   STM32C011_USART_POLL_LIMIT LESS 1)
    message(FATAL_ERROR
        "USART clock, baud rate, and poll limit must be positive")
endif()

# Precompute USARTDIV at configure time so the firmware never needs a
# software divider (especially costly under -O0 debug builds).
math(EXPR STM32C011_USART_BRR
     "(${STM32C011_USART_CLOCK_HZ} + ${STM32C011_USART_BAUD_RATE} / 2) / ${STM32C011_USART_BAUD_RATE}")
if(STM32C011_USART_BRR LESS 1 OR STM32C011_USART_BRR GREATER 65535)
    message(FATAL_ERROR
        "USART BRR ${STM32C011_USART_BRR} is out of range for "
        "${STM32C011_USART_CLOCK_HZ} Hz / ${STM32C011_USART_BAUD_RATE} baud")
endif()

# Shared freestanding flags propagated to every consumer of stm32c011::startup.
set(STM32C011_COMPILE_OPTIONS
    -mcpu=cortex-m0plus
    -mthumb
    -ffreestanding
    -ffunction-sections
    -fdata-sections
    -Wall
    -Wextra
    -Wpedantic
    $<$<CONFIG:Debug>:-g -O0 -DDEBUG>
    $<$<CONFIG:Release>:-Os -DRELEASE>
)

set(STM32C011_LINK_OPTIONS
    -Wl,--gc-sections
    -nostdlib
)

# ------------------------------------------------------------------------------
# stm32c011::startup - vectors, Reset_Handler, C runtime, crash dump
# ------------------------------------------------------------------------------
add_library(stm32c011_startup INTERFACE)
add_library(stm32c011::startup ALIAS stm32c011_startup)

target_sources(stm32c011_startup INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/startup.c
    ${CMAKE_CURRENT_SOURCE_DIR}/crash_dump.c
)
if(STM32C011_CRASH_DUMP_UART_ENABLE)
    target_sources(stm32c011_startup INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/crash_dump_uart.c
    )
endif()
target_include_directories(stm32c011_startup INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_compile_options(stm32c011_startup INTERFACE
    ${STM32C011_COMPILE_OPTIONS}
)
target_compile_features(stm32c011_startup INTERFACE c_std_11)
target_compile_definitions(stm32c011_startup INTERFACE
    STM32C011_CRASH_DUMP_UART_ENABLE=$<BOOL:${STM32C011_CRASH_DUMP_UART_ENABLE}>
    STM32C011_USART_BRR=${STM32C011_USART_BRR}U
    STM32C011_USART_POLL_LIMIT=${STM32C011_USART_POLL_LIMIT}U
)

# Crash-dump UART pulls the USART driver into every startup consumer. Bootloader
# debug logging alone does not: the bootloader already links ll_drivers for CRC.
if(STM32C011_CRASH_DUMP_UART_ENABLE)
    target_link_libraries(stm32c011_startup INTERFACE ll_drivers)
endif()

# ------------------------------------------------------------------------------
# stm32c011::firmware - handoff layout (after the 4 KB bootloader)
# ------------------------------------------------------------------------------
add_library(stm32c011_firmware INTERFACE)
add_library(stm32c011::firmware ALIAS stm32c011_firmware)
target_link_libraries(stm32c011_firmware INTERFACE stm32c011_startup)
target_link_options(stm32c011_firmware INTERFACE
    -T ${CMAKE_CURRENT_SOURCE_DIR}/linker/firmware_handoff.ld
    ${STM32C011_LINK_OPTIONS}
)

# ------------------------------------------------------------------------------
# stm32c011::firmware_direct - full flash, no bootloader
# ------------------------------------------------------------------------------
add_library(stm32c011_firmware_direct INTERFACE)
add_library(stm32c011::firmware_direct ALIAS stm32c011_firmware_direct)
target_link_libraries(stm32c011_firmware_direct INTERFACE stm32c011_startup)
target_link_options(stm32c011_firmware_direct INTERFACE
    -T ${CMAKE_CURRENT_SOURCE_DIR}/linker/firmware_direct.ld
    ${STM32C011_LINK_OPTIONS}
)
