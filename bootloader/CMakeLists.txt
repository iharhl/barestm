add_executable(bootloader
    startup.c
    main.c
    fw_verify.c
    fw_jump.c
    ${CMAKE_SOURCE_DIR}/common/startup_runtime.c
    ${CMAKE_SOURCE_DIR}/common/crash_dump.c
)

# Link with LL drivers
target_link_libraries(bootloader PRIVATE ll_drivers)

# Include register definitions
target_include_directories(bootloader PRIVATE
    ${CMAKE_SOURCE_DIR}/common
)

# Provide compiler flags
target_compile_options(bootloader PRIVATE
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

# Provide linker flags
# -nostdlib avoids pulling in any C runtime startup or syscall stubs.
target_link_options(bootloader PRIVATE
    -T ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
    -Wl,--gc-sections
    -Wl,-Map=bootloader.map
    -nostdlib
)

set_target_properties(bootloader PROPERTIES
    SUFFIX ".elf"
    # Cortex-M code runs directly from flash at a fixed address - PIC is irrelevant.
    POSITION_INDEPENDENT_CODE OFF
)

# ------------------------------------------------------------------------------
# Post Build: Size Report and File Generation
# ------------------------------------------------------------------------------
find_program(ARM_SIZE    arm-none-eabi-size    REQUIRED)
find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)
find_program(ARM_OBJDUMP arm-none-eabi-objdump REQUIRED)
find_program(UV uv REQUIRED)

add_custom_command(TARGET bootloader POST_BUILD
    COMMAND ${CMAKE_SOURCE_DIR}/cmake/size_report.sh $<TARGET_FILE:bootloader>
    COMMAND ${ARM_OBJCOPY} -O ihex   $<TARGET_FILE:bootloader> bootloader.hex
    COMMAND ${ARM_OBJCOPY} -O binary $<TARGET_FILE:bootloader> bootloader.bin
    COMMAND ${UV} run --frozen --quiet --project ${CMAKE_SOURCE_DIR}
            pad-bin bootloader.bin bootloader_packaged.bin
    COMMAND ${ARM_OBJDUMP} -S -d $<TARGET_FILE:bootloader> > bootloader.dis
    COMMENT "Bootloader built — memory usage:"
)

# Make the post-build step available as a custom command
add_custom_target(bootloader_post
    DEPENDS bootloader
)
