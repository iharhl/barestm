# ------------------------------------------------------------------------------
# STM32C011xx device pack
#
# Included from the package root after STM32_DEVICE is validated.
# Sets CPU flags, memory sizes, J-Link identity, and barestm::compile_options.
# ------------------------------------------------------------------------------

set(STM32_DEVICE_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(STM32_DEVICE_LINKER_DIR "${STM32_DEVICE_DIR}/linker")

set(STM32_CPU cortex-m0plus)
set(STM32_JLINK_DEVICE STM32C011F6)

set(STM32_FLASH_BASE "0x08000000")
set(STM32_FW_BASE "0x08001000")
set(STM32_FLASH_SIZE 32768)
set(STM32_RAM_SIZE 6144)
set(STM32_BL_SIZE 4096)
set(STM32_DUMP_RESERVE 64)

# Reset USART clock (HSI48 / HSIDIV=4 -> 12 MHz). Override via cache
# before FetchContent / add_subdirectory; core/ validates BRR from this.
if(NOT DEFINED STARTUP_USART_CLOCK_HZ)
    set(STARTUP_USART_CLOCK_HZ 12000000 CACHE STRING
        "USART1 peripheral clock frequency")
endif()

add_library(barestm_compile_options INTERFACE)
add_library(barestm::compile_options ALIAS barestm_compile_options)

target_compile_features(barestm_compile_options INTERFACE c_std_11)

target_compile_options(barestm_compile_options INTERFACE
    -mcpu=${STM32_CPU}
    -mthumb
    -ffreestanding
    -ffunction-sections
    -fdata-sections
    -Wall
    -Wextra
    -Wpedantic
)
