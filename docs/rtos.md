# Preemptive RTOS

Optional static-task kernel in [`rtos/`](../rtos/): fixed priorities,
counting semaphores, and priority-ceiling mutexes. This page covers usage
and contracts; [rtos-design.md](rtos-design.md) explains the choices and the
alternatives that were rejected.

Demo: [examples/rtos_preempt/](../examples/rtos_preempt/). Host tests:
[`tests/unit/rtos_test.c`](../tests/unit/rtos_test.c).

## Opting in

```cmake
target_link_libraries(my_fw PRIVATE
    barestm::firmware_direct
    barestm::rtos_preempt
)
```

That pulls in the scheduler and strong `isr_pendsv` / `isr_systick`. Without
it, both stay weak aliases of `isr_default` in the device vector table.

`barestm::malloc` cannot share the image: each target defines
`RTOS_ENABLED` / `MALLOC_ENABLED` and `#error`s if the other is present
([why](rtos-design.md#no-heap)). The bootloader and `tests/stub_fw` stay
kernel-free.

## Knobs

| Knob | Default |
| --- | --- |
| User tasks | 1-255 entries in a static const task table. Idle is extra. |
| Tick | 1000 Hz (`RTOS_TICK_HZ`, CMake cache). Reload must fit in SysTick's 24 bits. |
| Priorities | 16 levels, 0 = most urgent. Users 0-14. Idle owns 15. |
| Same priority | FIFO. No time slice. |
| Stack | App-provided, 8-byte aligned, size a multiple of 8, at least 72 B (64 B initial frame plus the 4 B overflow guard, rounded up to 8). |

RAM limits the practical task count; there is no reserved registry capacity.

## Start

`isr_reset` still calls `main()`. Initialize synchronization objects, call
`rtos_init()` once, then enable task-producing interrupts and call
`rtos_start()`, which never returns.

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

The table, TCBs, stacks, and objects must have static storage, and TCBs
must start zeroed. The first PendSV rebases MSP to `_estack` and discards
`main()`'s call chain. Never pass an automatic table or modify the table
after initialization; `static const` places it in flash.

The task set is fixed: there is no create, delete, or join. A task whose
function returns lands in `rtos_task_exit()` and halts. `rtos_start()`
adds the idle task at priority 15 on a 128 B internal stack; it runs `wfi`
in a loop and keeps the ready set from ever being empty.

`rtos_init()` validates the whole table (O(N^2) duplicate check) before
populating TCBs and ready queues. The tick walks the table once, O(N),
skipping idle. Each expired semaphore waiter costs an O(N) queue unlink, so
a tick in which several waiters time out can take O(N^2). Interrupts stay
masked throughout; account for this latency when choosing the task count
and semaphore timeouts.

## Stacks and priorities

Tasks, and the kernel APIs they call, run on PSP. Exception handlers,
including SysTick and PendSV, run on MSP at `_estack`, so do not place a
task stack at the top of RAM.

Initialization paints each stack with `0xA5A5A5A5`. Every switch checks
that the saved PSP is at or above `stack_low` and that the bottom word is
still the fill; otherwise the kernel halts. Usable depth is
`stack_bytes - 4`. Without an MPU, an overflow can still corrupt
neighbouring `.bss` before the next switch notices.

Exception priorities: device IRQs stay at reset priority 0, SysTick is
`0x80`, PendSV is `0xC0`. PendSV is the only context switch. It masks
interrupts, saves `r4-r11` on the old PSP, resets MSP to `_estack`, calls
`rtos_sched_next`, restores the new task, and returns to thread mode on
PSP. SysTick and IRQs only request a switch, so it runs after they finish.

## Kernel lock

`rtos_crit_enter` / `rtos_crit_exit` save and restore PRIMASK and nest.
Do not call `irq_enable()` inside the kernel: it is a raw `cpsie i` and
always unmasks.

Do not delay, yield, or wait on a semaphore inside the lock. Those paths
need PendSV, and a still-masked PRIMASK would return before the switch;
the kernel halts if a blocking call sees PRIMASK masked. Nesting the lock
around a free mutex lock or a try-once `sem_take` is fine.

## Task states

A TCB starts `READY`, already on its FIFO. One task is `RUNNING`.
`DELAYED` is a sleep, `WAITING` is a semaphore wait.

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

Delay, yield, semaphore take/give, and mutex lock/unlock require the caller
to be `RUNNING`. A second blocking call before the switch halts, so a TCB
is never queued twice.

## Scheduling

The ready set is a 16-bit bitmap plus one circular FIFO per priority. The
lowest set bit is the most urgent priority, matching ARM exception
priority.

A newly ready task preempts only if its `run_prio` is strictly smaller than
the current task's. A preempted task returns to the head of its FIFO; yield
and wake append to the tail. `rtos_yield()` and `rtos_delay(0)` are the
same.

Example: background task at priority 5 is running when an ISR wakes the
control task at priority 0.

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

## Semaphores

```c
rtos_sem_init(&sem, initial);
rtos_sem_take(&sem, timeout_ticks); /* 1 got, 0 timeout */
rtos_sem_give(&sem);
rtos_sem_give_from_isr(&sem);
```

`give` increments the count, saturating at `UINT32_MAX`, or wakes the head
waiter. `take` waits until it can decrement; timeout 0 tries once, and
`RTOS_WAIT_FOREVER` (`UINT32_MAX`) waits without a countdown. Waiters are
ordered by `run_prio`, FIFO within a priority.

ISRs use only `rtos_sem_give_from_isr`, which pends PendSV only when the
woken task is more urgent than the current one. `give_from_isr` from thread
mode, or `give` / `take` / `delay` / `lock` from an ISR, halts.

A blocking `take` restores PRIMASK with an `ISB` (`rtos_crit_exit_sync`)
before reading its result, so the pended switch has happened first.

## Mutexes

```c
rtos_mutex_init(&mutex, ceiling); /* 0-14, most urgent base prio allowed */
rtos_mutex_lock(&mutex);
rtos_mutex_unlock(&mutex);
```

Immediate priority ceiling: `ceiling` is the most urgent base priority
allowed to lock the mutex. Locking saves the holder's `run_prio` and raises
it to the ceiling, so no other legal user can preempt the holder; a more
urgent task that never locks it still can, and so can interrupts. Because
of that, a legal contender never finds the mutex busy, and there is no wait
queue or timeout. Not recursive, not for ISRs.

Avoid holding several mutexes; if you must, unlock in reverse order (LIFO).
Unlock restores the saved priority in O(1) and pends a switch if a ready
task is now more urgent.

Do not delay or wait on a semaphore while holding a mutex: you would sleep
at the ceiling while others need it. The kernel halts if a task blocks with
a mutex held; a try-once `sem_take(..., 0)` is allowed.

These halt: locking with a base priority more urgent than the ceiling,
locking a mutex that already has an owner (including your own), unlocking a
mutex you do not own, and unlocking out of LIFO order.

## Time

The kernel programs SysTick from `SYSTEM_CORE_CLOCK_HZ / RTOS_TICK_HZ`
(reload 11999 at 12 MHz and 1000 Hz). The reload must fit in 24 bits.

`rtos_delay(n)` sleeps for `n` ticks; `RTOS_WAIT_FOREVER` is not allowed
and halts. A task that calls `rtos_delay(1)` stays current until PendSV
runs; a SysTick in that window does not count down its delay, so the sleep
is never skipped.

## Optional task watchdog

Configure with `-DRTOS_WDG_ENABLED=ON` and include `"rtos_wdg.h"`. Without
it, no watchdog code or counters are compiled in. The definition changes
the TCB layout (28 to 36 bytes on ARM, idle included), so
`barestm::rtos_preempt` propagates it to every translation unit. The task
table stays 24 bytes per entry.

This is a software watchdog per task, separate from the IWDG/WWDG drivers:
once started, a task must call `rtos_wdg_feed()` at least once per period.

| Call | Context | Effect |
| --- | --- | --- |
| `rtos_wdg_start(&tcb, ticks)` | task or ISR, after `rtos_init()` | set period, reload countdown |
| `rtos_wdg_feed()` | the monitored task | reload its own countdown |
| `rtos_wdg_stop(&tcb)` | task or ISR | disarm |
| `rtos_wdg_expired_cb(tcb)` | weak, called from SysTick | expiry handler; override to change policy |

Pass a user task registered with `rtos_init()`. The period is any nonzero
`uint32_t`; there is no forever value. Starting an armed watchdog replaces
its period. Feeding or stopping an unarmed watchdog is a no-op. Only the
task itself can feed: feeding from an ISR or from a task that is not
`RUNNING` halts. Every watchdog starts stopped; one started from `main`
counts once SysTick runs.

```c
/* In main, after rtos_init(), with RTOS_WDG_ENABLED=ON: */
rtos_wdg_start(&hard_tcb, HARD_WDG_TICKS);

/* In that task, after each unit of work: */
rtos_wdg_feed();
```

An armed countdown runs in every state, including `DELAYED` and `WAITING`;
yield, preemption, and semaphore wake or timeout do not feed it. A task
that waits for input must get it within the period, or stop its watchdog
first.

A period of N expires on the Nth serviced SysTick after the last start or
feed, so between about (N-1) and N tick periods. Masked interrupts or
higher-priority work can delay the check, and missed ticks are not
replayed.

Expiry calls `rtos_wdg_expired_cb(tcb)` from SysTick with interrupts
masked. The weak default calls `crash_dump_capture(CRASH_FAULT_RTOS_WDG,
tcb)`: the record holds the TCB in `aux` and the SysTick-context registers,
with PSP at the task's stack, but no stacked frame. An override must not
return, block, or call task APIs. For example:

```c
static const rtos_tcb_t *volatile wdg_expired_tcb
    __attribute__((section(".noinit"), used));

void rtos_wdg_expired_cb(const rtos_tcb_t *tcb)
{
    wdg_expired_tcb = tcb;
    system_reset();
}
```

The kernel never restarts a single task. Keep the hardware IWDG as a
backstop if the kernel itself can stall.

## Headers

| Header | What it is |
| ------ | --- |
| `"rtos_task.h"` | TCB, static task configuration, init, start, delay, yield |
| `"rtos_wdg.h"` | Optional per-task software watchdog |
| `"rtos_sem.h"` | Counting semaphore |
| `"rtos_mutex.h"` | Priority-ceiling mutex |
| `"rtos_crit.h"` | Nest-safe PRIMASK save/restore |
| `"rtos_port.h"` | CPU seam (switch, tick, idle), implemented in `rtos_port_<cpu>.c` and `rtos_switch_<cpu>.S`. Not for application code. |
| `"rtos_internal.h"` | Ready FIFOs, tick, task table. Not for application code. |

## When the kernel halts

A broken contract calls `system_panic()`, which records a crash with
`CRASH_FAULT_PANIC` and the address of the failed check in `aux`, then
halts. The contracts:

- **Init and start:** null table, zero or more than 255 entries; null TCB,
  function, or stack; stack under 72 B, misaligned, or not a multiple of 8;
  user priority 15 or worse; a TCB that is not inactive (zeroed) or
  appears twice; repeated init; init or start from an ISR; start before
  init or from a running task.
- **Tasks:** a task function returns; the painted stack overflows; the
  ready set is empty.
- **Blocking:** `give` / `take` / `delay` / `lock` from an ISR or before
  start; `give_from_isr` from thread mode; `rtos_delay(RTOS_WAIT_FOREVER)`;
  delay, yield, or a waiting `take` with a mutex held or PRIMASK masked; a
  second blocking call before the switch.
- **Mutexes and semaphores:** a null pointer; `rtos_mutex_init` with
  ceiling 15 or worse; the lock and unlock misuse listed under
  [Mutexes](#mutexes).
- **Watchdog** (`RTOS_WDG_ENABLED=ON`): `rtos_wdg_start` with a zero
  period; `start` / `stop` on a null, unregistered, or idle TCB, or before
  `rtos_init()`; `rtos_wdg_feed` from an ISR, before start, or from a task
  that is not `RUNNING`.
