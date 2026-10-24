# ------------------------------------------------------------------------------
# STM32C011xx device pack
#
# Included from the package root after STM32_DEVICE is validated.
# Sets CPU flags, memory sizes, J-Link identity, barestm::compile_options, and
# barestm::device (this pack's headers plus its CPU-core layer).
# ------------------------------------------------------------------------------

set(STM32_DEVICE_DIR "${CMAKE_CURRENT_LIST_DIR}" CACHE INTERNAL
    "Selected device pack directory")
set(STM32_DEVICE_LINKER_DIR "${STM32_DEVICE_DIR}/linker" CACHE INTERNAL
    "Device MEMORY / ivt linker scripts")

set(STM32_CPU cortex-m0plus CACHE INTERNAL "ARM -mcpu name")
set(STM32_JLINK_DEVICE STM32C011F6 CACHE INTERNAL "J-Link device string")

set(STM32_FLASH_BASE "0x08000000" CACHE INTERNAL "Flash ORIGIN")
set(STM32_FW_BASE "0x08001000" CACHE INTERNAL "Handoff firmware ORIGIN")
set(STM32_FLASH_SIZE 32768 CACHE INTERNAL "Flash size in bytes")
set(STM32_SRAM_SIZE 6144 CACHE INTERNAL "SRAM size in bytes")
set(STM32_BL_SIZE 4096 CACHE INTERNAL "Bootloader size bytes")
set(STM32_BOOTDATA_SIZE 128 CACHE INTERNAL "SRAM boot-data region size in bytes")

# Reset HSISYS (HSI48 / HSIDIV=4 -> 12 MHz). Override via cache before
# FetchContent / add_subdirectory. USART BRR, IAP SysTick, and any
# firmware SysTick all use this one number.
if(NOT DEFINED SYSTEM_CORE_CLOCK_HZ)
    set(SYSTEM_CORE_CLOCK_HZ 12000000 CACHE STRING
        "Core / USART clock frequency at reset (Hz)")
endif()

add_library(barestm_compile_options INTERFACE)
add_library(barestm::compile_options ALIAS barestm_compile_options)

target_compile_features(barestm_compile_options INTERFACE c_std_11)

target_compile_definitions(barestm_compile_options INTERFACE
    SYSTEM_CORE_CLOCK_HZ=${SYSTEM_CORE_CLOCK_HZ}U
)

target_compile_options(barestm_compile_options INTERFACE
    -mcpu=${STM32_CPU}
    -mthumb
    -ffreestanding
    -ffunction-sections
    -fdata-sections
    -fno-builtin-memcpy
    -fno-builtin-memset
    -Wall
    -Wextra
    -Wpedantic
)

# Link `gcc` lib for compiler arithmetic helpers such as `__aeabi_uidiv`
target_link_libraries(barestm_compile_options INTERFACE
    -mcpu=${STM32_CPU}
    -mthumb
    gcc
)

# CPU-core layer for this part.
include(${CMAKE_CURRENT_LIST_DIR}/../arch/armv6m/arch.cmake)

add_library(barestm_device INTERFACE)
add_library(barestm::device ALIAS barestm_device)
target_include_directories(barestm_device INTERFACE
    ${STM32_DEVICE_DIR}
    ${STM32_ARCH_DIR}
)
target_link_libraries(barestm_device INTERFACE barestm::compile_options)
