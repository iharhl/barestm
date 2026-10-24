# ------------------------------------------------------------------------------
# barestm_target_image()
#
# Including this file only DEFINES the function. Nothing runs until a
# CMakeLists.txt calls it.
#
#   barestm_target_image(<target>
#       [LINKER_SCRIPT <path.ld>]  # optional if a package INTERFACE already -T
#       [PAD_TO <bytes>]     # pad .bin to this size -> <target>_packaged.{bin,hex}
#                            # hex VMA is STM32_FLASH_BASE (bootloader)
#       [FOOTER]             # append-footer -> <target>_packaged.{bin,hex}
#                            # hex VMA is STM32_FW_BASE (handoff firmware)
#       [DISASM]             # objdump -S -d -> <target>.dis
#       [SIZE_REPORT <flash_partition_bytes>]  # cmake/size_report.sh after link
#   )
#
# Sets linker options and a POST_BUILD step for .hex/.bin (and optional
# packaging to _packaged.bin / _packaged.hex).
# PAD_TO and FOOTER are mutually exclusive packaging modes.
# ------------------------------------------------------------------------------

get_filename_component(BARESTM_PACKAGE_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(BARESTM_PACKAGE_ROOT "${BARESTM_PACKAGE_ROOT}" CACHE INTERNAL
    "Root of the barestm source package")
set(BARESTM_CORE_LINKER_DIR "${BARESTM_PACKAGE_ROOT}/core/linker" CACHE INTERNAL
    "Path to core/linker (sections.ld)")

# Release images link with LTO unless BARESTM_LTO is OFF. Debug ones do not.
option(BARESTM_LTO "Link Release images with link-time optimization" ON)
if(BARESTM_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT _barestm_lto OUTPUT _barestm_lto_error LANGUAGES C)
    if(NOT _barestm_lto)
        set(BARESTM_LTO OFF CACHE BOOL
            "Link Release images with link-time optimization" FORCE)
        message(WARNING
            "BARESTM_LTO is not supported, turned OFF: ${_barestm_lto_error}")
    endif()
endif()

function(barestm_target_image target)
    set(options DISASM FOOTER)
    set(oneValueArgs LINKER_SCRIPT PAD_TO SIZE_REPORT)
    cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "" ${ARGN})

    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "barestm_target_image(${target}): unknown arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()

    if(ARG_KEYWORDS_MISSING_VALUES)
        message(FATAL_ERROR
            "barestm_target_image(${target}): missing values for: ${ARG_KEYWORDS_MISSING_VALUES}")
    endif()

    if(ARG_PAD_TO AND ARG_FOOTER)
        message(FATAL_ERROR
            "barestm_target_image(${target}): PAD_TO and FOOTER are mutually exclusive")
    endif()

    # barestm::firmware_handoff requires GEN_FW_FOOTER=ON (COMPATIBLE_INTERFACE_BOOL),
    # so CMake rejects a handoff image without FOOTER at generate time.
    set_property(TARGET ${target} PROPERTY GEN_FW_FOOTER ${ARG_FOOTER})

    set_target_properties(${target} PROPERTIES
        SUFFIX ".elf"
        POSITION_INDEPENDENT_CODE OFF
    )

    # Linker script search path so INCLUDE sections.ld / ivt.ld resolve.
    # -T comes from LINKER_SCRIPT and/or a package INTERFACE (firmware*).
    # STACK_MARGIN is the cache var from core/CMakeLists.txt.
    target_link_options(${target} PRIVATE
        -L${BARESTM_CORE_LINKER_DIR}
        -L${STM32_DEVICE_LINKER_DIR}
        -Wl,-Map=$<TARGET_FILE_DIR:${target}>/$<TARGET_FILE_BASE_NAME:${target}>.map
        -Wl,--defsym=_stack_margin=${STACK_MARGIN}
        -Wl,--gc-sections
        -Wl,--print-memory-usage
        -nostdlib
    )

    # Always depend on shared SECTIONS + device MEMORY maps so edits relink
    # even when -T comes only from the barestm::firmware_handoff /
    # barestm::firmware_direct INTERFACE options.
    set(_link_depends
        "${BARESTM_CORE_LINKER_DIR}/sections.ld"
        "${STM32_DEVICE_LINKER_DIR}/handoff.ld"
        "${STM32_DEVICE_LINKER_DIR}/direct.ld"
        "${STM32_DEVICE_LINKER_DIR}/bootloader.ld"
        "${STM32_DEVICE_LINKER_DIR}/ivt.ld"
    )
    if(ARG_LINKER_SCRIPT)
        target_link_options(${target} PRIVATE -T ${ARG_LINKER_SCRIPT})
        list(APPEND _link_depends "${ARG_LINKER_SCRIPT}")
    endif()

    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS ${_link_depends})

    # Release LTO. Code generation runs at link time, so the section flags
    # are repeated there for --gc-sections and per-symbol map entries.
    # Keep memcpy/memset out of LTO: it could prune them as unused before
    # code generation inserts implicit calls to them.
    if(BARESTM_LTO)
        set_property(TARGET ${target} PROPERTY
            INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
        target_link_options(${target} PRIVATE
            $<$<CONFIG:Release>:-ffunction-sections -fdata-sections>)
        set_source_files_properties(${BARESTM_PACKAGE_ROOT}/core/mem.c
            TARGET_DIRECTORY ${target}
            PROPERTIES COMPILE_OPTIONS -fno-lto)
    endif()

    find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)
    find_program(ARM_OBJDUMP arm-none-eabi-objdump)

    set(_elf "$<TARGET_FILE:${target}>")
    set(_dir "$<TARGET_FILE_DIR:${target}>")
    set(_base "$<TARGET_FILE_BASE_NAME:${target}>")

    set(_post_cmds)

    if(ARG_SIZE_REPORT)
        list(APPEND _post_cmds
            COMMAND ${BARESTM_PACKAGE_ROOT}/cmake/size_report.sh ${_elf}
                    ${ARG_SIZE_REPORT}
                    ${STM32_SRAM_SIZE}
                    ${STM32_FLASH_SIZE}
                    ${STM32_BOOTDATA_SIZE}
        )
    endif()

    list(APPEND _post_cmds
        COMMAND ${ARM_OBJCOPY} -O ihex ${_elf} ${_dir}/${_base}.hex
        COMMAND ${ARM_OBJCOPY} -O binary ${_elf} ${_dir}/${_base}.bin
    )

    if(ARG_PAD_TO)
        set(_pack_origin ${STM32_FLASH_BASE})
        list(APPEND _post_cmds
            COMMAND ${ARM_OBJCOPY} -I binary -O binary --gap-fill 0xFF
                    --pad-to ${ARG_PAD_TO}
                    ${_dir}/${_base}.bin ${_dir}/${_base}_packaged.bin
        )
    elseif(ARG_FOOTER)
        set(_pack_origin ${STM32_FW_BASE})
        find_program(UV uv REQUIRED)
        list(APPEND _post_cmds
            COMMAND ${UV} run --frozen --quiet --project ${BARESTM_PACKAGE_ROOT}
                    append-footer
                    ${_dir}/${_base}.bin
                    ${_dir}/${_base}_packaged.bin
        )
    endif()

    # Packaged .bin has no VMA. Emit ihex so GDB / Cortex-Debug can load it.
    if(ARG_PAD_TO OR ARG_FOOTER)
        list(APPEND _post_cmds
            COMMAND ${ARM_OBJCOPY} -I binary -O ihex
                    --change-addresses ${_pack_origin}
                    ${_dir}/${_base}_packaged.bin
                    ${_dir}/${_base}_packaged.hex
        )
    endif()

    if(ARG_DISASM AND ARM_OBJDUMP)
        list(APPEND _post_cmds
            COMMAND ${ARM_OBJDUMP} -S -d ${_elf} > ${_dir}/${_base}.dis
        )
    endif()

    add_custom_command(TARGET ${target} POST_BUILD
        ${_post_cmds}
        COMMENT "Post-build artifacts for ${target}"
        VERBATIM
    )
endfunction()
