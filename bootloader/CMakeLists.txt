option(BOOTLOADER_DEBUG_LOG_ENABLE
       "Enable bootloader debug logging over USART1" OFF)

add_executable(bootloader
    main.c
    fw_verify.c
    fw_jump.c
)

# Link startup + peripheral LL drivers.
target_link_libraries(bootloader PRIVATE
    stm32c011::startup
    ll_drivers
)

# Include bootloader-local headers.
target_include_directories(bootloader PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(bootloader PRIVATE
    BOOTLOADER_DEBUG_LOG_ENABLE=$<BOOL:${BOOTLOADER_DEBUG_LOG_ENABLE}>
)

add_flash_target(bootloader
    LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
    PAD_TO 4096
    DISASM
    SIZE_REPORT 4096
)
