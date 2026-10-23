# ------------------------------------------------------------------------------
# J-Link flashing for package consumers
#
#   barestm_jlink_load(<target> <address> [PACKAGED] [FLASH_TARGET <name>])
#
# Flashes <target>.bin, or <target>_packaged.bin with PACKAGED.
# Creates flash_<target>, or FLASH_TARGET if given. No-op without JLinkExe.
#
# In-tree flash_all / erase / size / rtt targets: cmake/dev_targets.cmake.
# ------------------------------------------------------------------------------

# Prevent double include.
include_guard(GLOBAL)

find_program(JLINK_EXE JLinkExe)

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
