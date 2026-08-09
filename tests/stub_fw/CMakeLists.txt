# ------------------------------------------------------------------------------
# Stub firmware (bootloader handoff)
#
# Test image for C runtime self-check and crash-dump exercises.
# ------------------------------------------------------------------------------

add_executable(stub_fw
    main.c
)

target_link_libraries(stub_fw PRIVATE stm32c011::firmware)

add_flash_target(stub_fw
    LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/common/linker/firmware_handoff.ld
    FOOTER
)
