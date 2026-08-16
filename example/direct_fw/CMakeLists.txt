# ------------------------------------------------------------------------------
# Example: direct-reset firmware (no bootloader, full flash)
#
# Links stm32::firmware_direct + the opt-in allocator.
# ------------------------------------------------------------------------------

add_executable(direct_fw main.c)

target_link_libraries(direct_fw PRIVATE
    stm32::firmware_direct
    stm32::malloc
)

stm32_target_image(direct_fw)
