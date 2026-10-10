# ------------------------------------------------------------------------------
# Example: preemptive RTOS on direct-reset firmware
#
# Links barestm::firmware_direct + barestm::rtos_preempt.
# ------------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.20)
project(rtos_preempt_example C ASM)

# For a copied example, point this at your barestm checkout/submodule.
set(BARESTM_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH
    "barestm source checkout")

# The demo uses the RTOS watchdog.
set(RTOS_WDG_ENABLED ON)

# Alternative: FetchContent_Declare()/FetchContent_MakeAvailable() can add
# barestm from a checkout or Git repository. See docs/consume.md.
add_subdirectory("${BARESTM_SOURCE_DIR}" barestm)

add_executable(rtos_preempt_fw main.c)

target_link_libraries(rtos_preempt_fw PRIVATE
    barestm::firmware_direct
    barestm::rtos_preempt
)

barestm_target_image(rtos_preempt_fw)
