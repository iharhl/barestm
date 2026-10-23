# ------------------------------------------------------------------------------
# barestm_target_image() / barestm_add_bootloader()
#
# Including this file only DEFINES the functions. Nothing runs until a
# CMakeLists.txt calls them.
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
#   barestm_add_bootloader(<name>)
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

set(BL_DEBUG_LOG "none" CACHE STRING
    "Bootloader debug log: none|usart|rtt")
set_property(CACHE BL_DEBUG_LOG PROPERTY STRINGS none usart rtt)
option(BL_IAP_ENABLED
       "Enable UART in-application firmware update" OFF)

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

    # Refuse handoff firmware with no footer.
    get_target_property(_link_libs ${target} LINK_LIBRARIES)
    if(NOT ARG_FOOTER AND _link_libs)
        foreach(_lib ${_link_libs})
            if(_lib STREQUAL "barestm::firmware" OR _lib STREQUAL "barestm_firmware")
                message(FATAL_ERROR
                    "barestm_target_image(${target}): handoff images require FOOTER")
            endif()
        endforeach()
    endif()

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
    # even when -T comes only from barestm::firmware{,_direct} INTERFACE options.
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
                    ${STM32_RAM_SIZE}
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

function(barestm_add_bootloader name)
    # Only supports Cortex-M0+ for now
    if(NOT STM32_CPU STREQUAL "cortex-m0plus")
        message(FATAL_ERROR
            "barestm_add_bootloader has no FPU/BASEPRI/MPU handoff for "
            "STM32_CPU=${STM32_CPU}.")
    endif()

    set(_bl_dir ${BARESTM_PACKAGE_ROOT}/bootloader)
    set(_srcs
        ${_bl_dir}/main.c
        ${_bl_dir}/fw_verify.c
        ${_bl_dir}/fw_jump.c
        ${STM32_ARCH_DIR}/enter_image.S
    )
    if(BL_IAP_ENABLED)
        list(APPEND _srcs ${_bl_dir}/fw_iap.c)
    endif()

    add_executable(${name} ${_srcs})
    target_link_libraries(${name} PRIVATE
        barestm::startup
        barestm::drivers
    )
    if(BL_DEBUG_LOG STREQUAL "usart")
        target_link_libraries(${name} PRIVATE barestm::log_usart)
    elseif(BL_DEBUG_LOG STREQUAL "rtt")
        target_link_libraries(${name} PRIVATE barestm::log_rtt)
    elseif(NOT BL_DEBUG_LOG STREQUAL "none")
        message(FATAL_ERROR
            "BL_DEBUG_LOG must be one of none|usart|rtt "
            "(got: ${BL_DEBUG_LOG}).")
    endif()
    target_include_directories(${name} PRIVATE ${_bl_dir})
    target_compile_definitions(${name} PRIVATE
        $<$<BOOL:${BL_IAP_ENABLED}>:BL_IAP_ENABLED>
    )
    barestm_target_image(${name}
        LINKER_SCRIPT ${STM32_DEVICE_LINKER_DIR}/bootloader.ld
        PAD_TO ${STM32_BL_SIZE}
        DISASM
        SIZE_REPORT ${STM32_BL_SIZE}
    )
endfunction()
