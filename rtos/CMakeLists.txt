# ------------------------------------------------------------------------------
# barestm::rtos_preempt - optional preemptive kernel (opt-in)
#
# Do not link with barestm::malloc. Do not auto-link into firmware targets.
# ------------------------------------------------------------------------------

set(RTOS_TASK_MAX 16 CACHE STRING
    "Maximum user tasks for barestm::rtos_preempt (idle is extra)")
set(RTOS_TICK_HZ 1000 CACHE STRING
    "Kernel SysTick rate in Hz for barestm::rtos_preempt")

# Sanity checks on variables
if(NOT RTOS_TASK_MAX MATCHES "^[0-9]+$" OR RTOS_TASK_MAX LESS 1 OR
   RTOS_TASK_MAX GREATER 16)
    message(FATAL_ERROR
        "RTOS_TASK_MAX=${RTOS_TASK_MAX} must be an integer in 1..16")
endif()
if(NOT RTOS_TICK_HZ MATCHES "^[0-9]+$" OR RTOS_TICK_HZ LESS 1)
    message(FATAL_ERROR "RTOS_TICK_HZ=${RTOS_TICK_HZ} must be a positive integer")
endif()

# Select port source file based on chosen CPU
if(STM32_CPU STREQUAL "cortex-m0plus")
    set(RTOS_PORT_SRC ${CMAKE_CURRENT_SOURCE_DIR}/rtos_port_cm0plus.c)
else()
    message(FATAL_ERROR
        "barestm::rtos_preempt has no port for STM32_CPU=${STM32_CPU}. "
        "Add rtos_port_<cpu>.c and select it here.")
endif()

add_library(barestm_rtos_preempt INTERFACE)
add_library(barestm::rtos_preempt ALIAS barestm_rtos_preempt)

target_sources(barestm_rtos_preempt INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_sched.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_task.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_sem.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_mutex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_miss.c
    ${RTOS_PORT_SRC}
)
target_include_directories(barestm_rtos_preempt INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../core
    ${STM32_DEVICE_DIR}
)
target_link_libraries(barestm_rtos_preempt INTERFACE barestm::compile_options)
target_compile_definitions(barestm_rtos_preempt INTERFACE
    BARESTM_HAS_RTOS=1
    RTOS_TASK_MAX=${RTOS_TASK_MAX}U
    RTOS_TICK_HZ=${RTOS_TICK_HZ}U
)
