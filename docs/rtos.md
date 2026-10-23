# Preemptive RTOS

Optional kernel in [`rtos/`](../rtos/). Link `barestm::rtos_preempt`. Skip
it and the weak `isr_pendsv` / `isr_systick` aliases of `isr_default` in the
device vector table stay as they are.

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
`RTOS_ENABLED` / `MALLOC_ENABLED` and `#error` if the other is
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

Standalone consumer demo: [example/rtos_preempt/](../example/rtos_preempt/). It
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
  gets a smaller priority number. Background work gets a worse number.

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
  calendar-specific overrun policy. Awkward for "wake me when this UART byte arrives."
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
| User tasks | 1-255 entries in a static const task table. Idle is extra. |
| Tick | 1000 Hz (`RTOS_TICK_HZ`, CMake cache). Reload must fit in SysTick's 24 bits. |
| Priorities | 16 levels, 0 = highest. Users 0-14. Idle owns 15. |
| Same priority | FIFO. No time slice. |
| Stack | app-provided, 8-byte aligned, size a multiple of 8, at least 72 B (64 B initial frame plus the 4 B overflow guard, rounded up to 8). |

RAM limits the practical task count. There is no reserved registry capacity.

## Start

`isr_reset` still calls `main()`. Initialize synchronization objects, call
`rtos_init()` once, then enable task-producing interrupts and call
`rtos_start()`. The latter never returns.

```c
static rtos_tcb_t tcb;
static uint32_t stack[96] __attribute__((aligned(8)));
static const rtos_task_config_t tasks[] = {
    { &tcb, task_fn, 0, stack, sizeof(stack), 0U },
};

/* In main(), after initializing objects: */
rtos_init(tasks, sizeof(tasks) / sizeof(tasks[0]));
rtos_start();
```

The table, TCBs, stacks, and objects must have static storage. TCBs must
initially be zeroed. The first PendSV rebases MSP to `_estack` and discards
`main()`'s call chain. Never pass an automatic table or modify the table
after initialization. Declaring it `static const` places it in flash.

`rtos_init()` validates the entire table before populating TCBs and ready
queues. It rejects duplicates, invalid entries, and repeated initialization.
Initialization does O(N^2) duplicate validation once, before scheduling.
The tick's table traversal is O(N), and excludes idle. Each expired semaphore
waiter also requires an O(N) queue unlink, so the complete tick can take O(N^2)
when multiple waiters expire and their table order differs from queue order.
Interrupts remain masked throughout this work; account for this worst-case
latency when choosing the task count and semaphore timeouts.

User `prio` is 0-14 (`RTOS_PRIO_USER_LOWEST`). Idle is 15, created by
`rtos_start()` on a 128 B internal stack, executing `wfi` in a loop.

`rtos_delay(0)` yields. `rtos_sem_take(..., 0)` tries once.
`RTOS_WAIT_FOREVER` is `UINT32_MAX`. It is only legal for
`rtos_sem_take`. Passing it to `rtos_delay` halts.

```mermaid
flowchart LR
  reset[isr_reset] --> main[main initializes task table]
  main --> start[rtos_start]
  start --> idle[internal idle task]
  idle --> port[systick plus PendSV]
  port --> first[first PendSV]
  first --> run[highest ready task]
```

`rtos_start()` enters a critical section and never exits it.
`rtos_port_start()` force-enables IRQs with `cpsie i` once SysTick and
the first PendSV are armed.

The task set is static. Initialize once before `rtos_start()`; never delete.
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

Tasks and kernel APIs called by tasks use the process stack pointer (PSP).
Exception handlers, including SysTick and PendSV, use the main stack pointer
(MSP) at `_estack`. Do not park a task stack at the top of RAM.

Initialization paints the stack with `0xA5A5A5A5`. Every switch checks that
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
    dump[128 B boot data at SRAM base]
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

A TCB is initialized `READY`, already on a FIFO. Only one task is
`RUNNING`. Leaving the CPU without blocking puts it back `READY`.
`DELAYED` is a sleep. `WAITING` is a semaphore.

Delay, yield, sem take/give, and mutex lock/unlock require the caller
to be `RUNNING`. A second blocking call without a switch also
halts so the same TCB is not enqueued twice.

```mermaid
stateDiagram-v2
  [*] --> Ready: initialize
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
until it can decrement. Timeout 0 tries once and returns. Waiters are
ordered by `run_prio` (smaller first). Same priority stays FIFO.
`give` wakes the head.

`rtos_sem_give_from_isr` only pends PendSV when the woken task's
`run_prio` is strictly smaller than whoever is current. Calling
`give_from_isr` from thread context, or `give` / `take` / `delay` /
`lock` from an ISR, halts. Short ISRs should only wake tasks.

- **Counting semaphore, priority waiters (ships).** Typical use is an
  ISR posting and a task waiting. Several waiters on one event are fine:
  the most urgent runs after the give. Shared data uses a mutex.
- **Message queues (rejected).** Copy bytes into a buffer. That costs
  RAM we do not have. A counting semaphore plus a static slot in the
  application is enough to start.

## Mutexes

```c
rtos_mutex_init(&mutex, ceiling); /* 0-14, most urgent base prio allowed */
rtos_mutex_lock(&mutex);
rtos_mutex_unlock(&mutex);
```

Lock saves the holder's current `run_prio`, then raises it to the ceiling
if needed. Avoid holding multiple mutexes at once. If nesting is necessary,
unlock them in reverse lock order (LIFO).
Unlock pops the held mutex and restores its saved priority in O(1), without
walking the owned-mutex list. An out-of-order unlock halts before changing
ownership. After dropping a ceiling, the scheduler pends a switch if someone
ready is now more urgent.

A holder at ceiling 1 cannot be preempted by anything at prio 1 or
less urgent. A prio-0 task still can. Interrupts can still preempt the
holder. They must not take the mutex.

Lock with a base priority more urgent than the ceiling, lock by the
owner again, unlock by a stranger, or lock of a mutex that already has
an owner, halts. Nested lock of a free mutex is fine.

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
the delay countdown. Host test:
`test_tick_before_switch_does_not_complete_delay`.

- **Periodic 1 ms tick (ships).** Stay at 12 MHz.
- **Tickless idle (rejected).** Would stop the periodic tick and
  program a one-shot wake for the next timeout. That needs a wake
  timer and more clock policy.

## Optional task watchdog

Configure with `-DRTOS_WDG_ENABLED=ON` and include `"rtos_wdg.h"`.
The default is OFF: no watchdog code or runtime counter is compiled in.
The public compile definition controls the TCB layout and is propagated by
`barestm::rtos_preempt`; all translation units must agree. Each TCB, including
idle, grows from 28 to 36 bytes (period and countdown); idle is not scanned.
The static task table contains only task configuration and remains 24 bytes
per descriptor on ARM in both configurations.

This is a software watchdog per task, separate from the IWDG/WWDG drivers.
It detects a task that stops making progress: once started, the task must
call `rtos_wdg_feed()` at least once per period or the kernel reports it.

| Call | Context | Effect |
| --- | --- | --- |
| `rtos_wdg_start(&tcb, ticks)` | task or ISR, after `rtos_init()` | set period, reload countdown |
| `rtos_wdg_feed()` | the monitored task | reload its own countdown to the period |
| `rtos_wdg_stop(&tcb)` | task or ISR | disarm |
| `rtos_wdg_expired_cb(tcb)` | weak, called from SysTick | expiry handler; override to change policy |

Pass an initialized user task registered with `rtos_init()`; there is no
registry search on these paths. The period is any nonzero `uint32_t`,
including `UINT32_MAX`; there is no FOREVER sentinel. A zero period, a null
or unregistered TCB, or the idle task halts. Starting an armed watchdog
replaces its period and reloads it. Feeding or stopping an unarmed watchdog
is a no-op, so a stopped task may keep its feed calls. Feeding from an ISR,
or from a task that is not RUNNING, halts: only the task itself can prove it
is alive. Tasks that never start a watchdog remain unmonitored.

Initialization leaves every watchdog stopped. A watchdog may be started from
main after `rtos_init()`; counting begins when SysTick starts. The RTOS demo
starts a 20-tick watchdog on the hard task, which feeds it after each job.
The background task releases a job about every 5 ticks, so the watchdog
fires only if the hard task stalls or stops being released for 20 ticks.
The background task is unmonitored.

```c
/* In main, after rtos_init(), with RTOS_WDG_ENABLED=ON: */
rtos_wdg_start(&hard_tcb, HARD_WDG_TICKS);

/* In that task, after each unit of work: */
rtos_wdg_feed();
```

An armed countdown runs through RUNNING, READY, DELAYED and WAITING states.
Yield, preemption, semaphore wake and wait timeout do not feed it. A task
that blocks waiting for input must therefore receive that input within the
period, or stop its watchdog before an expected long wait. Checks occur in
the existing task scan, before the current-task sleep exclusion and before
that task's wait timeout.

Expiry calls `rtos_wdg_expired_cb(const rtos_tcb_t *tcb)` immediately from
SysTick with normal interrupts masked. Its weak default calls
`crash_dump_capture(CRASH_FAULT_RTOS_WDG, tcb)`: the record holds the offending
TCB address in `aux` and the SysTick-context registers, with PSP at the
interrupted task's stack, but no stacked frame. It then halts.
An application override must not return, block or call
task-only APIs; keep it bounded. For example, an override can store the
TCB in `.noinit` and call `system_reset()`:

```c
static const rtos_tcb_t *volatile wdg_expired_tcb
    __attribute__((section(".noinit"), used));

void rtos_wdg_expired_cb(const rtos_tcb_t *tcb)
{
    wdg_expired_tcb = tcb;
    system_reset();
}
```

The RTOS does not attempt to restart a single task that may own a mutex or
have partially updated shared state. If the kernel itself can stall, keep
the hardware IWDG as a backstop; its setup remains with the application.

A period of N expires on the Nth serviced SysTick after the last start or
feed. With a regular tick period T, that is between approximately (N-1)*T
and N*T, depending on tick phase. At 1000 Hz, resolution is 1 ms, and a
one-tick period can expire almost immediately. Higher-priority IRQ work or
PRIMASK masking can delay checks; coalesced SysTicks are not reconstructed.
This is tick-based detection, not a sub-tick timing guarantee.


## Headers

| Header | What it is |
| ------ | --- |
| `"rtos_task.h"` | TCB, static task configuration, init, start, delay, yield |
| `"rtos_wdg.h"` | optional per-task software watchdog: start, feed, stop, expiry override |
| `"rtos_sem.h"` | init, take, give, give from ISR |
| `"rtos_mutex.h"` | init with ceiling, lock, unlock |
| `"rtos_crit.h"` | nest-safe PRIMASK save/restore |
| `"rtos_port.h"` | CPU seam: switch, tick, idle. Application code should not include this. Implementation is in `rtos_port_*.c`. |
| `"rtos_internal.h"` | Ready FIFOs, tick, task table. Application code should not include this. |

## When the kernel halts

A broken contract calls `system_panic()`: it records a crash with
`CRASH_FAULT_PANIC` and the address of the failed check in `aux`, then halts.

Initialize with a null table, zero entries, or more than 255 entries.
A null TCB, function, or stack; stack smaller than 72 B, not 8-byte aligned,
or size not a multiple of 8. User priority 15 or worse. A non-inactive or
duplicate TCB. Repeated initialization or initialization from an ISR.
Start without initialization, from an ISR, or from an already running task.
A task function that returns.

`give_from_isr` from thread mode. `give` / `take` / `delay` / `lock`
from an ISR or before start. `rtos_delay(RTOS_WAIT_FOREVER)`. Delay,
yield, or a waiting `sem_take` while a mutex is held, or while an
outer `rtos_crit_enter` still has PRIMASK masked. A second blocking
call without a switch.

Lock a mutex you already own, one that already has an owner, or one
whose ceiling is less urgent than your base priority. Unlock one you
do not own, or unlock out of LIFO order. `rtos_mutex_init` with ceiling 15 or worse. A null mutex
or semaphore pointer.

With `RTOS_WDG_ENABLED=ON`: `rtos_wdg_start` with a zero period, or
`rtos_wdg_start` / `rtos_wdg_stop` on a null, unregistered or idle TCB or
before `rtos_init()`. `rtos_wdg_feed` from an ISR, before start, or from a
task that is not RUNNING.

Overflow the painted stack. Empty ready bitmap, which idle is meant to
prevent.

## Calendar, later

Not started. Own CMake target, own headers, not linked with preempt.

1. New sources under `rtos/`. Linking both preempt and calendar on one
   executable is an error. Same malloc ban.
2. Call-and-return slots, one MSP stack.
3. A table: cycle length, each slot start and budget, function pointer.
4. Tick or another timer answers whose slot it is. Overrun goes to the
   calendar-specific overrun policy.
5. Demo `example/rtos_calendar/`. Keep `tests/stub_fw` kernel-free.
6. Host tests for the timetable and overrun, stubbing the tick.

## Out of v1

Scan list. Reasons live in the sections above.

| Item | Status | Where |
| --- | --- | --- |
| malloc in the same image | rejected | [Opting in](#opting-in) |
| Create and delete after start | rejected | [Start](#start) |
| Message queues | rejected | [Semaphores](#semaphores) |
| Wake-highest on a semaphore | ships | [Semaphores](#semaphores) |
| Round-robin at the same priority | rejected | [Scheduling](#scheduling) |
| Tickless idle | rejected | [Time](#time) |
| Priority inheritance | rejected | [Mutexes](#mutexes) |
| Recursive mutexes | rejected | [Mutexes](#mutexes) |
| MPU | this part does not have one | [Why a kernel, and why here](#why-a-kernel-and-why-here) |
| Free-form cooperative scheduler | rejected | [Scheduler products](#scheduler-products) |
| Hybrid preempt + calendar | rejected | [Scheduler products](#scheduler-products) |
| Stackful calendar slots | rejected | [Scheduler products](#scheduler-products) |
| Calendar | next product | [Calendar, later](#calendar-later) |
