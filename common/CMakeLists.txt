# ------------------------------------------------------------------------------
# Reusable STM32C011 startup package
#
# External firmware consumers FetchContent this repository and link one of:
#   stm32c011::firmware        - bootloader handoff @ 0x08001000
#   stm32c011::firmware_direct - direct reset @ 0x08000000
#   stm32c011::startup         - vectors/CRT/Reset_Handler only (custom linker)
#
# Sources are INTERFACE so they compile into the consuming executable. That
# keeps strong crash-dump handlers from being dropped when weak vector aliases
# already satisfy the same symbols in a static archive.
# ------------------------------------------------------------------------------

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
# stm32c011::startup - vectors, Reset_Handler, CRT, crash dump
# ------------------------------------------------------------------------------
add_library(stm32c011_startup INTERFACE)
add_library(stm32c011::startup ALIAS stm32c011_startup)

target_sources(stm32c011_startup INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/startup.c
    ${CMAKE_CURRENT_SOURCE_DIR}/crash_dump.c
)
target_include_directories(stm32c011_startup INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_compile_options(stm32c011_startup INTERFACE
    ${STM32C011_COMPILE_OPTIONS}
)
target_compile_features(stm32c011_startup INTERFACE c_std_11)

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
