# Preemptive RTOS

Optional kernel for firmware that needs hard real-time tasks. Source of
truth: [`rtos/`](../rtos/). Design notes below match the v1 contract.
Plan and decision catalog: [rtos-plan.md](rtos-plan.md).

## Opting in

```cmake
target_link_libraries(my_fw PRIVATE
    barestm::firmware_direct
    barestm::rtos_preempt
)
```

That pulls in the scheduler, ARM Cortex-M0+ port, SysTick (1 ms), and
strong `isr_pendsv` / `isr_systick` (they override the weak halt aliases in
`core/startup.c`). Images that do not link this target behave as today.

Do **not** link `barestm::malloc` in the same image. Both targets define
`BAREST_HAS_RTOS` / `BAREST_HAS_MALLOC` and `#error` if the other is present.
The bootloader and `tests/stub_fw` stay kernel-free.

In-tree demo: [example/rtos_preempt/](../example/rtos_preempt/).

## What v1 is

- Preemptive only. Same-priority FIFO, no round-robin, no cooperative
  yield-only mode, no calendar scheduler.
- Static tasks: `rtos_task_create()` before `rtos_start()`. TCB, stack,
  and kernel objects must be static (or otherwise live past `rtos_start()`).
  No delete, no create after start. At most `RTOS_TASK_MAX` user tasks
  (default 16). Priorities 0-14 for users (`0` = highest). 15 is idle,
  created by `rtos_start()`.
- Tick = 1 ms from `SYSTEM_CORE_CLOCK_HZ` (12 MHz reset clock → reload 11999).
  Override with CMake `RTOS_TICK_HZ`.
- Mutexes use **immediate priority ceiling**, not inheritance. Not recursive.
  Never from ISR. No timeout and no wait queue: lock of a busy mutex
  `system_halt()`s. The kernel also halts if you would block while holding
  a mutex (delay, yield, or sem wait).
- Counting semaphores. Waiters are FIFO; design for one waiter.
  `rtos_sem_give_from_isr()` is the IRQ wake path.
- Optional `budget_ticks` on create (`0` = none). Per-job CPU cap sampled
  at SysTick. Crossing it calls `rtos_on_deadline_miss()`.
- Stacks are filled with `0xA5`. The bottom word and saved PSP are checked
  on every switch.

Out of v1: task abort, queues, tickless, MPU, priority inheritance, mixing
with malloc.

## Start sequence

`isr_reset` still calls `main()`. Create objects and tasks, then:

```c
rtos_task_create(&tcb, fn, arg, stack, sizeof(stack), prio, budget_ticks);
rtos_start(); /* noreturn */
```

`stack` is application-provided, 8-byte aligned, at least 64 bytes.
The TCB and stack must outlive `rtos_start()`: use static storage.
User `prio` is 0-14 (`RTOS_PRIO_USER_LOWEST`). `rtos_delay(0)` yields.
`rtos_sem_take(..., 0)` tries once. `RTOS_WAIT_FOREVER` is `UINT32_MAX`.
`budget_ticks` is sampled at 1 ms SysTick boundaries (`0` = off). A
budget of 1 can fire on the next tick. IRQ time while the TCB is
current counts toward the cap.

```mermaid
flowchart LR
  reset[isr_reset] --> main[main creates tasks]
  main --> start[rtos_start]
  start --> idle[internal idle task]
  idle --> port[systick plus PendSV]
  port --> first[first PendSV]
  first --> run[highest ready task]
```

## Stacks and privilege

PendSV rebases MSP to `_estack` before the C switcher, so kernel and
ISR C run from the top of RAM. The first switch discards the
`main()` / `rtos_start()` frames; that is why task objects cannot live
on that stack. Tasks run on PSP. PendSV is the only context switch, at
the lowest exception priority. SysTick is above PendSV; device IRQs
stay above both (reset priority `0`). Kernel critical sections
save/restore PRIMASK (`rtos_crit_enter` / `rtos_crit_exit` in
`rtos_crit.h`). Do not delay, yield, or wait on a semaphore inside one:
the kernel halts if the saved PRIMASK is still masked. Do not use
`irq_enable()` inside the kernel: it always unmasks.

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

PendSV masks IRQs for the queue switch (this CPU has no BASEPRI). SysTick
and device IRQs can still preempt a running **task**, not the switcher
itself.

## Task states

A TCB is created `READY` (already on a FIFO). Only one task is `RUNNING`.
Leaving the CPU without blocking puts it back `READY`. `DELAYED` is a
sleep; `WAITING` is a semaphore. There is no delete: a task that
returns from its function halts.

Delay, yield, sem take/give, and mutex lock/unlock require the caller to
be `RUNNING`. Delay, yield, and a blocking `rtos_sem_take` halt if
called while an outer `rtos_crit_enter` still holds PRIMASK, so the API
cannot return before PendSV. A second blocking call without a switch
also `system_halt()`s so the same TCB is not enqueued twice.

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

Tick does **not** count down delay or charge budget for the task that is
still current and waiting for PendSV. That keeps `rtos_delay(1)` from
turning into a no-op if SysTick wins the race.

## Scheduling

Ready set = 16-bit bitmap + circular FIFO per priority (tail pointer
only). A newly ready task preempts only if its running priority is
**strictly** more urgent (smaller number). Same priority stays FIFO: a
preempted task returns to the **head** of its queue; yield and wake go
to the **tail**.

```mermaid
flowchart TB
  bitmap["bitmap: lowest set bit = most urgent prio"]
  bitmap --> p0["prio 0 FIFO"]
  bitmap --> p1["prio 1 FIFO"]
  bitmap --> pN["prio 15 FIFO idle"]
  p0 --> run[PendSV pops this head]
```

Preemption is always deferred to PendSV. A blocking call or ISR only
**pends** the switch, then unmasks. PendSV saves the old PSP (`r4`–`r11`),
parks a still-`RUNNING` task at the FIFO head, pops the highest ready
task, restores its PSP.

```mermaid
sequenceDiagram
  participant Run as RunningTask
  participant ISR as SysTickOrIRQ
  participant Q as ReadyFIFOs
  participant SW as PendSV
  ISR->>Q: wake a task onto the tail
  alt woken run_prio is strictly higher
    ISR->>SW: pend switch
  end
  ISR-->>Run: return from IRQ
  SW->>Run: IRQs off, save PSP
  alt old task still RUNNING
    SW->>Q: push_head old task
  end
  SW->>Q: pop highest ready
  SW->>Run: restore new PSP, IRQs on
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

## Mutex ceiling

Create with `ceiling` = highest (most urgent) base priority allowed to lock
(0-14; 15 is idle and rejected). Lock raises the holder to that ceiling
(or keeps a more urgent nested ceiling). Unlock recomputes running
priority from the **remaining** held mutexes and the task's base
priority, so nested unlock order does not leave a stale boost. Lock
with a base priority more urgent than the ceiling, recursive lock,
unlock by a non-owner, or lock of a mutex that already has an owner
calls `system_halt()`. There is no wait queue and no timeout. Delay,
yield, or waiting on a semaphore while holding also halts. Nested lock
of a free mutex is fine. A failed try-once `sem_take(..., 0)` is not a
wait.

If you could sleep while holding, everyone else who needs that mutex
would sit there while you were not even running. The ceiling would not
help. That is why the kernel stops you.

```mermaid
flowchart LR
  base["base prio 5"] --> lock["lock ceiling 1"]
  lock --> boosted["run_prio 1"]
  boosted --> unlock[unlock]
  unlock --> base
```

A low-priority holder that took a ceiling-1 mutex cannot be preempted by
anything at prio 1 or below that also uses that mutex. Interrupts can still
preempt the holder; they must not take the mutex.

## IRQs

Short ISRs should only wake tasks (`rtos_sem_give_from_isr`). Do not take
mutexes, delay, or otherwise block in IRQ context. The ISR path only pends
PendSV when a strictly higher task becomes ready. Sem waiters are FIFO.
Design for one task waiting on that doorbell.

```mermaid
flowchart LR
  hw[Peripheral] --> isr[ISR ack plus give_from_isr]
  isr --> waiters[Waiting TCB becomes READY]
  waiters --> maybePend{"run_prio higher?"}
  maybePend -->|yes| pendsv[pend PendSV]
  maybePend -->|no| ret[return to current task]
```

## Deadline miss

`rtos_on_deadline_miss()` is weak. SysTick calls it **from ISR context**
after dropping the kernel lock (IRQs unmasked). Do not delay, take a
mutex, or otherwise block in the hook. Device IRQs (reset priority 0) can
still preempt it.

The default writes a `crash_dump_t` with `CRASH_FAULT_DEADLINE` (still 64
bytes; no stacked frame, so `frame_status` is invalid) and calls
`system_halt()`. There is no task abort. Override the hook if the
application must log and continue; the default does not return.
`system_reset()` is available when a full reboot is preferred from an
override.

`budget_ticks` is a **per-job CPU cap** sampled at SysTick, not a cycle
counter. `used_ticks` grows only while the task is still `RUNNING` when
the tick fires. Time spent in higher-priority IRQs while that TCB is
current is charged to it. A budget of 1 can fire on the very next tick.
A new job zeroes `used_ticks` on `rtos_delay(n)` with n > 0 and on
`rtos_sem_take` that succeeds or waits. Yield, mutex, and preemption do
not reset. The miss check is equality, so a hook that returns fires once
per job. The default halt makes that irrelevant. This is not a
wall-clock deadline.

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

| Header | API |
| ------ | --- |
| `"rtos_task.h"` | TCB, create, start, delay, yield |
| `"rtos_sem.h"` | init, take, give, give from ISR |
| `"rtos_mutex.h"` | init with ceiling, lock, unlock |
| `"rtos_miss.h"` | miss hook |
| `"rtos_crit.h"` | nest-safe PRIMASK save/restore |

## Later (not v1)

- **Calendar scheduler.** Next product: `barestm::rtos_calendar`,
  call-and-return slots, own image. See [rtos-plan.md](rtos-plan.md).
- **IRQn in the device header.** [`example/rtos_preempt`](../example/rtos_preempt/)
  hard-codes `EXTI0_1_IRQn` as `5U`. A named constant next to the NVIC
  registers would be cleaner when more examples or drivers pend IRQs.
