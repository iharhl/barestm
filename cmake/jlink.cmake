# ------------------------------------------------------------------------------
# J-Link flash / erase targets and a size report (top-level builds only)
#
# Requires bootloader and stub_fw targets to already exist — include this after
# add_subdirectory(bootloader) and add_subdirectory(tests/stub_fw).
#
#   cmake --build --preset arm-gcc-debug --target flash_all
#   cmake --build --preset arm-gcc-debug --target erase
#   cmake --build --preset arm-gcc-debug --target size
#
# Skipped silently when JLinkExe / arm-none-eabi-size are not on PATH.
# ------------------------------------------------------------------------------

# Layout must match common/layout.h.
set(FLASH_BASE 0x08000000)
set(FW_BASE 0x08001000)

find_program(JLINK_EXE JLinkExe)
if(JLINK_EXE)
    set(_jlink_connect "${CMAKE_BINARY_DIR}/jlink_connect.jlink")
    file(WRITE "${_jlink_connect}"
        "device STM32C011F6\nsi SWD\nspeed 4000\nconnect\n")

    add_custom_target(flash_bootloader
        COMMAND ${JLINK_EXE} -CommanderScript "${_jlink_connect}"
            -CommanderScript "${CMAKE_BINARY_DIR}/jlink_load_bl.jlink"
        DEPENDS bootloader
        COMMENT "Flash bootloader @ ${FLASH_BASE}"
        VERBATIM
    )
    file(WRITE "${CMAKE_BINARY_DIR}/jlink_load_bl.jlink"
        "loadfile ${CMAKE_BINARY_DIR}/bootloader/bootloader.bin ${FLASH_BASE}\nr\nq\n"
    )

    add_custom_target(flash_fw
        COMMAND ${JLINK_EXE} -CommanderScript "${_jlink_connect}"
            -CommanderScript "${CMAKE_BINARY_DIR}/jlink_load_fw.jlink"
        DEPENDS stub_fw
        COMMENT "Flash packaged stub firmware @ ${FW_BASE}"
        VERBATIM
    )
    file(WRITE "${CMAKE_BINARY_DIR}/jlink_load_fw.jlink"
        "loadfile ${CMAKE_BINARY_DIR}/tests/stub_fw/stub_fw_packaged.bin ${FW_BASE}\nr\nq\n"
    )

    add_custom_target(flash_all DEPENDS flash_bootloader flash_fw)

    add_custom_target(erase
        COMMAND ${JLINK_EXE} -CommanderScript "${_jlink_connect}"
            -CommanderScript "${CMAKE_BINARY_DIR}/jlink_erase.jlink"
        COMMENT "Mass-erase STM32C011 flash"
        VERBATIM
    )
    file(WRITE "${CMAKE_BINARY_DIR}/jlink_erase.jlink" "erase\nq\n")
endif()

find_program(ARM_SIZE arm-none-eabi-size)
if(ARM_SIZE)
    add_custom_target(size
        COMMAND ${ARM_SIZE} --format=berkeley
            ${CMAKE_BINARY_DIR}/bootloader/bootloader.elf
            ${CMAKE_BINARY_DIR}/tests/stub_fw/stub_fw.elf
        COMMENT "Memory usage (berkeley format)"
        DEPENDS bootloader stub_fw
    )
endif()
