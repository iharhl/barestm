# ------------------------------------------------------------------------------
# Example: hardware CRC on direct-reset firmware
#
# Links barestm::firmware_direct + barestm::drivers.
# Checks complete and partial words against known CRC values.
# ------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.20)
project(crc_example C ASM)

# For a copied example, point this at your barestm checkout/submodule.
set(BARESTM_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH
    "barestm source checkout")

# Alternative: FetchContent_Declare()/FetchContent_MakeAvailable() can add
# barestm from a checkout or Git repository. See docs/consume.md.
add_subdirectory("${BARESTM_SOURCE_DIR}" barestm)

add_executable(crc_fw main.c)

target_link_libraries(crc_fw PRIVATE
    barestm::firmware_direct
    barestm::drivers
)

barestm_target_image(crc_fw)
