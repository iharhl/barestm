# Preemptive RTOS

How `barestm::rtos_preempt` works. Source is [`rtos/`](../rtos/). Why
these rules exist, and what we rejected: [rtos-plan.md](rtos-plan.md).

## Opting in

```cmake
target_link_libraries(my_fw PRIVATE
    barestm::firmware_direct
    barestm::rtos_preempt
)
```

That pulls in the scheduler, the Cortex-M0+ port, 1 ms SysTick, and
strong `isr_pendsv` / `isr_systick`. They override the weak halt aliases
in `core/startup.c`. Skip the target and those handlers stay halt.

Do not link `barestm::malloc` in the same image. Both targets define
`BAREST_HAS_RTOS` / `BAREST_HAS_MALLOC` and `#error` if the other is
present, in `rtos_task.h` / `rtos_task.c` and `malloc.h` / `malloc.c`.

CMake adds `rtos/` before the FetchContent early `return()` in the root
`CMakeLists.txt`, so a consumer who never links the target still has
the `barestm::rtos_preempt` alias defined.

The bootloader and `tests/stub_fw` stay kernel-free.
[`fw_jump()`](../bootloader/fw_jump.c) already stops SysTick and clears
PendSV.

In-tree demo: [example/rtos_preempt/](../example/rtos_preempt/). Host
tests: [`tests/unit/rtos_test.c`](../tests/unit/rtos_test.c).

The example pends `EXTI0_1` by writing `NVIC_ISPR`. That register is at
`NVIC_BASE + 0x100`, which is `0xE000E200`. ARM documents offsets from
the system-control space at `0xE000E000`. Adding `0x200` to `NVIC_BASE`
lands in the wrong place. The comment lives in
[`stm32c011xx.h`](../device/stm32c011xx/stm32c011xx.h). The example
uses `5U` for `EXTI0_1_IRQn`.

## Knobs

| Knob | Default |
| --- | --- |
| User tasks | at most 16 (`RTOS_TASK_MAX`, CMake cache). Idle is extra. |
| Tick | 1000 Hz (`RTOS_TICK_HZ`, CMake cache). Reload must fit in SysTick's 24 bits. |
| Priorities | 16 levels, 0 = highest. Users 0-14. Idle owns 15. |
| Same priority | FIFO. No time slice. |
| Stack | app-provided, 8-byte aligned, size a multiple of 8, at least 64 B (the initial frame). |

Create 16 stacks and SRAM dies first. The cap is an array bound.

## Start

`isr_reset` still calls `main()`. You create objects and tasks there,
then call `rtos_start()`. That call never returns.

```c
rtos_task_create(&tcb, fn, arg, stack, sizeof(stack), prio, budget_ticks);
rtos_start(); /* noreturn */
```

`stack` is application-provided, 8-byte aligned, size a multiple of 8,
at least 64 bytes.
The TCB and stack must outlive `rtos_start()`. Use static storage. The
first PendSV rebases MSP to `_estack` and discards the `main()` call
chain, so an automatic array in `main` is gone.

User `prio` is 0-14 (`RTOS_PRIO_USER_LOWEST`). Idle is 15, created by
`rtos_start()` on a 256 B internal stack, `wfi` in a loop. It does not
count against `RTOS_TASK_MAX`. User create with priority 15 or worse
halts.

`rtos_delay(0)` yields. `rtos_sem_take(..., 0)` tries once.
`RTOS_WAIT_FOREVER` is `UINT32_MAX`. `budget_ticks` of `0` means off. A
budget of 1 can fire on the next tick.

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

## Stacks and privilege

Tasks use the process stack pointer (PSP). Kernel C, ISRs, PendSV, and
crash-dump C use the main stack pointer (MSP) at `_estack`. Do not park
a task stack at the top of RAM.

Create paints the stack with `0xA5A5A5A5`. Every switch checks that
the saved PSP is at or above `stack_low` and that the bottom word is
still the fill. Smash that word and the kernel halts.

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

The crash dump already picks MSP vs PSP from EXC_RETURN, then resets SP
to `_estack`.

## Kernel lock

`rtos_crit_enter` / `rtos_crit_exit` save and restore PRIMASK. Nested
enters work. Do not call `irq_enable()` inside the kernel. It always
unmasks.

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
`DELAYED` is a sleep. `WAITING` is a semaphore. A task that returns
from its function lands in `rtos_task_exit()` and halts.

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
from bit 0. A newly ready task preempts only if its `run_prio` is
strictly smaller. A preempted task returns to the head of its FIFO. It
still had the CPU. Yield and wake go to the tail.

```mermaid
flowchart TB
  bitmap["bitmap: lowest set bit = most urgent prio"]
  bitmap --> p0["prio 0 FIFO"]
  bitmap --> p1["prio 1 FIFO"]
  bitmap --> pN["prio 15 FIFO idle"]
  p0 --> run[PendSV pops this head]
```

A blocking call or ISR only pends PendSV, then unmasks. PendSV saves
the old PSP, parks a still-`RUNNING` task at the FIFO head, pops the
highest ready task, restores its PSP.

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

The IRQ path is `rtos_sem_give_from_isr`. It only pends PendSV when the
woken task's `run_prio` is strictly smaller than whoever is current.
Calling `give_from_isr` from thread context, or `give` / `take` /
`delay` / `lock` from an ISR, halts.

`rtos_delay(0)` is yield, also spelled `rtos_yield()`. The running task
goes to the tail of its FIFO.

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

Lock with a base priority more urgent than the ceiling, lock by the
owner again, unlock by a stranger, or lock of a mutex that already has
an owner, calls `system_halt()`. Delay, yield, or a waiting `sem_take`
while holding also halts. Nested lock of a free mutex is fine. A
try-once `sem_take(..., 0)` that fails returns immediately, so it is
allowed.

```mermaid
flowchart LR
  base["base prio 5"] --> lock["lock ceiling 1"]
  lock --> boosted["run_prio 1"]
  boosted --> unlock[unlock]
  unlock --> base
```

A holder at ceiling 1 cannot be preempted by anything at prio 1 or
less urgent. A prio-0 task still can. Interrupts can still preempt the
holder. They must not take the mutex.

## IRQs

Short ISRs should only wake tasks (`rtos_sem_give_from_isr`). Do not take
mutexes, delay, or otherwise block in IRQ context.

```mermaid
flowchart LR
  hw[Peripheral] --> isr[ISR ack plus give_from_isr]
  isr --> waiters[Waiting TCB becomes READY]
  waiters --> maybePend{"run_prio higher?"}
  maybePend -->|yes| pendsv[pend PendSV]
  maybePend -->|no| ret[return to current task]
```

## Tick

The kernel programs SysTick from `SYSTEM_CORE_CLOCK_HZ` /
`RTOS_TICK_HZ`. At the 12 MHz reset clock and 1000 Hz that is reload
11999.

When a task calls `rtos_delay(1)`, it is still `g_rtos_current` until
PendSV runs. If SysTick fires in that window and counts the delay down,
the 1 ms sleep becomes a no-op. `rtos_sched_tick` skips that TCB for
both delay and budget. Host test:
`test_tick_before_switch_does_not_complete_delay`.

## Deadline miss

`budget_ticks` on create is a per-job CPU cap sampled at SysTick.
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
`system_halt()`s. Override the hook if the application must limp-home,
then halt or reset. The default does not return. `system_reset()` is a
helper the hook may call.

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
| `"rtos_port.h"` | ARM switch, SysTick, idle. Application code should not include this. |
| `"rtos_internal.h"` | Ready FIFOs, tick, registry. Application code should not include this. |

## When the kernel halts

`system_halt()` is the reaction to a broken contract.

Create with a null TCB, function, or stack. Stack smaller than 64 B,
pointer not 8-byte aligned, or size not a multiple of 8. User priority
15 or worse. A TCB that is already in the registry. Create after
`rtos_start()`. A 17th user task. A task function that returns.

`give_from_isr` from thread mode. `give` / `take` / `delay` / `lock`
from an ISR or before start. Delay, yield, or a waiting `sem_take`
while a mutex is held, or while an outer `rtos_crit_enter` still has
PRIMASK masked. A second blocking call without a switch.

Lock a mutex you already own, one that already has an owner, or one
whose ceiling is less urgent than your base priority. Unlock one you
do not own. `rtos_mutex_init` with ceiling 15 or worse. A null mutex
or semaphore pointer.

Overflow the painted stack. Empty ready bitmap, which idle is meant to
prevent.
