# ------------------------------------------------------------------------------
# add_flash_target() - link + flashable artifacts for a bare-metal ELF target
#
# Including this file only DEFINES the function. Nothing runs until a
# CMakeLists.txt calls:
#
#   add_flash_target(<target>
#       LINKER_SCRIPT <path.ld>
#       [PAD_TO <bytes>]     # objcopy --pad-to -> <target>_packaged.bin
#       [FOOTER]             # uv run append-footer -> <target>_packaged.bin
#       [DISASM]             # objdump -S -d -> <target>.dis
#       [SIZE_REPORT <flash_partition_bytes>]  # cmake/size_report.sh after link
#   )
#
# Sets linker options (script, map, --gc-sections, --print-memory-usage,
# -nostdlib) and a POST_BUILD step for .hex/.bin (and optional packaging).
# ------------------------------------------------------------------------------

set(STM32_LINKER_DIR "${CMAKE_SOURCE_DIR}/common/linker")

# Layout limits for size_report.sh (must match common/layout.h).
set(MCU_FLASH_MAX 32768)
set(MCU_RAM_MAX 6144)
set(DUMP_RESERVE 64)

function(add_flash_target target)
    set(options DISASM FOOTER)
    set(oneValueArgs LINKER_SCRIPT PAD_TO SIZE_REPORT)
    cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "" ${ARGN})

    if(NOT ARG_LINKER_SCRIPT)
        message(FATAL_ERROR "add_flash_target: LINKER_SCRIPT required")
    endif()

    set_target_properties(${target} PROPERTIES
        SUFFIX ".elf"
        POSITION_INDEPENDENT_CODE OFF
    )

    # Linker script search path so INCLUDE sections.ld resolves.
    target_link_options(${target} PRIVATE
        -T ${ARG_LINKER_SCRIPT}
        -L ${STM32_LINKER_DIR}
        -Wl,-Map=$<TARGET_FILE_DIR:${target}>/$<TARGET_FILE_BASE_NAME:${target}>.map
        -Wl,--gc-sections
        -Wl,--print-memory-usage
        -nostdlib
    )

    # Relink when the shared sections body or the per-image script changes.
    set_property(TARGET ${target} APPEND PROPERTY
        LINK_DEPENDS "${ARG_LINKER_SCRIPT}" "${STM32_LINKER_DIR}/sections.ld"
    )

    find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)
    find_program(ARM_OBJDUMP arm-none-eabi-objdump)

    set(_elf "$<TARGET_FILE:${target}>")
    set(_dir "$<TARGET_FILE_DIR:${target}>")
    set(_base "$<TARGET_FILE_BASE_NAME:${target}>")

    set(_post_cmds)

    if(ARG_SIZE_REPORT)
        list(APPEND _post_cmds
            COMMAND ${CMAKE_SOURCE_DIR}/cmake/size_report.sh ${_elf}
                    ${ARG_SIZE_REPORT}
                    ${MCU_RAM_MAX}
                    ${MCU_FLASH_MAX}
                    ${DUMP_RESERVE}
        )
    endif()

    list(APPEND _post_cmds
        COMMAND ${ARM_OBJCOPY} -O ihex ${_elf} ${_dir}/${_base}.hex
        COMMAND ${ARM_OBJCOPY} -O binary ${_elf} ${_dir}/${_base}.bin
    )

    # Pad the .bin (not the ELF): empty .data with LMA==VMA in SRAM would make
    # --pad-to on the ELF grow to hundreds of MB.
    if(ARG_PAD_TO)
        list(APPEND _post_cmds
            COMMAND ${ARM_OBJCOPY} -I binary -O binary --gap-fill 0xFF
                    --pad-to ${ARG_PAD_TO}
                    ${_dir}/${_base}.bin ${_dir}/${_base}_packaged.bin
        )
    endif()

    if(ARG_FOOTER)
        find_program(UV uv REQUIRED)
        list(APPEND _post_cmds
            COMMAND ${UV} run --frozen --quiet --project ${CMAKE_SOURCE_DIR}
                    append-footer
                    ${_dir}/${_base}.bin
                    ${_dir}/${_base}_packaged.bin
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
