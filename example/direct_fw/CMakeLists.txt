# ------------------------------------------------------------------------------
# Example: direct-reset firmware (no bootloader, full flash)
#
# Links stm32c011::firmware_direct + the opt-in allocator.
# ------------------------------------------------------------------------------

add_executable(direct_fw main.c)

target_link_libraries(direct_fw PRIVATE
    stm32c011::firmware_direct
    stm32c011::malloc
)

add_flash_target(direct_fw
    LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/common/linker/firmware_direct.ld
)
