#ifndef HALT_TRAP_H
#define HALT_TRAP_H

#include <setjmp.h>

#include "system.h"
#include "unity.h"

/*
 * Host system_halt() / system_reset() / system_panic() that never return,
 * as on the target.
 *
 * EXPECT_HALT(stmt) runs stmt and longjmps back out of it on halt, so
 * nothing after the halt executes and the test sees the exact state at
 * the halt (critical sections still held, IRQs still masked). A halt
 * outside EXPECT_HALT fails the test, and so does stmt returning.
 */

static jmp_buf halt_jmp;
static volatile int halt_armed;
static volatile int reset_called;
static volatile int panic_called;

ATTR_NORETURN static void halt_trap(const char *msg)
{
    if (!halt_armed) {
        TEST_FAIL_MESSAGE(msg);
    }
    halt_armed = 0;
    longjmp(halt_jmp, 1);
}

void system_halt(void)
{
    reset_called = 0;
    panic_called = 0;
    halt_trap("unexpected system_halt");
}

void system_reset(void)
{
    reset_called = 1;
    panic_called = 0;
    halt_trap("unexpected system_reset");
}

void system_panic(void)
{
    reset_called = 0;
    panic_called = 1;
    halt_trap("unexpected system_panic");
}

#define EXPECT_HALT(...)                                       \
    do {                                                       \
        halt_armed = 1;                                        \
        if (setjmp(halt_jmp) == 0) {                           \
            __VA_ARGS__;                                       \
            halt_armed = 0;                                    \
            TEST_FAIL_MESSAGE("expected halt: " #__VA_ARGS__); \
        }                                                      \
    } while (0)

#endif /* HALT_TRAP_H */
