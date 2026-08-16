# ------------------------------------------------------------------------------
# Stub firmware (bootloader handoff)
#
# Test image for C runtime self-check and crash-dump exercises.
# ------------------------------------------------------------------------------

add_executable(stub_fw
    main.c
)

target_link_libraries(stub_fw PRIVATE stm32::firmware)

stm32_target_image(stub_fw
    FOOTER
)
