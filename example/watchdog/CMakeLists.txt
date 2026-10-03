# ------------------------------------------------------------------------------
# Example: independent watchdog on direct-reset firmware
#
# Links barestm::firmware_direct + barestm::drivers.
# ------------------------------------------------------------------------------

add_executable(iwdg_fw iwdg.c)

target_link_libraries(iwdg_fw PRIVATE
    barestm::firmware_direct
    barestm::drivers
)

barestm_target_image(iwdg_fw)

# ------------------------------------------------------------------------------
# Example: window watchdog on direct-reset firmware
#
# Links barestm::firmware_direct + barestm::drivers.
# ------------------------------------------------------------------------------

add_executable(wwdg_fw wwdg.c)

target_link_libraries(wwdg_fw PRIVATE
    barestm::firmware_direct
    barestm::drivers
)

barestm_target_image(wwdg_fw)
