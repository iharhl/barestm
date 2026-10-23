# ------------------------------------------------------------------------------
# In-tree developer targets (this repo as CMake root only)
#
#   flash_bootloader / flash_fw / flash_all / erase - need JLinkExe
#   rtt  - log RTT channel 0 to rtt.log, needs JLinkRTTLogger
#   size - berkeley size of bootloader and stub_fw
#
#   cmake --build --preset arm-gcc-debug --target flash_all
# ------------------------------------------------------------------------------

include(${CMAKE_CURRENT_LIST_DIR}/jlink.cmake)

if(JLINK_EXE)
    barestm_jlink_load(bootloader ${STM32_FLASH_BASE} PACKAGED
        FLASH_TARGET flash_bootloader)
    barestm_jlink_load(stub_fw ${STM32_FW_BASE} PACKAGED FLASH_TARGET flash_fw)
    add_custom_target(flash_all DEPENDS flash_bootloader flash_fw)

    set(_erase "${CMAKE_BINARY_DIR}/jlink_erase.jlink")
    file(WRITE "${_erase}"
        "device ${STM32_JLINK_DEVICE}\nsi SWD\nspeed 4000\nconnect\nexec SetRestartOnClose = 0\nr\nerase\nq\n")
    add_custom_target(erase
        COMMAND ${JLINK_EXE} -ExitOnError 1 -NoGui 1 -CommanderScript "${_erase}"
        JOB_POOL barestm_jlink
        COMMENT "Mass-erase ${STM32_JLINK_DEVICE} flash"
        VERBATIM
    )
endif()

find_program(JLINK_RTT_LOGGER JLinkRTTLogger)
if(JLINK_RTT_LOGGER)
    add_custom_target(rtt
        COMMAND ${JLINK_RTT_LOGGER}
            -Device ${STM32_JLINK_DEVICE}
            -If SWD
            -Speed 4000
            -RTTChannel 0
            ${CMAKE_BINARY_DIR}/rtt.log
        COMMENT "Log RTT channel 0 -> ${CMAKE_BINARY_DIR}/rtt.log (Ctrl-C to stop)"
        VERBATIM
    )
endif()

find_program(ARM_SIZE arm-none-eabi-size)
if(ARM_SIZE)
    add_custom_target(size
        COMMAND ${ARM_SIZE} --format=berkeley
            $<TARGET_FILE:bootloader>
            $<TARGET_FILE:stub_fw>
        COMMENT "Memory usage (berkeley format)"
        VERBATIM
    )
endif()
