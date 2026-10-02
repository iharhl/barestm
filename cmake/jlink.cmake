# ------------------------------------------------------------------------------
# J-Link flash / erase, plus a size report
#
#   barestm_jlink_load(<target> <address> [PACKAGED] [FLASH_TARGET <name>])
#
# Flashes <target>.bin, or <target>_packaged.bin with PACKAGED.
# Creates flash_<target>, or FLASH_TARGET if given. No-op without JLinkExe.
#
# In-tree:
#   cmake --build --preset arm-gcc-debug --target flash_all
# ------------------------------------------------------------------------------

# Prevent double include.
include_guard(GLOBAL)

find_program(JLINK_EXE JLinkExe)
find_program(JLINK_RTT_LOGGER JLinkRTTLogger)

# One probe can serve only one flash/erase job at a time in a Ninja build.
set_property(GLOBAL APPEND PROPERTY JOB_POOLS barestm_jlink=1)

function(barestm_jlink_load target address)
    cmake_parse_arguments(ARG "PACKAGED" "FLASH_TARGET" "" ${ARGN})

    if(NOT JLINK_EXE)
        return()
    endif()
    if(NOT TARGET ${target})
        message(FATAL_ERROR "barestm_jlink_load: unknown target ${target}")
    endif()

    if(ARG_FLASH_TARGET)
        set(_flash ${ARG_FLASH_TARGET})
    else()
        set(_flash flash_${target})
    endif()

    set(_base "$<TARGET_FILE_DIR:${target}>/$<TARGET_FILE_BASE_NAME:${target}>")
    if(ARG_PACKAGED)
        set(_bin "${_base}_packaged.bin")
    else()
        set(_bin "${_base}.bin")
    endif()

    set(_script "${CMAKE_BINARY_DIR}/jlink_${_flash}.jlink")
    file(GENERATE OUTPUT "${_script}" CONTENT
        "device ${STM32_JLINK_DEVICE}\nsi SWD\nspeed 4000\nconnect\nexec SetRestartOnClose = 0\nr\nloadfile \"${_bin}\" ${address}\nverifybin \"${_bin}\" ${address}\nr\ng\nq\n")

    add_custom_target(${_flash}
        COMMAND ${JLINK_EXE} -ExitOnError 1 -NoGui 1 -CommanderScript "${_script}"
        DEPENDS ${target}
        JOB_POOL barestm_jlink
        COMMENT "Flash ${target} @ ${address}"
        VERBATIM
    )
endfunction()

if(JLINK_EXE AND TARGET bootloader AND TARGET stub_fw)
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

# TODO: why size report here?
find_program(ARM_SIZE arm-none-eabi-size)
if(ARM_SIZE AND TARGET bootloader AND TARGET stub_fw)
    add_custom_target(size
        COMMAND ${ARM_SIZE} --format=berkeley
            ${CMAKE_BINARY_DIR}/bootloader/bootloader.elf
            ${CMAKE_BINARY_DIR}/tests/stub_fw/stub_fw.elf
        COMMENT "Memory usage (berkeley format)"
        VERBATIM
        DEPENDS bootloader stub_fw
    )
endif()

if(JLINK_RTT_LOGGER AND TARGET bootloader AND TARGET stub_fw)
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
