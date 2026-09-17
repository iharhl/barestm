# ------------------------------------------------------------------------------
# Example: barestm::startup + barestm::log_usart + custom linker script
#
# Built by the top-level ARM project so CI compiles a custom MEMORY map
# against barestm::startup. It does not exercise FetchContent; that path
# is tests/consume/.
# ------------------------------------------------------------------------------

add_executable(custom_fw main.c)

target_link_libraries(custom_fw PRIVATE
    barestm::startup
    barestm::log_usart
)

barestm_target_image(custom_fw
    LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
)
