# Preemptive RTOS

Optional static-task kernel in [`rtos/`](../rtos/): fixed priorities,
counting semaphores, per-task event flags, word queues, and
priority-ceiling mutexes.
This page covers usage and contracts; [rtos-design.md](rtos-design.md)
explains the choices and the alternatives that were rejected.

Demo: [examples/rtos_preempt/](../examples/rtos_preempt/).

## Opting in

```cmake
target_link_libraries(my_fw PRIVATE
    barestm::firmware_direct
    barestm::rtos_preempt
)
```

That pulls in the scheduler and strong `isr_pendsv` / `isr_systick`. Without
it, both stay weak aliases of `isr_default` in the device vector table.

## Task model

An image has 1-255 user tasks, listed in a static const table, plus the
kernel's idle task. The kernel reserves no task slots, so RAM is the
practical limit.

There are 16 priorities, and 0 is the most urgent. User tasks take 0-14 and
idle owns 15. Tasks of equal priority run in FIFO order with no time slice:
a task keeps the CPU until it blocks, yields, or is preempted by a more
urgent task.

The application provides each task's stack. It must be 8-byte aligned, a
multiple of 8 bytes, and at least `RTOS_STACK_MIN_SIZE` (72 B: 64 B initial
frame plus the 4 B overflow guard, rounded up to 8).

## Start

Follow these steps to setup the scheduler:

1. Initialize the semaphores, mutexes, and queues. They must be ready
   before any task or ISR uses them.
2. Call `rtos_init()` once with the task table.
3. Enable the interrupts whose ISRs give semaphores, set events, or send
   to queues.
4. Call `rtos_start()`, which never returns.

```c
static rtos_sem_t rx_sem;
static rtos_tcb_t tcb;
static uint32_t stack[96] __attribute__((aligned(8)));
static const rtos_task_config_t tasks[] = {
    { &tcb, task_fn, 0, stack, sizeof(stack), 0U, "ctrl" },
};

rtos_sem_init(&rx_sem, 0U);
rtos_init(tasks, sizeof(tasks) / sizeof(tasks[0]));
/* Enable the interrupts that give rx_sem here. */
rtos_start();
```

Give all of these static storage. Static TCBs also start zeroed, as
`rtos_init()` requires. Do not change the table after `rtos_init()`. The
last field, `name`, is optional and only shows up in
[`rtos_task_info()`](#monitoring).

The task set is fixed: tasks cannot be created or deleted, and the kernel
halts if a task function returns. `rtos_start()` adds the idle task, which
has its own 128 B stack and sleeps when nothing else is ready.

`rtos_init()` validates and populates each entry in one O(N) pass. The tick
walks the table once, O(N), skipping idle. Each expired semaphore or queue
waiter costs an O(N) queue unlink, so a tick in which several waiters time
out can take O(N^2).

## Stacks and interrupts

Tasks, and the kernel APIs they call, run on PSP. Exception handlers,
including SysTick and PendSV, run on MSP at `_estack`, so do not place a
task stack at the top of RAM.

Size a task's stack for its deepest call chain plus the 64 B saved when it
is switched out. The bottom word is reserved as an overflow guard, which
leaves `stack_bytes - 4` usable.

The kernel paints each stack with `0xA5A5A5A5` at init. On every context
switch it checks that the saved stack pointer is still inside the stack and
that the guard still holds the fill. If not, it calls
`rtos_stack_overflow_cb(tcb)`, whose weak default records a crash of type
`CRASH_FAULT_RTOS_STACK` with the TCB in `aux` and halts. A strong
definition replaces it under the same rules as the
[watchdog callback](#optional-task-watchdog), except that it runs in
PendSV. This only catches an overflow after the fact: without an MPU
nothing stops the write itself, so a task can corrupt neighbouring
variables before the next switch notices.

Interrupts always run ahead of tasks. An ISR that wakes a more urgent task
does not switch to it directly. It requests a switch, and PendSV, the
lowest-priority exception, performs it once the interrupts have finished.
[rtos-design.md](rtos-design.md#who-switches) explains why.

## Task states

Task init marks a TCB `READY` and queues it to run. One task is `RUNNING`.
`DELAYED` is a sleep, `WAITING` is a semaphore, event, or queue wait.

![Task state transitions](images/rtos-task-states.svg)

Delay, yield, semaphore take, event wait, queue receive, and mutex
lock/unlock must be called by the `RUNNING` task itself. A call from an ISR
or before `rtos_start()` halts. Semaphore give, event set, and a queue send
with timeout 0 never block, so `main`, a task, or an ISR may call them.

A blocking call (delay, yield, etc.) does not switch tasks itself. It sets
the task's new state and pends PendSV, which switches as soon as the call
restores interrupts, before the task runs anything else. Blocking with
interrupts masked, for example inside `rtos_crit_enter()`, therefore halts:
PendSV could not run, so the call would return and the task would keep
running while already marked as blocked.

## Scheduling

The kernel always runs the most urgent ready task. Ready tasks queue in one
FIFO per priority, and a 16-bit bitmap marks which priorities have a task
ready. The lowest set bit picks the next task, because a smaller number is
more urgent, as with ARM exception priorities. [Data
structures](rtos-design.md#data-structures) shows how the FIFOs and the
TCB are laid out.

A task's place in its FIFO is determined by following:
- A task that wakes or yields joins the tail, so it runs after others of
  its priority.
- A preempted task returns to the head, so it resumes first.

Note that `rtos_yield()` and `rtos_delay(0)` are the same call.

A task that wakes takes the CPU only if it is strictly more urgent than the
running task; otherwise it waits in its FIFO. The comparison uses
`run_prio`, which is the task's own priority (unless a [mutex](#mutexes) has
raised it).

For example, a background task at priority 5 is running when an ISR wakes
the control task at priority 0, which was waiting on a semaphore:

![ISR wakes a more urgent task, which preempts through PendSV](images/rtos-preempt-sequence.svg)

## Semaphore

```c
rtos_sem_init(&sem, initial);
rtos_sem_take(&sem, timeout_ticks);
rtos_sem_give(&sem);
```

Straightforward semaphore implementation:
- Provide `initial` count to the init method.
- `give` increments the count, saturating at `UINT32_MAX`, or wakes the head
  waiter.
- `take` waits until it can decrement. If timeout is 0 - tries once, if it is
  `RTOS_WAIT_FOREVER` (`UINT32_MAX`) - wait without a countdown. Waiters are
  ordered by `run_prio`, FIFO within a priority.

`give` works the same from `main`, a task, or an ISR, and pends PendSV only
when the woken task is more urgent than the current one. `take`, `delay`,
or `lock` from an ISR halts.

## Events

```c
rtos_event_set(&tcb, bits);
rtos_event_wait(mask, timeout_ticks);
```

Each task has 32 event flags in its TCB. Any task or ISR sets bits on a
task, and only that task waits on them:
- `set` ORs `bits` into the target's flags. If the target waits on any of
  them, the matched bits are cleared and handed to it, and it wakes.
- `wait` returns immidiately if a bit in `mask` is pending, otherwise it
  waits with a timeout. It returns the matched bits and clears only those,
  or 0 on timeout. Bits outside `mask` stay pending.
- Setting a bit twice before the wait is seen once.
- To wait for several bits, loop and collect them until all are seen.

The target must be a task from the table (any other TCB or a zero mask
halts). The `set` works from `main`, a task, or an ISR, and pends
PendSV only when the woken task is more urgent.

## Queue

```c
rtos_queue_init(&q, buf, 8U);
rtos_queue_send(&q, item, timeout_ticks);
rtos_queue_recv(&q, &item, timeout_ticks);
```

A FIFO of `uint32_t` items in a ring user provides. To pass something
bigger, send an index or pointer into a static pool.
- `send` either hands the item to a waiting receiver, or stores it, or
  waits for a free slot.
- `recv` takes the oldest item. If a sender waits on the full ring, the
  freed slot is filled and the sender wakes. `*item` is written only
  when `recv` returns true.
- Both return false on timeout or a failed try. Timeouts work as for
  semaphore's `take`, and the waiters on each side are ordered by `run_prio`,
  FIFO within a priority.

Monitoring can be done via the following APIs:
- `rtos_queue_count()` for items in the queue
- `rtos_queue_space()` for space left in the queue
- `rtos_queue_peak()` for most items the ring has held since init

## Mutex

```c
rtos_mutex_init(&mutex, ceiling); /* 0-14, most urgent base prio allowed */
rtos_mutex_lock(&mutex);
rtos_mutex_unlock(&mutex);
```

Simple mutex implementation with immediate priority ceiling that
addresses priority inversion problem.

`ceiling` is the most urgent base priority allowed to lock the mutex.
Locking saves the holder's `run_prio` and raises it to the ceiling, so no
other legal user can preempt the holder. Because of that, a legal
contender never finds the mutex busy, and there is no wait queue or
timeout. Unlock restores the saved priority in O(1) and pends a switch if
a ready task is now more urgent.

A more urgent task that never locks the mutex can still preempt the
holder, and so can interrupts.

The kernel halts if a task breaks any of these rules:

- Lock only from a task whose base priority is no more urgent than the
  ceiling.
- Lock only a free mutex. Mutexes are not recursive, so locking one you
  already hold counts as a violation.
- Unlock only a mutex you own, and unlock nested mutexes in reverse order
  (LIFO). Better still, avoid holding several.
- Do not delay, yield, or wait on a semaphore, event, or queue while
  holding a mutex: you would sleep at the ceiling while others need it. A
  try-once call with timeout 0 is allowed.
- Do not lock or unlock from an ISR. Protect data shared with an ISR with
  `rtos_crit_enter()` instead.

## Time

The tick rate is the `RTOS_TICK_HZ` CMake cache variable, 1000 Hz by
default. The kernel programs SysTick from
`SYSTEM_CORE_CLOCK_HZ / RTOS_TICK_HZ`. `rtos_tick_count()` returns the ticks
since `rtos_start()`, wrapping after 2^32 (49.7 days at 1 kHz).

Rules for the delay:
- `rtos_delay(n)` sleeps for `n` ticks. Even `rtos_delay(1)` is guaranteed
  to go into `DELAYED` state. `RTOS_WAIT_FOREVER` is not allowed and halts.
- `rtos_delay_until(&last_wake, period)` wakes at `last_wake + period` and
  advances `last_wake` by `period`. Seed `last_wake` with `rtos_tick_count()`.
  Reseed to skip the missed periods. A tick that arrives during the call wakes
  the task one tick late.

## Monitoring

`rtos_task_count()` and `rtos_task_info(index, &info)` list the table's
tasks in table order, then idle once `rtos_start()` has added it. They work
from `main`, a task, or an ISR, and `rtos_task_self()` returns the running
task (0 before start).

`rtos_task_info()` copies a task's name, priorities, state, ticks left on
its delay or timeout, and the wait list it blocks on. The wait list is
`&sem.wait_head`, `&q.recv_wait`, or `&q.send_wait`, and 0 for an event
wait. Each task's fields are copied with interrupts masked briefly.

`rtos_task_stack_unused(tcb)`, also part of the info, is the stack's
high-water margin: the bytes above the guard that still hold the init fill.
The scan costs O(stack size) and runs at the caller's interrupt level, so
an ISR or a caller inside `rtos_crit_enter()` keeps its masking for it. A task that writes
`0xA5A5A5A5` itself reads as unused there, so keep some headroom.

## Tracing

Configure with `-DRTOS_TRACE_ENABLED=ON` and provide `rtos_trace_config.h`
on the application target's include path:

```cmake
set(RTOS_TRACE_ENABLED ON) # before barestm is added
target_include_directories(my_fw PRIVATE trace) # holds rtos_trace_config.h
```

`rtos_trace_config.h` may define any of the `RTOS_TRACE_*` macros from
[`rtos_trace.h`](../rtos/include/rtos_trace.h), otherwise they are no-op.

| Hook | Fires when |
| --- | --- |
| `TASK_SWITCHED_OUT(tcb)`, `TASK_SWITCHED_IN(tcb)` | PendSV changes the running task |
| `TASK_READY(tcb)` | A delayed or waiting task wakes into its ready FIFO |
| `TASK_BLOCK(tcb, wait_list, timeout_ticks)` | The running task delays or waits |
| `TASK_TIMEOUT(tcb)` | The tick ends a semaphore, event, or queue wait |
| `TICK(tick_count)` | SysTick advances the tick count |
| `DELAY_UNTIL`, `SEM_GIVE`, `SEM_TAKE`, `MUTEX_LOCK`, `MUTEX_UNLOCK`, `EVENT_SET`, `EVENT_WAIT`, `QUEUE_SEND`, `QUEUE_RECV` | The API call returns, with its arguments and result. |
| `ISR_ENTER(exc)`, `ISR_EXIT(exc)` | Called by the application in its ISRs + the kernel calls them around SysTick |

Kernel hooks run with interrupts masked, so they must be short and must not
call kernel APIs other than `rtos_tick_count()` and `rtos_task_self()`. A
hook may read the TCB or object it gets. Hooks from API calls run on the
calling task's stack, while the switch, tick, and SysTick hooks on the MSP.
ISR hooks run in the ISR with interrupts unmasked.

The kernel does not ship a recorder. What the hooks feed is up to the application,
for example:

- A RAM ring buffer of records, read with the debugger after a halt.
- A GPIO set on `TASK_SWITCHED_IN` and cleared on `TASK_SWITCHED_OUT`, to time
  a task on a logic analyzer.
- SEGGER SystemView: `TASK_SWITCHED_IN` to `SEGGER_SYSVIEW_OnTaskStartExec`,
  `TASK_SWITCHED_OUT` to `OnTaskStopExec`, `TASK_READY` to `OnTaskStartReady`,
  `TASK_BLOCK` to `OnTaskStopReady`, and `ISR_ENTER`/`ISR_EXIT` to
  `RecordEnterISR`/`RecordExitISR`.

### CPU load from switch events

The kernel keeps no run-time counters, but the switch hooks are enough to
derive them. A task holds the CPU from its `TASK_SWITCHED_IN` to the next
`TASK_SWITCHED_OUT`. Adding up those intervals per task over a window gives
each task's share, and the CPU load is whatever idle did not use. Idle is
the last entry of `rtos_task_info()`.

## Optional task watchdog

Configure with `-DRTOS_WDG_ENABLED=ON` and include `"rtos_wdg.h"`. Without
it, no watchdog code or counters are compiled in. The definition changes
the TCB layout (36 to 44 bytes).

This is a software watchdog per task, separate from the IWDG/WWDG drivers:
once started, a task must call `rtos_wdg_feed()` at least once per period.

| Call | Context | Effect |
| --- | --- | --- |
| `rtos_wdg_start(&tcb, ticks)` | task or ISR, after `rtos_init()` | set period, reload countdown |
| `rtos_wdg_feed()` | the monitored task | reload the countdown |
| `rtos_wdg_stop(&tcb)` | task or ISR | disarm |
| `rtos_wdg_expired_cb(tcb)` | weak, called from SysTick | expiry handler; override to change policy |

Arming and feeding:

- `rtos_wdg_start()` arms the watchdog with any nonzero period in ticks.
  Starting an armed watchdog replaces its period and reloads the countdown.
- `start` and `stop` take a user task registered with `rtos_init()`. A
  null, unregistered, or idle TCB, or a zero period, halts.
- A watchdog started from `main` begins counting once `rtos_start()`
  starts SysTick.
- `rtos_wdg_feed()` reloads the calling task's own countdown, so only the
  task itself can feed it. Feeding from an ISR or before `rtos_start()`
  halts.
- Feeding or stopping an unarmed watchdog does nothing.

Timing:

- The countdown runs in every task state, including `DELAYED` and
  `WAITING`. Only a start or feed reloads it; yield, preemption, and a
  semaphore wake or timeout do not.
- A period of N expires on the Nth serviced SysTick after the last start
  or feed, so between N - 1 and N tick periods. Masked interrupts or
  higher-priority work can delay a tick, and missed ticks are not
  replayed, so expiry can come later than that but never earlier.

When a countdown reaches zero, SysTick calls `rtos_wdg_expired_cb(tcb)`
with the task that missed its feed. The weak default records a crash of
type `CRASH_FAULT_RTOS_WDG` with the TCB in `aux`, then halts (see
[Crash capture](boot.md#crash-capture)).

To change the policy, define your own `rtos_wdg_expired_cb`. It runs in
SysTick with interrupts masked while the kernel is mid-tick, so it must
not block or call kernel APIs, and it must not return. For example, put
the hardware in a safe state before recording the crash:

```c
void rtos_wdg_expired_cb(const rtos_tcb_t *tcb)
{
    motor_outputs_off(); /* application code: PWM off, relays open */
    crash_dump_capture(CRASH_FAULT_RTOS_WDG, (uint32_t)(uintptr_t)tcb);
}
```

The kernel cannot restart a single task, recovery is for the whole system.
This watchdog runs in SysTick, so it cannot catch a stall that stops
SysTick itself, such as masked interrupts or a stuck ISR. Run the hardware
IWDG alongside it for those cases.

## Headers

Linking `barestm::rtos_preempt` puts only [`rtos/include/`](../rtos/include/)
on the include path. `"rtos.h"` includes all of the headers below. The
kernel's private headers stay next to its sources and cannot be included.

| Header | What it is |
| ------ | --- |
| `"rtos_task.h"` | TCB, static task configuration, init, start, delay, yield, monitoring |
| `"rtos_trace.h"` | Trace hooks, empty unless `rtos_trace_config.h` defines them |
| `"rtos_wdg.h"` | Optional per-task software watchdog |
| `"rtos_sem.h"` | Counting semaphore |
| `"rtos_event.h"` | Per-task event flags |
| `"rtos_queue.h"` | Queue of 32-bit items |
| `"rtos_mutex.h"` | Priority-ceiling mutex |
| `"rtos_crit.h"` | Nest-safe PRIMASK save/restore |
