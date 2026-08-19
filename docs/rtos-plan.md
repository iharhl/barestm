# RTOS plan and decisions

How this kernel is supposed to work, which forks were closed, and what
is still a sketch. API walkthrough and pictures live in [rtos.md](rtos.md).
Code lives in [`rtos/`](../rtos/).

**Status.** `barestm::rtos_preempt` is in-tree. `barestm::rtos_calendar` is
not started. Do not vendor FreeRTOS or RTX, and do not mix two schedulers
in one image.

Reopening a lock needs a new design pass. The 1 ms tick period can move
without changing the shape (`RTOS_TICK_HZ`). Mixing schedulers, linking
malloc, or aborting tasks cannot.

## Why a kernel at all

A main loop plus short interrupts is already real-time enough for a lot
of C0 firmware, and it costs no extra RAM. Skip the kernel unless you
need concurrent blocking waits (UART *or* a timeout *or* a button) and
several periodic jobs that rot as hand-written state machines.

Hard real-time here means the worst-case wait is known and small enough,
not "the OS can interrupt people." Static tasks after `rtos_start()`, a
cheap scheduler, no heap on the RT path, short ISRs that only wake
tasks, mutexes that cannot invert priorities. Deadlines of tens of
microseconds still belong in interrupts. Task-level RT on this chip is
the hundreds of microseconds to milliseconds class.

## Why write it here

Vendor kernels fight `-nostdlib`, the coding rules, and 6 KB RAM.
Opt-in is a CMake link, same shape as malloc. Firmware that does not
link `barestm::rtos_preempt` keeps the weak `isr_pendsv` / `isr_systick`
halt aliases and behaves as it does today.

## Chip facts (not taste)

STM32C011F6: Cortex-M0+, 32 KB flash, **6 KB SRAM**, 12 MHz reset clock,
no MPU, **no BASEPRI**. A kernel lock masks all normal interrupts
(`PRIMASK`). NMI and HardFault still run.

RAM is the budget that actually bites. Each stackful task wants
256-512 B if the function does any real work. Three or four of those
eat a third to half of SRAM. The 16-task cap below is headroom. SRAM
still decides how many stacks you create.

[`irq_enable()`](../core/interrupts.h) is a raw `cpsie i`. It always
unmasks. Malloc already depends on that. Kernel locks save and restore
PRIMASK themselves ([`rtos_crit.h`](../rtos/rtos_crit.h)). Do not change
`interrupts.h` globally while malloc stays a separate product.

## Two products, one per image

They are different ideas of fairness, not modes of one kernel. Firmware
links the one it wants. They cannot share an image. Both would own
SysTick and "who runs."

```mermaid
flowchart LR
  fwA[Firmware A] --> preempt[barestm rtos_preempt]
  fwB[Firmware B later] --> calendar[barestm rtos_calendar]
  fwA --> startup[barestm firmware]
  fwB --> startup
```

### Which scheduler?

**Rejected. Free-form yield-coop.** Each task runs until it remembers to
`yield()`. Classic, small, and friendly to people coming from Arduino
loops. The failure mode is one busy `for(;;)` that never yields. Every
other "deadline" becomes a suggestion. There is no MPU to contain that
task, and aborting it is unsafe (see miss handling). A cooperative
product is still worth building. It should be a timetable, not
willpower.

**Rejected. Hybrid.** Hard tasks preempt, and a calendar runs in idle.
On paper you get both. In practice the timetable is only true when
nothing urgent is running. Slot "2.0-3.0 ms comms" might start at 4 ms.
Slot budgets go soft, and you still have two owners of SysTick. One
image, one policy.

**Shipped. Fixed-priority preemptive** (`barestm::rtos_preempt`). The CPU
runs the highest-priority ready task. Tick and device IRQs can steal
the CPU. "Hard" vs "background" is not a second scheduler. Hard tasks
get a low priority number (0 is highest) and an optional runtime
budget. Background tasks get a worse number and `budget_ticks == 0`.

Demo: [`example/rtos_preempt/`](../example/rtos_preempt/). Host tests:
[`tests/unit/rtos_test.c`](../tests/unit/rtos_test.c) (port stubbed).

**Later. Call-and-return calendar** (`barestm::rtos_calendar`). A table
you can read on paper:

```
every 10 ms cycle:
  0.0-2.0 ms   control
  2.0-3.0 ms   comms
  3.0-4.0 ms   leds
  4.0-10 ms    idle / slack
```

A slot is a function that returns. One stack, call-and-return. No
pause/resume inside a slot. Expected runtime is the slot width. Overrun
uses the same `rtos_on_deadline_miss` hook. Awkward for wake-on-UART.
The ISR stashes data, the slot processes it.

Own headers when it exists. Do not leak preemptive-only APIs into a
header calendar apps must include.

This second product is still a plan, not code. It is the next version
after preemptive v1. The slot model is locked so that work does not
quietly become preemptive with a prettier API.

### Calendar slot model (unbuilt)

**Intended. Call-and-return, MSP only.** 6 KB cannot afford a PSP stack
per slot if the selling point is a cheap timetable.

**Out. Stackful slots** (pause/resume inside a slot). That is a second
preemptive kernel.

## Packaging

Bootloader and `tests/stub_fw` stay kernel-free.
[`fw_jump()`](../bootloader/fw_jump.c) already stops SysTick and clears
PendSV. IAP owns that tick. The kernel is optional firmware, not part
of boot.

Folder [`rtos/`](../rtos/) sits next to `core/` and `drivers/`. Public
headers are split: `rtos_task.h`, `rtos_sem.h`, `rtos_mutex.h`,
`rtos_miss.h`, `rtos_crit.h`. CMake does `add_subdirectory(rtos)`
before the FetchContent early `return()` in the root `CMakeLists.txt`,
so a consumer who never links the target still has the alias defined.

### Malloc

The allocator assumes one stack descending from `_estack`. It disables
IRQs, then calls `irq_enable()`, which always unmasks. That is not
nest-safe and not task-aware. The heap also grows toward the same
`_estack` the kernel wants for MSP.

**Out. Heap for background tasks.** Same layout fight, and a "hard"
task must not allocate on the RT path anyway.

**Out. Mutex around malloc, keep both linked.** Fixes reentrancy, not
the heap-vs-stacks overlap, and not the `irq_enable()` contract.

**Locked. `#error` if both are linked.** `BAREST_HAS_RTOS` /
`BAREST_HAS_MALLOC` both ways (`rtos_task.h` / `rtos_task.c` and
`malloc.h` / `malloc.c`). Honest on 6 KB.

## Tasks and scheduling (preemptive v1)

`isr_reset` still calls `main()`. You create objects and tasks there,
then `rtos_start()`. That call never returns. CRT and the vector table
stay where they already are.

### Lifetime

**Rejected. Create and delete any time, stacks from the heap.** Needs
malloc. Fragmentation on 6 KB is ugly. Delete while holding a mutex is
a deadlock factory.

**Locked. Static create before `rtos_start()`, no delete.** The task set
is a compile-time fact, like mutex ceilings. Create after start, or a
17th user task, calls `system_halt()`. A task that returns from its
function lands in `rtos_task_exit()` and also halts. There is no join.

### Caps and same-priority policy

An 8-task / 8-priority first guess was too tight, and a byte-wide ready
bitmap was not a RAM win. Ready state is a 16-bit bitmap plus a FIFO
per priority. `prio_lowest_set` walks from bit 0. Walking every TCB
every tick would be silly at 12 MHz, and it is unnecessary.

| Knob | Value | Why |
| --- | --- | --- |
| User tasks | 16 (`RTOS_TASK_MAX`) | Cheap bitmap. SRAM dies first if you actually create that many stacks. Idle is extra. |
| Priorities | 16, **0 = highest** | Same width as the bitmap. Users get 0-14. Idle owns 15. |
| Same-priority | FIFO, no round-robin | Extra tick work for little gain. Give tasks different priorities. |
| Stack | app-provided, 8-byte aligned, `RTOS_STACK_MIN` 64 B | 64 B is exactly the initial frame (hw + `r4`-`r11`). Real work wants more. |

Preempt only if the newly ready task is **strictly** more urgent
(smaller `run_prio`). A preempted task goes back to the FIFO **head**.
It still had the CPU. Yield and wake go to the **tail**.

**Locked. No same-priority round-robin.** A tick slice would share the
CPU among peers and add jitter at that priority. It also tempts you to
dump everything at prio 5 and hope fairness saves you. On this chip,
give tasks different priorities. Two prio-5 hogs that never block: the
first starves the second. That is a priority mistake, not a missing
slice. Round-robin stays on the later list with queues and tickless
idle. Calendar is a better story for periodic sharing anyway.

### Idle

**Rejected. The app must create an idle task.** Easy to forget, then
"no ready task" is a hole (`rtos_sched_next` halts on an empty bitmap).

**Locked. `rtos_start()` creates an internal idle** at priority 15,
256 B stack (`uint32_t[64]`), `wfi` in a loop, not counted in
`RTOS_TASK_MAX`. User `rtos_task_create` with prio 15 or worse halts
(`RTOS_PRIO_USER_LOWEST` is 14). Idle never yields, and preemption is
strict, so a user task at 15 would never steal the CPU anyway.

### Ready queues vs wait queues

Ready FIFOs are per running priority (`run_prio`), so a ceiling boost
moves the task to a more urgent ready list.

Wait queues on semaphores and mutexes are **one FIFO per object**,
arrival order, not priority order. Give/unlock wakes the head waiter.

**Locked. FIFO waiters, one waiter per semaphore.** A semaphore is a
doorbell. The usual case is one task waiting on an IRQ. If two
priorities wait on the same sem, the one that arrived first wakes,
even if it is less urgent. Use a ceiling mutex for shared data.
Wake-highest can wait until someone actually has several waiters on
one event.

## Port and IRQs

### Stacks and who switches

**Rejected. Switch inside SysTick.** Device IRQs would preempt the
switcher and mutate ready queues mid-move. That race already bit once.

**Rejected for v1. SVC as the syscall/switch.** Another exception for
little gain on a kernel this small. Blocking APIs pend PendSV themselves.

**Locked. PendSV only, lowest exception priority (`0xC0`).** Classic
Cortex-M. SysTick sits above it (`0x80`). Device IRQs stay at reset
priority 0, above both.

**Locked. Tasks on PSP, kernel/ISRs/PendSV/crash-dump C on MSP** at
`_estack`. Crash dump already picks MSP vs PSP from EXC_RETURN, then
resets SP to `_estack`. Do not park a task stack at the top of RAM.
PendSV returns with `0xFFFFFFFD` (thread mode, PSP).

PendSV masks IRQs for the **whole** switch (`cpsid` around
`rtos_sched_next`). This CPU has no BASEPRI, so a higher-priority IRQ
would otherwise walk the FIFOs inside the pop. SysTick and device IRQs
can still preempt a running **task**. They cannot preempt the switcher.

Calendar, if built, runs on MSP. No per-slot PSP stacks.

### Critical sections

**Impossible. BASEPRI.** M0+ does not have it.

**Out of v1. Change `irq_enable()` to save/restore, globally.** Malloc
still uses the old contract.

**Locked. Kernel-local PRIMASK save/restore.** `rtos_crit_enter` /
`rtos_crit_exit`, nest-safe. Do not call `irq_enable()` inside the
kernel. `rtos_start()` enters a critical section and never exits it.
`rtos_port_start()` force-enables IRQs with `cpsie i` once SysTick and
the first PendSV are armed.

### What ISRs may do

**Rejected. Full kernel API from IRQ.** Blocking in an ISR is a
deadlock. Mutex from IRQ is undefined on this design (ceiling is a
task rule).

**Locked. `rtos_sem_give_from_isr` only.** Ack hardware, wake a waiter
or bump the count, maybe pend PendSV, return. Pend only if the woken
task is strictly more urgent than whoever is current. Calling
`give_from_isr` from thread context, or `give`/`take`/`delay`/`lock`
from an ISR, halts.

The USART IRQ can still preempt a mutex holder. That is fine if the ISR
is short and never takes the mutex.

## Sync and time

### Mutex

A mutex with no priority rule lets a logger stall a control loop. That
is the whole bug.

**Dropped. Semaphore-only in v1.** Avoids inversion by refusing shared
data. Too cute. You still need mutual exclusion.

**Out. Priority inheritance.** When a high-priority task blocks, the
holder is boosted to that priority. The boost happens after someone is
already stuck. Worst-case wait depends on who shows up, and nested
boosts need extra TCB state. Fine for a general-purpose OS. Awkward
when you want to say "a control task waits at most one critical
section."

**Locked. Immediate priority ceiling.** Create with `ceiling` = the
highest (most urgent) base priority allowed to lock. Lock raises the
holder to that ceiling immediately, before anyone waits. A peer that
is also allowed to use this mutex cannot preempt the holder (preemption
is strict). A more urgent task that is *not* allowed to lock it still
can, which is why the ceiling has to be the right number.

Lock with a base priority more urgent than the ceiling, recursive lock,
or unlock by a stranger, calls `system_halt()`. There is no mutex
timeout. `rtos_mutex_lock` waits forever.

Unlock **recomputes** `run_prio` from remaining held mutexes plus base
priority. Restoring "the priority from just before this lock" goes
wrong if nested unlocks happen out of order. That is what shipped,
slightly stricter than the first sketch. After dropping a ceiling,
`rtos_preempt_if_ready_higher` pends a switch if someone ready is now
more urgent.

**Locked. Halt if you would block while holding a mutex.** Delay,
yield, and `sem_take` that waits are illegal with `tcb->held != 0`.
So is waiting on a second mutex. Nested lock of a free mutex is fine.
A try-once `sem_take(..., 0)` that fails is not a wait, so it is
allowed.

If the kernel did not halt, a `delay` while holding would leave
everyone else stuck on that mutex. The holder is asleep, so the
ceiling does not help. That is the risk. The halt makes a critical
section mean: lock, compute, unlock.

### Semaphores and yield

**Out of v1. Queues.** Copies and buffers cost RAM. A counting
semaphore plus a static slot in the app is enough to start.

**Locked. Counting semaphore.** `take` timeout `0` tries once and
returns. `RTOS_WAIT_FOREVER` is `UINT32_MAX`. Count saturates at
`UINT32_MAX` instead of wrapping. ISR wake path is
`rtos_sem_give_from_isr`.

**Locked. `rtos_delay(0)` is yield** (also `rtos_yield()`). Same as "go
to the tail of my FIFO."

### Tick

**Out. Tickless idle.** Needs a programmable wake timer and more clock
policy. Stay at 12 MHz for now.

**Locked. 1 ms SysTick from `SYSTEM_CORE_CLOCK_HZ`.** `RTOS_TICK_HZ` is
1000. Reload is 11999 at the 12 MHz reset clock. Same tick math as IAP.

Do not charge delay or budget on a task that is still `g_rtos_current`
and waiting for PendSV. `rtos_sched_tick` skips that TCB entirely.
Otherwise `rtos_delay(1)` can become a no-op if SysTick wins the race
after the block but before the switch. Host test:
`test_tick_before_switch_does_not_complete_delay`.

### Deadline miss

The kernel does not know what "safe" means for a motor vs an LED.

**Rejected. Task abort and restart.** Can rewind a stack. Cannot undo
PWM, statics, or a half-written UART byte. A held mutex deadlocks the
next locker.

**Rejected. Kernel drives a GPIO safe state.** Plant-specific. Do not
guess pins.

**Not the default. Always `system_reset()`.** Honest for an unattended
board, slow, and a plant may jerk. Offered as a helper the hook may
call.

**Locked. Detect in the kernel, react in the app.** Weak
`rtos_on_deadline_miss`. SysTick calls it from ISR context after
dropping the kernel lock (IRQs unmasked). Do not delay, take a mutex,
or otherwise block in it. Device IRQs at reset priority 0 can still
preempt it.

Default is `crash_dump_capture(..., CRASH_FAULT_DEADLINE)`, which
writes the 64-byte dump with an invalid stacked frame and
`system_halt()`s. Same shape as heap corruption. Override the hook to
limp-home, then halt or reset. The default does not return.

**Locked. `budget_ticks` is a per-job CPU cap, not a lifetime odometer.**
`0` means off. SysTick charges `used_ticks` only while the task is still
`RUNNING`. A new job zeroes `used_ticks` on `rtos_delay(n)` with n > 0,
and on `rtos_sem_take` that succeeds or waits. Yield, mutex lock/unlock,
and preemption do not reset. The miss check is equality, so a hook that
returns fires once per job. This is "this IRQ handler ran too long,"
not "be finished by wall-clock tick 10." A real calendar deadline waits
for `barestm::rtos_calendar`.

## Calendar (next version)

Not started. Own CMake target, own headers, not linked with preempt.

1. New sources/headers under `rtos/`. Linking both preempt and calendar
   on one executable is an error. Same malloc ban.
2. Call-and-return slots, one stack (MSP is enough).
3. Table: cycle length, each slot start + budget, function pointer.
4. Tick (or a timer) is the referee that answers whose slot it is.
   Overrun goes to the existing miss hook.
5. Demo `example/rtos_calendar/`. Keep `tests/stub_fw` kernel-free.
6. Host tests for the timetable / overrun, stubbing the tick.

## Still out until a design pass

malloc+RTOS, task delete, queues, round-robin, tickless idle, priority
inheritance, recursive mutex, MPU, stackful calendar slots, changing
`interrupts.h` globally, stack canaries, IRQn names in the device
header.

Canaries and named IRQn do not change the scheduler. They are
useful later on a chip with no MPU. A stack overflow today can smash
neighbouring `.bss`. [`example/rtos_preempt`](../example/rtos_preempt/)
hard-codes `EXTI0_1_IRQn` as `5U`.

## Bring-up scars

These are not scheduler philosophy. They already wasted a debug
session, so they stay written down.

- Do not mutate ready queues from SysTick while PendSV is mid-switch.
  PendSV holds PRIMASK for the whole pop/push.
- Do not retire `delay(1)` on a tick that fires after the block but
  before PendSV. Skip `g_rtos_current` in the tick walk.
- `NVIC_ISPR` is `NVIC_BASE + 0x100` (`0xE000E200`), not `+ 0x200`.
  Offsets are NVIC-relative. The comment lives in
  [`stm32c011xx.h`](../device/stm32c011xx/stm32c011xx.h). The example
  pends `EXTI0_1` that way.
