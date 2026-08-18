# ------------------------------------------------------------------------------
# Example: barestm::startup + custom linker script
#
# Built by the top-level ARM project so CI proves a FetchContent-style
# consumer can link startup sources with its own MEMORY map.
# ------------------------------------------------------------------------------

add_executable(custom_fw main.c)

target_link_libraries(custom_fw PRIVATE barestm::startup)

barestm_target_image(custom_fw
    LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
)
