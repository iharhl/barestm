# ------------------------------------------------------------------------------
# Example: RTT logging on direct-reset firmware
#
# Links barestm::firmware_direct + barestm::log_rtt.
# ------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.20)
project(log_rtt_example C ASM)

# For a copied example, point this at your barestm checkout/submodule.
set(BARESTM_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH
    "barestm source checkout")

# Alternative: FetchContent_Declare()/FetchContent_MakeAvailable() can add
# barestm from a checkout or Git repository. See docs/consume.md.
add_subdirectory("${BARESTM_SOURCE_DIR}" barestm)

add_executable(log_rtt_fw main.c)

target_link_libraries(log_rtt_fw PRIVATE
    barestm::firmware_direct
    barestm::log_rtt
)

barestm_target_image(log_rtt_fw)
