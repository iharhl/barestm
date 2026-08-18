# ------------------------------------------------------------------------------
# Example: direct-reset firmware (no bootloader, full flash)
#
# Links barestm::firmware_direct + the opt-in allocator.
# ------------------------------------------------------------------------------

add_executable(direct_fw main.c)

target_link_libraries(direct_fw PRIVATE
    barestm::firmware_direct
    barestm::malloc
)

barestm_target_image(direct_fw)
