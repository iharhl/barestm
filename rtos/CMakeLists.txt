# ------------------------------------------------------------------------------
# barestm::rtos_preempt - optional preemptive kernel (opt-in)
#
# Do not link with barestm::malloc. Do not auto-link into firmware targets.
# ------------------------------------------------------------------------------

set(RTOS_TICK_HZ 1000 CACHE STRING
    "Kernel SysTick rate in Hz for barestm::rtos_preempt")

option(RTOS_WDG_ENABLED "Optional per-task software watchdog" OFF)

option(RTOS_TRACE_ENABLED
    "Kernel trace hooks from the consumer's rtos_trace_config.h" OFF)

# Sanity checks on variables
if(NOT RTOS_TICK_HZ MATCHES "^[0-9]+$" OR RTOS_TICK_HZ LESS 1)
    message(FATAL_ERROR "RTOS_TICK_HZ=${RTOS_TICK_HZ} must be a positive integer")
endif()

# Select port source file based on chosen CPU
if(STM32_CPU STREQUAL "cortex-m0plus")
    set(RTOS_PORT_SRC
        ${CMAKE_CURRENT_SOURCE_DIR}/rtos_port_cm0plus.c
        ${CMAKE_CURRENT_SOURCE_DIR}/rtos_switch_cm0plus.S
    )
else()
    message(FATAL_ERROR
        "barestm::rtos_preempt has no port for STM32_CPU=${STM32_CPU}. "
        "Add rtos_port_<cpu>.c / rtos_switch_<cpu>.S and select them here.")
endif()

add_library(barestm_rtos_preempt INTERFACE)
add_library(barestm::rtos_preempt ALIAS barestm_rtos_preempt)

target_sources(barestm_rtos_preempt INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_sched.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_task.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_sem.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_mutex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_event.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_queue.c
    ${RTOS_PORT_SRC}
)
if(RTOS_WDG_ENABLED)
    target_sources(barestm_rtos_preempt INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/rtos_wdg.c
    )
endif()
# Only include/ is public. The private headers sit next to the sources.
target_include_directories(barestm_rtos_preempt INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../core
)
target_link_libraries(barestm_rtos_preempt INTERFACE barestm::device)
target_compile_definitions(barestm_rtos_preempt INTERFACE
    RTOS_ENABLED
    $<$<BOOL:${RTOS_WDG_ENABLED}>:RTOS_WDG_ENABLED>
    RTOS_TICK_HZ=${RTOS_TICK_HZ}U
    $<$<BOOL:${RTOS_TRACE_ENABLED}>:RTOS_TRACE_ENABLED>
)
