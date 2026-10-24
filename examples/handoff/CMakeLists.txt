# ------------------------------------------------------------------------------
# Example: bootloader handoff with packaged firmware and UART IAP
#
# Standalone FetchContent consumer of barestm::firmware_handoff.
# ------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.20)
project(handoff_example C ASM)

# For a copied example, point this at your barestm checkout/submodule.
set(BARESTM_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH
    "barestm source checkout")

# Options must be set before making the package available.
# The handoff bootloader is built by default, so the example can be flashed
# as a complete bootloader + firmware pair. Set this to OFF if the device
# already has a bootloader and only the firmware should be built.
set(BARESTM_BUILD_BOOTLOADER ON)
# The demo uses UART IAP and reports crash dumps over UART.
set(BL_IAP_ENABLED ON)
set(CRASH_DUMP_UART_ENABLED ON)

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
    barestm::firmware_handoff
    barestm::drivers
)

barestm_target_image(handoff_fw FOOTER)
