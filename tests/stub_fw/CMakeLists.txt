add_executable(stub_fw
    startup.c
    main.c
    ${CMAKE_SOURCE_DIR}/common/startup_runtime.c
    ${CMAKE_SOURCE_DIR}/common/crash_dump.c
)

target_include_directories(stub_fw PRIVATE
    ${CMAKE_SOURCE_DIR}/common
)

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

target_link_options(stub_fw PRIVATE
    -T ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
    -Wl,--gc-sections
    -Wl,-Map=stub_fw.map
    -nostdlib
)

set_target_properties(stub_fw PROPERTIES
    SUFFIX ".elf"
    POSITION_INDEPENDENT_CODE OFF
)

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
