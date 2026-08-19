# ------------------------------------------------------------------------------
# Example: preemptive RTOS on direct-reset firmware
#
# Links barestm::firmware_direct + barestm::rtos_preempt (no malloc).
# ------------------------------------------------------------------------------

add_executable(rtos_preempt_fw main.c)

target_link_libraries(rtos_preempt_fw PRIVATE
    barestm::firmware_direct
    barestm::rtos_preempt
)

barestm_target_image(rtos_preempt_fw)
