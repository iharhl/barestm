# ------------------------------------------------------------------------------
# Example: direct-reset firmware (no bootloader, full flash @ 0x08000000)
#
# Built by the top-level ARM project so CI proves stm32c011::firmware_direct
# links. In a separate repo the equivalent is:
#
#   FetchContent_MakeAvailable(stm32_baremetal)
#   add_executable(my_fw main.c)
#   target_link_libraries(my_fw PRIVATE stm32c011::firmware_direct)
# ------------------------------------------------------------------------------

find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)

add_executable(direct_fw main.c)

# Vectors, Reset_Handler, C runtime, crash dump, and the direct-reset linker script.
target_link_libraries(direct_fw PRIVATE stm32c011::firmware_direct)

# Freestanding Cortex-M0+ flags for this target's .c files. Matching options
# also arrive via stm32c011::firmware_direct -> stm32c011::startup.
target_compile_options(direct_fw PRIVATE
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

# Map path only; linker script and -nostdlib come from stm32c011::firmware_direct.
target_link_options(direct_fw PRIVATE -Wl,-Map=direct_fw.map)

set_target_properties(direct_fw PROPERTIES
    SUFFIX ".elf"
    POSITION_INDEPENDENT_CODE OFF
)

# ------------------------------------------------------------------------------
# Post-build: hex/bin for flashing at 0x08000000
# ------------------------------------------------------------------------------
add_custom_command(TARGET direct_fw POST_BUILD
    COMMAND ${ARM_OBJCOPY} -O ihex $<TARGET_FILE:direct_fw> direct_fw.hex
    COMMAND ${ARM_OBJCOPY} -O binary $<TARGET_FILE:direct_fw> direct_fw.bin
    COMMENT "Direct-reset example firmware artifacts"
)
