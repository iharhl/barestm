# Preemptive RTOS

Optional kernel in [`rtos/`](../rtos/). Link `barestm::rtos_preempt`. Skip
it and the weak `isr_pendsv` / `isr_systick` halt aliases in
`core/startup.c` stay as they are.

This file is the how and the why. What v1 does, how to call it, and
which shapes we looked at and dropped.

`barestm::rtos_calendar` is next. No code yet. One firmware image runs
one scheduler. This tree does not vendor FreeRTOS or RTX.

## Opting in

```cmake
target_link_libraries(my_fw PRIVATE
    barestm::firmware_direct
    barestm::rtos_preempt
)
```

That pulls in the scheduler, SysTick, and strong `isr_pendsv` /
`isr_systick`.

Do not link `barestm::malloc` in the same image. Both targets define
`BARESTM_HAS_RTOS` / `BARESTM_HAS_MALLOC` and `#error` if the other is
present. The heap grows toward `_estack`, which the kernel wants for
the handler stack. A switch in the middle of a heap call would tear
the freelist. A hard task has no business allocating on the real-time
path anyway. On 6 KB you pick stacks or a heap.

CMake adds `rtos/` before the FetchContent early `return()` in the root
`CMakeLists.txt`, so a consumer who never links the target still has
the `barestm::rtos_preempt` alias defined.

The bootloader and `tests/stub_fw` stay kernel-free.
[`fw_jump()`](../bootloader/fw_jump.c) already stops SysTick and clears
PendSV, because IAP owns that tick during an update.

In-tree demo: [example/rtos_preempt/](../example/rtos_preempt/). It
enables `EXTI0_1` with `nvic_enable_irq` and software-pends it with
`NVIC_ISPR`. Host tests: [`tests/unit/rtos_test.c`](../tests/unit/rtos_test.c).

## Why a kernel, and why here

A `main` loop plus short interrupts is already real-time enough for a
lot of C0 firmware, and it costs no extra RAM. Use that until it hurts.

The kernel is for concurrent blocking waits. A control task that must
wake on a UART byte *or* a 10 ms timeout *or* a button, while a
background task still runs, is ugly as hand-written state machines.

Hard real-time here means the worst-case wait is known and small enough.
Task-level work on this chip is hundreds of microseconds to
milliseconds. Deadlines of tens of microseconds still belong in
interrupts.

FreeRTOS, RTX, and CMSIS-RTOS fight `-nostdlib`, the coding rules, and
6 KB RAM. Opt-in is a CMake link, like malloc.

STM32C011F6: Cortex-M0+, 32 KB flash, 6 KB SRAM, 12 MHz reset clock.
No MPU. No BASEPRI. On Cortex-M3 and up, BASEPRI can mask interrupts
below a threshold and leave urgent ones running. M0+ cannot. A kernel
critical section masks all normal interrupts through PRIMASK. NMI and
HardFault still run.

Each stackful task wants 256-512 B if the function does real work.
Three or four of those eat a third to half of SRAM. There is no MPU,
so a task that runs off the end of its stack can smash neighbouring
`.bss`. The kernel paints stacks and checks them on every switch.
That catches overflow earlier. Neighbouring `.bss` is still writable
until then.

## Scheduler products

Both a preemptive kernel and a calendar would own SysTick and who
runs. They cannot share an image. Firmware links the one it wants.

```mermaid
flowchart LR
  fwA[Firmware A] --> preempt[barestm rtos_preempt]
  fwB[Firmware B later] --> calendar[barestm rtos_calendar]
  fwA --> startup[barestm firmware]
  fwB --> startup
```

- **Preemptive, fixed priority (ships).** `barestm::rtos_preempt`. The
  CPU always runs the most urgent ready task. A tick or a device IRQ
  can steal the CPU the moment a more urgent task wakes. Hard work
  gets a smaller priority number and, if you want, a CPU budget.
  Background work gets a worse number and no budget.

- **Calendar (next).** A timetable you can read on paper:

  ```
  every 10 ms cycle:
    0.0-2.0 ms   control
    2.0-3.0 ms   comms
    3.0-4.0 ms   leds
    4.0-10 ms    idle / slack
  ```

  Each slot is a function that runs and returns. One stack. No pause
  inside a slot. Expected runtime is the slot width. Overrun uses the
  same miss hook. Awkward for "wake me when this UART byte arrives."
  The ISR stashes data, the slot processes it later. Own headers when
  it exists, so calendar apps do not include preemptive-only APIs.
  Checklist: [Calendar, later](#calendar-later).

- **Free-form cooperative yield (rejected as a product).** Each task
  runs until it remembers to call `yield()`. Small, and familiar if
  you come from Arduino loops. One busy `for(;;)` that never yields
  blows every other wait. There is no MPU to contain that task, and
  killing it is unsafe. A cooperative product is still worth building.
  It should be a timetable. That is the calendar. The preemptive
  kernel still has `rtos_yield()` / `rtos_delay(0)`: the running task
  goes to the tail of its ready FIFO.

- **Hybrid (rejected).** Hard tasks preempt, and a calendar runs in
  the leftover time. The timetable is only true when nothing urgent is
  running. Slot "2.0-3.0 ms comms" might start at 4 ms, and you still
  have two owners of SysTick. One image, one policy.

Calendar slots, when that target is built, are call-and-return on MSP.
Stackful slots that pause and resume would be a second preemptive
kernel. 6 KB cannot afford a PSP stack per slot if the point of
calendar is one stack.

## Knobs

| Knob | Default |
| --- | --- |
| User tasks | at most 16 (`RTOS_TASK_MAX`, CMake cache). Idle is extra. |
| Tick | 1000 Hz (`RTOS_TICK_HZ`, CMake cache). Reload must fit in SysTick's 24 bits. |
| Priorities | 16 levels, 0 = highest. Users 0-14. Idle owns 15. |
| Same priority | FIFO. No time slice. |
| Stack | app-provided, 8-byte aligned, size a multiple of 8, at least 72 B (64 B initial frame plus the 4 B overflow guard, rounded up to 8). |

Create 16 stacks and SRAM dies first. The cap is an array bound.

## Start

`isr_reset` still calls `main()`. You create objects and tasks there,
then call `rtos_start()`. That call never returns.

```c
rtos_task_create(&tcb, fn, arg, stack, sizeof(stack), prio, budget_ticks);
rtos_start(); /* noreturn */
```

The TCB and stack must outlive `rtos_start()`. Use static storage. The
first PendSV rebases MSP to `_estack` and discards the `main()` call
chain, so an automatic array in `main` is gone.

User `prio` is 0-14 (`RTOS_PRIO_USER_LOWEST`). Idle is 15, created by
`rtos_start()` on a 256 B internal stack, `wfi` in a loop. It does not
count against `RTOS_TASK_MAX`. User create with priority 15 or worse
halts.

`rtos_delay(0)` yields. `rtos_sem_take(..., 0)` tries once.
`RTOS_WAIT_FOREVER` is `UINT32_MAX`. It is only legal for
`rtos_sem_take`. Passing it to `rtos_delay` halts. `budget_ticks` of
`0` means off. A budget of 1 can fire on the next tick.

```mermaid
flowchart LR
  reset[isr_reset] --> main[main creates tasks]
  main --> start[rtos_start]
  start --> idle[internal idle task]
  idle --> port[systick plus PendSV]
  port --> first[first PendSV]
  first --> run[highest ready task]
```

`rtos_start()` enters a critical section and never exits it.
`rtos_port_start()` force-enables IRQs with `cpsie i` once SysTick and
the first PendSV are armed.

v1 is static. Create before `rtos_start()`, never after, never delete.
The task set is a compile-time fact, like mutex ceilings. A task that
returns from its function lands in `rtos_task_exit()` and halts. There
is no join.

- **Static tasks (ships).** No heap on the task path. The set of tasks
  is something you can read off the source.
- **Create and delete after start (rejected).** Needs a heap.
  Fragmentation on 6 KB is ugly. Delete while holding a mutex
  deadlocks whoever waits on it.

If the ready bitmap is empty, the switcher has nowhere to go and
halts. `rtos_start()` creates idle at 15 so that hole is impossible.
Idle never yields. A user task at 15 could never preempt it anyway.

## Stacks and privilege

Tasks use the process stack pointer (PSP). Kernel C, ISRs, PendSV, and
crash-dump C use the main stack pointer (MSP) at `_estack`. Do not park
a task stack at the top of RAM.

Create paints the stack with `0xA5A5A5A5`. Every switch checks that
the saved PSP is at or above `stack_low` and that the bottom word is
still the fill. Smash that word and the kernel halts at the next
switch. Usable depth is `stack_bytes - 4`.

PendSV is the only context switch. Device IRQs sit at reset priority 0.
SysTick is `0x80`. PendSV is `0xC0`. PendSV saves `r4-r11` on the old
PSP, writes `_estack` into MSP, calls `rtos_sched_next`, restores the
new PSP, and returns with `0xFFFFFFFD` (thread mode, PSP). It masks
interrupts for that whole sequence (`cpsid` around the C switcher).
SysTick and device IRQs can still preempt a running task. The switcher
runs with IRQs masked.

```mermaid
flowchart TB
  subgraph ram [SRAM top to bottom]
    msp["_estack MSP: kernel, ISRs, PendSV"]
    stacks[task stacks in .bss on PSP]
    globals[".data .bss .noinit"]
    dump[64 B crash dump at SRAM base]
  end
  msp --> stacks --> globals --> dump
```

```mermaid
flowchart TB
  irq[Device IRQs reset prio 0]
  tick[SysTick 0x80]
  pendsv[PendSV 0xC0]
  thread[Thread mode tasks]
  irq --> tick --> pendsv --> thread
```

## Kernel lock

`rtos_crit_enter` / `rtos_crit_exit` save and restore PRIMASK. Nested
enters work. Do not call `irq_enable()` inside the kernel. It is a raw
`cpsie i` and always unmasks.

Do not delay, yield, or wait on a semaphore while holding that lock.
Those paths must take PendSV. Restoring a still-masked PRIMASK would
return before the switch. The kernel halts if the saved PRIMASK is
still masked on a blocking path. Nested `rtos_crit_enter` around a
free mutex lock or a try-once `sem_take` is fine.

A blocking `rtos_sem_take` restores PRIMASK with `ISB`
(`rtos_crit_exit_sync`) before reading `wait_result`, so PendSV runs
before the caller looks at the result.

## Task states

A TCB is created `READY`, already on a FIFO. Only one task is
`RUNNING`. Leaving the CPU without blocking puts it back `READY`.
`DELAYED` is a sleep. `WAITING` is a semaphore.

Delay, yield, sem take/give, and mutex lock/unlock require the caller
to be `RUNNING`. A second blocking call without a switch also
`system_halt()`s so the same TCB is not enqueued twice.

```mermaid
stateDiagram-v2
  [*] --> Ready: create
  Ready --> Running: PendSV pops highest FIFO
  Running --> Ready: preempted to head or yield to tail
  Running --> Delayed: rtos_delay n
  Running --> Waiting: sem take
  Delayed --> Ready: tick counts down
  Waiting --> Ready: give or timeout
```

## Scheduling

Ready set is a 16-bit bitmap and one circular FIFO per priority, tail
pointer only. The scheduler finds the most urgent ready task by walking
from bit 0. Priority 0 is the most urgent. That matches ARM exception
priority. Unix `nice` uses the other mapping.

Sixteen levels fit a 16-bit ready bitmap. An 8-task / 8-priority first
guess was too tight, and a byte-wide bitmap saved no RAM.

A newly ready task preempts only if its `run_prio` is strictly smaller.
A preempted task returns to the head of its FIFO. It still had the CPU.
Yield and wake go to the tail. Walking every TCB every tick is cheap
at a handful of tasks.

```mermaid
flowchart TB
  bitmap["bitmap: lowest set bit = most urgent prio"]
  bitmap --> p0["prio 0 FIFO"]
  bitmap --> p1["prio 1 FIFO"]
  bitmap --> pN["prio 15 FIFO idle"]
  p0 --> run[PendSV pops this head]
```

Example: background prio 5 is running, an ISR wakes control at prio 0.

```mermaid
sequenceDiagram
  participant Bg as Background prio5
  participant Ctl as Control prio0
  participant ISR as USART ISR
  participant SW as PendSV
  Note over Bg: RUNNING
  Note over Ctl: WAITING
  ISR->>Ctl: sem give from ISR
  Note over Ctl: READY
  ISR->>SW: pend because 0 is higher than 5
  SW->>Bg: save, push_head prio 5
  SW->>Ctl: pop prio 0, RUNNING
```

- **Strict priority, same-prio FIFO (ships).** No time slice.
- **Round-robin at the same priority (rejected).** Would rotate
  same-priority tasks on the tick. Extra work every millisecond, extra
  jitter. A "priority 5 critical section" can then be interrupted by
  another priority 5 task. It also tempts you to dump everything at
  priority 5 and hope fairness saves you. Two priority-5 hogs that
  never block: the first starves the second. That is a priority
  mistake. For periodic sharing, use the calendar.

## Who switches

If the switch ran inside SysTick, a device IRQ could preempt the
switcher and mutate the ready queues mid-move. That race already
happened once during bring-up. SysTick and IRQs only request a switch.
PendSV runs it after those higher exceptions have finished. Blocking
APIs pend PendSV themselves. The switcher masks all normal interrupts
while it walks the FIFOs.

- **PendSV after IRQs (ships).**
- **Switch inside SysTick (rejected).** The race above.
- **SVC as a syscall (rejected).** Another exception for little gain
  on a kernel this small.

Blocking in an ISR is a deadlock. A mutex from IRQ is undefined. The
ceiling is a task rule. The IRQ path is `rtos_sem_give_from_isr`. Ack
the hardware, wake a waiter or bump the count, maybe pend PendSV,
return.

## Semaphores

```c
rtos_sem_init(&sem, initial);
rtos_sem_take(&sem, timeout_ticks); /* 1 got, 0 timeout */
rtos_sem_give(&sem);
rtos_sem_give_from_isr(&sem);
```

`give` increments the count, saturating at `UINT32_MAX`. `take` waits
until it can decrement. Timeout 0 tries once and returns. Waiters sit
in one FIFO, arrival order. `give` wakes the head.

`rtos_sem_give_from_isr` only pends PendSV when the woken task's
`run_prio` is strictly smaller than whoever is current. Calling
`give_from_isr` from thread context, or `give` / `take` / `delay` /
`lock` from an ISR, halts. Short ISRs should only wake tasks.

- **Counting semaphore, waiter FIFO (ships).** Typical use is an ISR
  posting and a task waiting. Priority is ignored on that line. If
  two priorities wait and the less urgent one arrived first, it wakes
  first. That is the hole. Design for one waiter. Shared data uses a
  mutex.
- **Wake-highest (later, not v1).** A short walk. Add it when someone
  has several waiters on one event.
- **Message queues (rejected).** Copy bytes into a buffer. That costs
  RAM we do not have. A counting semaphore plus a static slot in the
  application is enough to start.

## Mutexes

```c
rtos_mutex_init(&mutex, ceiling); /* 0-14, most urgent base prio allowed */
rtos_mutex_lock(&mutex);
rtos_mutex_unlock(&mutex);
```

Lock raises the holder's `run_prio` to the mutex ceiling, or keeps a
more urgent nested ceiling. Unlock recomputes `run_prio` from the
remaining held mutexes plus the task's base priority, so nested unlock
order does not leave a stale boost. After dropping a ceiling, the
scheduler pends a switch if someone ready is now more urgent.

A holder at ceiling 1 cannot be preempted by anything at prio 1 or
less urgent. A prio-0 task still can. Interrupts can still preempt the
holder. They must not take the mutex.

Lock with a base priority more urgent than the ceiling, lock by the
owner again, unlock by a stranger, or lock of a mutex that already has
an owner, calls `system_halt()`. Nested lock of a free mutex is fine.

A critical section is lock, compute, unlock. If you `rtos_delay` while
holding, you still own the mutex and you are asleep. Everyone else who
needs it is stuck. The ceiling does not help, because the holder is
not running. Same with a waiting `sem_take`. You can deadlock if the
other task needs that mutex to `give`. v1 halts if you would block
with a mutex held. A try-once `sem_take(..., 0)` that fails returns
immediately, so it is allowed.

A mutex with no priority rule inverts priorities. A low-priority
logger takes the lock, a medium-priority task preempts the logger and
runs for a long time, and a high-priority control loop sits waiting
for the lock. The control loop is delayed by someone who should never
have beaten it. The options we looked at:

- **Immediate ceiling (ships).** Each mutex is created with `ceiling` =
  the most urgent base priority allowed to lock it, 0-14. Idle's 15 is
  rejected. The moment you lock, your running priority jumps to that
  ceiling, before anyone waits. A peer that is also allowed to use this
  mutex cannot preempt you, because preemption is strict. A more urgent
  task that is *not* allowed to lock it still can, which is why the
  ceiling has to be the right number. Not recursive. Not from an ISR.
  No timeout. No wait queue. Immediate ceiling plus "do not block
  while holding" means a legal contender cannot observe a busy mutex.
  If the mutex already has an owner, lock is a ceiling or configuration
  bug and halts.

- **Semaphore-only, no mutex (rejected).** Avoids inversion by refusing
  shared data. Too cute. You still need mutual exclusion.

- **Priority inheritance (rejected).** When the high-priority task
  blocks, the holder is boosted to that priority until it unlocks. The
  boost happens after someone is already stuck. Worst-case wait depends
  on who shows up. Nested boosts need extra TCB state. Fine for a
  general-purpose OS. Awkward when you want to say "a control task
  waits at most one critical section."

- **Recursive (rejected).** A nesting count hides ownership. Double-lock
  is a halt.

```mermaid
flowchart LR
  base["base prio 5"] --> lock["lock ceiling 1"]
  lock --> boosted["run_prio 1"]
  boosted --> unlock[unlock]
  unlock --> base
```

## Time

The kernel programs SysTick from `SYSTEM_CORE_CLOCK_HZ` /
`RTOS_TICK_HZ`. At the 12 MHz reset clock and 1000 Hz that is reload
11999. You can change the period. The scheduler rules stay the same.
Reload must fit in SysTick's 24-bit counter.

When a task calls `rtos_delay(1)`, it is still `g_rtos_current` until
PendSV runs. If SysTick fires in that window and counts the delay down,
the 1 ms sleep becomes a no-op. `rtos_sched_tick` skips that TCB for
both delay and budget. Host test:
`test_tick_before_switch_does_not_complete_delay`.

- **Periodic 1 ms tick (ships).** Stay at 12 MHz.
- **Tickless idle (rejected).** Would stop the periodic tick and
  program a one-shot wake for the next timeout. That needs a wake
  timer and more clock policy.

## Deadline miss

`budget_ticks` on create is a per-job CPU cap sampled at SysTick. A
job is a stretch of work between waits. Wall-clock slots are the
calendar product.

`used_ticks` grows only while the task is still `RUNNING` when the tick
fires. Time spent in higher-priority IRQs while that TCB is current is
charged to it. A budget of 1 can fire on the next tick.

A new job zeroes `used_ticks` on `rtos_delay(n)` with n > 0, and on
`rtos_sem_take` that succeeds or waits. Yield, mutex lock/unlock, and
preemption do not reset. The miss check is equality, so a hook that
returns fires once per job.

When the cap is crossed, SysTick drops the kernel lock and calls
`rtos_on_deadline_miss`. IRQs are unmasked. Do not delay, take a mutex,
or otherwise block in the hook. Device IRQs at reset priority 0 can
still preempt it.

The weak default writes a `crash_dump_t` with `CRASH_FAULT_DEADLINE`
(still 64 bytes, no stacked frame, so `frame_status` is invalid) and
stores the missed TCB address in `aux`, then `system_halt()`s. Override
the hook if the application must limp-home, then halt or reset. The
default does not return. `system_reset()` is a helper the hook may
call.

The kernel does not know what "safe" means for a motor vs an LED.

- **Detect in the kernel, react in the app (ships).** Weak default
  halts.
- **Abort and restart the task (rejected).** Can rewind a stack. Cannot
  undo PWM, statics, or a half-written UART byte. A held mutex
  deadlocks the next locker.
- **Kernel drives a GPIO "safe state" (rejected).** Would guess pins.
- **Kernel calls `system_reset()` on its own (rejected).** Fits an
  unattended board. It is slow, and a plant may jerk. The hook may
  call it.

```mermaid
flowchart TB
  tick[SysTick] --> running{"current still RUNNING?"}
  running -->|no| delays[count down DELAYED and WAITING]
  running -->|yes| budget{"budget_ticks set?"}
  budget -->|yes| charge[used_ticks plus 1]
  charge --> miss{"used equals budget?"}
  miss -->|yes| hook[rtos_on_deadline_miss]
  hook --> def[default: crash dump plus halt]
  miss -->|no| delays
  budget -->|no| delays
```

## Headers

| Header | What it is |
| ------ | --- |
| `"rtos_task.h"` | TCB, create, start, delay, yield |
| `"rtos_sem.h"` | init, take, give, give from ISR |
| `"rtos_mutex.h"` | init with ceiling, lock, unlock |
| `"rtos_miss.h"` | miss hook |
| `"rtos_crit.h"` | nest-safe PRIMASK save/restore |
| `"rtos_port.h"` | CPU seam: switch, tick, idle. Application code should not include this. Implementation is in `rtos_port_*.c`. |
| `"rtos_internal.h"` | Ready FIFOs, tick, registry. Application code should not include this. |

## When the kernel halts

`system_halt()` is the reaction to a broken contract.

Create with a null TCB, function, or stack. Stack smaller than 72 B,
pointer not 8-byte aligned, or size not a multiple of 8. User priority
15 or worse. A TCB that is already in the registry. Create after
`rtos_start()`. A 17th user task. A task function that returns.

`give_from_isr` from thread mode. `give` / `take` / `delay` / `lock`
from an ISR or before start. `rtos_delay(RTOS_WAIT_FOREVER)`. Delay,
yield, or a waiting `sem_take` while a mutex is held, or while an
outer `rtos_crit_enter` still has PRIMASK masked. A second blocking
call without a switch.

Lock a mutex you already own, one that already has an owner, or one
whose ceiling is less urgent than your base priority. Unlock one you
do not own. `rtos_mutex_init` with ceiling 15 or worse. A null mutex
or semaphore pointer.

Overflow the painted stack. Empty ready bitmap, which idle is meant to
prevent.

## Calendar, later

Not started. Own CMake target, own headers, not linked with preempt.

1. New sources under `rtos/`. Linking both preempt and calendar on one
   executable is an error. Same malloc ban.
2. Call-and-return slots, one MSP stack.
3. A table: cycle length, each slot start and budget, function pointer.
4. Tick or another timer answers whose slot it is. Overrun goes to the
   existing miss hook.
5. Demo `example/rtos_calendar/`. Keep `tests/stub_fw` kernel-free.
6. Host tests for the timetable and overrun, stubbing the tick.

## Out of v1

Scan list. Reasons live in the sections above.

| Item | Status | Where |
| --- | --- | --- |
| malloc in the same image | rejected | [Opting in](#opting-in) |
| Create and delete after start | rejected | [Start](#start) |
| Message queues | rejected | [Semaphores](#semaphores) |
| Wake-highest on a semaphore | later | [Semaphores](#semaphores) |
| Round-robin at the same priority | rejected | [Scheduling](#scheduling) |
| Tickless idle | rejected | [Time](#time) |
| Priority inheritance | rejected | [Mutexes](#mutexes) |
| Recursive mutexes | rejected | [Mutexes](#mutexes) |
| MPU | this part does not have one | [Why a kernel, and why here](#why-a-kernel-and-why-here) |
| Free-form cooperative scheduler | rejected | [Scheduler products](#scheduler-products) |
| Hybrid preempt + calendar | rejected | [Scheduler products](#scheduler-products) |
| Stackful calendar slots | rejected | [Scheduler products](#scheduler-products) |
| Calendar | next product | [Calendar, later](#calendar-later) |
