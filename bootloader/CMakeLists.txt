# ------------------------------------------------------------------------------
# Bootloader image (4 KB @ 0x08000000)
#
# Application sources only. Vectors, Reset_Handler, C runtime init, and crash
# dump come from stm32c011::startup. The bootloader keeps its own linker script
# because the flash partition differs from the firmware layouts in common/linker/.
# ------------------------------------------------------------------------------

option(BOOTLOADER_DEBUG_LOG_ENABLE
       "Enable bootloader debug logging over USART1" OFF)

add_executable(bootloader
    main.c
    fw_verify.c
    fw_jump.c
)

# Startup + peripheral LL drivers.
target_link_libraries(bootloader PRIVATE
    stm32c011::startup
    ll_drivers
)

# Bootloader-local headers.
target_include_directories(bootloader PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(bootloader PRIVATE
    BOOTLOADER_DEBUG_LOG_ENABLE=$<BOOL:${BOOTLOADER_DEBUG_LOG_ENABLE}>
)

# Compiler flags for this target's .c files.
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

# Own 4 KB linker script; -nostdlib avoids pulling in a hosted C runtime.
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
# Post-build: size report and flashable artifacts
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
