# ------------------------------------------------------------------------------
# Stub firmware (bootloader handoff @ 0x08001000)
#
# Test image for C runtime self-check and crash-dump exercises. Only main.c lives
# here; stm32c011::firmware supplies vectors, Reset_Handler, C runtime, crash dump,
# and the handoff linker script (footer reserved at the end of the region).
# ------------------------------------------------------------------------------

add_executable(stub_fw
    main.c
)

target_link_libraries(stub_fw PRIVATE stm32c011::firmware)

# Freestanding Cortex-M0+ flags for this target's .c files. Matching options
# also arrive via stm32c011::firmware -> stm32c011::startup.
target_compile_options(stub_fw PRIVATE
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

# Map path only; linker script and -nostdlib come from stm32c011::firmware.
target_link_options(stub_fw PRIVATE
    -Wl,-Map=stub_fw.map
)

set_target_properties(stub_fw PROPERTIES
    SUFFIX ".elf"
    POSITION_INDEPENDENT_CODE OFF
)

# ------------------------------------------------------------------------------
# Post-build: hex/bin + CRC footer packaging
# ------------------------------------------------------------------------------
find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)
find_program(UV uv REQUIRED)

add_custom_command(TARGET stub_fw POST_BUILD
    COMMAND ${ARM_OBJCOPY} -O ihex   $<TARGET_FILE:stub_fw> stub_fw.hex
    COMMAND ${ARM_OBJCOPY} -O binary $<TARGET_FILE:stub_fw>
            ${CMAKE_CURRENT_BINARY_DIR}/stub_fw.bin
    COMMAND ${UV} run --frozen --quiet --project ${CMAKE_SOURCE_DIR}
            append-footer
            ${CMAKE_CURRENT_BINARY_DIR}/stub_fw.bin
            ${CMAKE_CURRENT_BINARY_DIR}/stub_fw_packaged.bin
    COMMENT "Packaging test firmware with CRC footer..."
)
