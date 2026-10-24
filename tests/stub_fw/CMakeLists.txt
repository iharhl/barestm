# ------------------------------------------------------------------------------
# Stub firmware (bootloader handoff)
#
# Test image for C runtime self-check and crash-dump exercises.
# ------------------------------------------------------------------------------

add_executable(stub_fw
    main.c
)

target_link_libraries(stub_fw PRIVATE barestm::firmware_handoff)

barestm_target_image(stub_fw
    FOOTER
)
