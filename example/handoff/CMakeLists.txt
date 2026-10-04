# ------------------------------------------------------------------------------
# Example: bootloader handoff with packaged firmware and UART IAP
#
# Standalone FetchContent consumer of barestm::firmware.
# The Debug preset enables IAP and UART crash reporting.
# ------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.20)
project(handoff_example C ASM)

# For a copied example, point this at your barestm checkout/submodule.
set(BARESTM_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH
    "barestm source checkout")

# Options must be set before making the package available.
set(BARESTM_BUILD_BOOTLOADER ON CACHE BOOL "Build the handoff bootloader")
# Alternative: replace this FetchContent block with
# add_subdirectory("${BARESTM_SOURCE_DIR}" barestm). See docs/consume.md.
include(FetchContent)
FetchContent_Declare(barestm
    SOURCE_DIR "${BARESTM_SOURCE_DIR}"
    BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/barestm"
)
FetchContent_MakeAvailable(barestm)

add_executable(handoff_fw main.c)

target_link_libraries(handoff_fw PRIVATE
    barestm::firmware
)

target_compile_definitions(handoff_fw PRIVATE
    EXAMPLE_IAP_ENABLE=$<BOOL:${BL_IAP_ENABLE}>
)

barestm_target_image(handoff_fw FOOTER)
