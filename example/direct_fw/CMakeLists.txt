# ------------------------------------------------------------------------------
# Example: direct-reset firmware (no bootloader, full flash)
#
# Built by the top-level ARM project so CI proves stm32c011::firmware_direct
# links.
# ------------------------------------------------------------------------------

find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)

add_executable(direct_fw main.c)

target_link_libraries(direct_fw PRIVATE stm32c011::firmware_direct)

add_flash_target(direct_fw
    LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/common/linker/firmware_direct.ld
)
