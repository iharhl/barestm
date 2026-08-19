# RTOS decision tree

Forks inside this custom kernel. Locked contract:
[rtos-plan.md](rtos-plan.md). What shipped: [rtos.md](rtos.md).

Reopening a lock needs a new design pass. The 1 ms tick can move
without changing the shape. Mixing schedulers, linking malloc, or
aborting tasks cannot.

Sources: the two docs above, plus the 18 Aug 2026 planning pass that
wrote them. Chip facts (6 KB SRAM, no BASEPRI, no MPU) are hardware,
not taste.

## Before the tree

These are settled before any scheduler fork. They are not paths in
this tree.

A main loop plus short interrupts is already real-time enough for a
lot of C0 firmware, and it costs no extra RAM. Link this kernel when
you need **concurrent blocking waits** (UART **or** a timeout **or**
a button) and several periodic jobs that rot as hand-written state
machines. Skip it otherwise. That choice is "do I want an RTOS," not
how this one is built.

The kernel is **written here**, not imported. FreeRTOS, RTX, and
friends fight `-nostdlib`, the coding rules, and 6 KB RAM. Opt-in is
the same shape as malloc: link `barestm::rtos_preempt` (or, later,
`barestm::rtos_calendar`) on the firmware that wants it.

Hard real-time here means the **worst-case wait is known and small
enough**. Tens of microseconds still belong in interrupts. Task-level
RT is hundreds of microseconds to milliseconds.

STM32C011F6, Cortex-M0+, 32 KB flash, **6 KB SRAM**, 12 MHz reset
clock. No MPU. No BASEPRI, so a kernel lock masks **all** normal IRQs
(`PRIMASK`). Each stackful task wants 256-512 B. Three or four tasks
can eat a third to half of SRAM. The cap below is headroom; RAM still
decides how many stacks you actually create.

`irq_enable()` always unmasks. Malloc already uses that. The kernel
cannot steal that API without breaking the allocator product.

## Trunk

Two fairness models. Firmware links the one it wants. They cannot
share an image: both would own SysTick and "who runs."

```mermaid
flowchart TB
  shape{Scheduler shape?}
  shape -->|free-form yield| yX[Rejected: one stuck task blows every deadline]
  shape -->|hybrid calendar in idle| hX[Rejected: timetable goes soft]
  shape --> pre["barestm::rtos_preempt v1"]
  shape --> cal["barestm::rtos_calendar later"]
```

The cooperative product worth building is a **timetable**, not
`yield()` when you remember. Hard vs background inside preemptive is
**priority**, not a second kernel.

## 1. Product shape

### Which scheduler?

| Path | Fate | Why |
| --- | --- | --- |
| Free-form yield-coop | Rejected | One task that forgets to yield blows every deadline. |
| Hybrid: hard tasks preempt a calendar in idle | Rejected | The timetable stops being the truth. Slot budgets go soft. |
| Preemptive fixed-priority (`barestm::rtos_preempt`) | v1, shipped | Tick and IRQs can steal the CPU. Hard tasks = low priority number plus optional budget. |
| Call-and-return calendar (`barestm::rtos_calendar`) | Later, not started | A table you can read on paper. Awkward for wake-on-UART. The ISR stashes data, the slot processes it. |

### Calendar slot model (locked even though unbuilt)

| Path | Fate | Why |
| --- | --- | --- |
| Call-and-return, one stack (MSP is enough) | Locked for later | 6 KB cannot afford a PSP stack per slot if the selling point is a cheap timetable. |
| Stackful slots (pause/resume) | Out | That is a second preemptive kernel with a prettier API. |

## 2. Packaging

Bootloader and `tests/stub_fw` stay kernel-free.
[`fw_jump()`](../bootloader/fw_jump.c) already stops SysTick and
clears PendSV. IAP owns that tick.

### Malloc

| Path | Fate | Why |
| --- | --- | --- |
| Heap for background tasks | Out until a design pass | Allocator assumes one stack from `_estack`. It disables IRQs then `irq_enable()` (always unmasks). Not nest-safe, not task-aware. |
| Mutex around malloc, keep both | Out | Still the heap-vs-stacks layout, and hard tasks must not allocate anyway. |
| `#error` if both linked | Locked | `BAREST_HAS_RTOS` / `BAREST_HAS_MALLOC` both ways. Honest on 6 KB. |

## 3. Tasks and scheduling (preemptive v1)

### Lifetime

| Path | Fate | Why |
| --- | --- | --- |
| Create/delete any time, stacks from the heap | Rejected | Needs malloc. Fragmentation on 6 KB. Delete while holding a mutex is a deadlock factory. |
| Static create before `rtos_start()`, no delete | Locked | Task set is a compile-time fact, like the mutex ceilings. A task that returns from its function halts. |

`isr_reset` still calls `main()`. `rtos_start()` never returns. That
keeps CRT and vector ownership where they already are.

### Caps and same-priority policy

| Path | Fate | Why |
| --- | --- | --- |
| 8 user tasks, 8-bit ready bitmap | Raised | Too tight. A byte of priorities was a first guess, not a RAM win. |
| 16 user tasks, 16 priorities, 16-bit ready bitmap, `0` = highest | Locked | Still a cheap "lowest set bit" lookup. RAM dies first if you actually create that many stacks. |
| Round-robin at the same priority | Out | Extra tick work for little gain on a chip this small. |
| Same-priority FIFO | Locked | Preempt only if newly ready is **strictly** more urgent. Preempted task returns to the FIFO **head** (it still had the CPU). Yield/wake go to the **tail**. |

Ready set is a bitmap plus a FIFO per priority. Walking every TCB
every tick would be silly at 12 MHz, and it is also unnecessary.

### Hard vs background

| Path | Fate | Why |
| --- | --- | --- |
| Two schedulers (hard vs soft) | Rejected | Same failure as hybrid. |
| Priority plus optional `budget_ticks` (`0` = none) | Locked | The kernel does not care about your labels. The app does. |

### Idle

| Path | Fate | Why |
| --- | --- | --- |
| App must create an idle task | Rejected | Easy to forget, then "no ready task" is a hole. |
| Internal idle at lowest prio (15), may `wfi` | Locked | `rtos_start()` creates it. |

## 4. Port and IRQs

### Stacks and who switches

| Path | Fate | Why |
| --- | --- | --- |
| Switch inside SysTick | Rejected | Device IRQs would preempt the switcher and mutate ready queues mid-move. Do not mutate queues from SysTick while PendSV is mid-switch. That race already bit once. |
| SVC as the syscall/switch | Extra | Another exception for little gain on a nano-kernel. |
| PendSV only, lowest exception priority | Locked | Classic Cortex-M. SysTick above it (`0x80`), device IRQs at reset prio 0. |
| Tasks on PSP, kernel/ISRs/PendSV/crash-dump C on MSP at `_estack` | Locked | Crash dump already picks MSP vs PSP from EXC_RETURN, then resets SP to `_estack`. Do not park a task stack at the top of RAM. |

PendSV masks IRQs for the **whole** switch. This CPU has no BASEPRI,
so a higher-priority IRQ would otherwise walk the FIFOs inside
`rtos_sched_next`.

Calendar later runs on MSP. No per-slot PSP stacks.

### Critical sections

| Path | Fate | Why |
| --- | --- | --- |
| BASEPRI | Impossible | M0+ does not have it. |
| Change `irq_enable()` to save/restore, globally | Out of v1 | Malloc still uses the old contract. Do not change `interrupts.h` while the two products stay separate. |
| Kernel-local PRIMASK save/restore | Locked | `rtos_crit_enter` / `rtos_crit_exit`. Nest-safe. Do not call `irq_enable()` inside the kernel. |

### What ISRs may do

| Path | Fate | Why |
| --- | --- | --- |
| Full kernel API from IRQ | Rejected | Blocking in an ISR is a deadlock. Mutex from IRQ is undefined on this design. |
| `rtos_sem_give_from_isr` only | Locked | Ack hardware, wake a waiter, maybe pend PendSV, return. Pend only if the woken task is strictly more urgent. |

## 5. Sync and time

### Mutex

A mutex with no priority rule lets a logger stall a control loop.
That is the whole bug.

| Path | Fate | Why |
| --- | --- | --- |
| Semaphore-only in v1 | Considered, dropped | Avoids inversion by refusing shared data. Too cute. You still need mutual exclusion. |
| Priority inheritance | Out | Boosts only once someone is already stuck. Worst-case wait is harder to argue. More TCB state. |
| Immediate priority ceiling | Locked | Ceiling is a static fact, the highest base prio allowed to lock. Lock raises the holder now. A peer waits at most one critical section. |
| Recursive | Out | Nesting counts hide "who owns this." Halt on lock-by-wrong-prio or unlock-by-stranger. |
| From ISR | Forbidden | ISRs still only give semaphores. Ceiling is a **task** rule. USART can still preempt a holder. Fine if the ISR is short and never takes the mutex. |

Unlock **recomputes** `run_prio` from remaining held mutexes plus
base prio. Restoring "the priority from just before this lock" goes
wrong if nested unlocks happen out of order. That is what shipped,
slightly stricter than the first sketch.

### Other objects

| Path | Fate | Why |
| --- | --- | --- |
| Queues | Out of v1 | Copies and buffers cost RAM. Semaphores plus a static slot in the app are enough to start. |
| Counting semaphore, timeout `0` = try once, `RTOS_WAIT_FOREVER` = `UINT32_MAX` | Locked | ISR wake path is give-from-ISR. |
| `rtos_delay(0)` = yield | Locked | Same as "go to the tail of my FIFO." |

### Tick

| Path | Fate | Why |
| --- | --- | --- |
| Tickless idle | Out | Needs a programmable wake timer and more clock policy. Stay at 12 MHz for now. |
| 1 ms SysTick from `SYSTEM_CORE_CLOCK_HZ` | Locked | Reload 11999 at reset clock. Matches the rest of the tree. |

Do not charge delay or budget on a task that is still current and
waiting for PendSV. Otherwise `rtos_delay(1)` can become a no-op if
SysTick wins the race after the block but before the switch.

### Deadline miss

The kernel does not know what "safe" means for a motor vs an LED.

| Path | Fate | Why |
| --- | --- | --- |
| Task abort and restart | Rejected | Can rewind a stack. Cannot undo PWM, statics, or a half-written UART byte. A held mutex deadlocks the next locker. |
| Kernel drives a GPIO safe state | Rejected | Plant-specific. Do not guess pins. |
| Always `system_reset()` | Not the default | Honest for an unattended board, slow, and a plant may jerk. Offered as a helper the hook may call. |
| Detect in the kernel, react in the app | Locked | Weak `rtos_on_deadline_miss`. Default: `CRASH_FAULT_DEADLINE` crash-dump plus `system_halt()`, same as heap corruption. Override to limp-home, then halt or reset. Hook runs from SysTick after dropping the kernel lock. Do not block in it. |

`budget_ticks` is one-shot for the task lifetime. `used_ticks` is
never reset, and the check is equality, so a hook that returns fires
at most once per TCB. Per-activation deadlines (reset on READY) are
not in v1.

## Still out until a design pass

malloc+RTOS, task delete, queues, round-robin, tickless idle,
priority inheritance, recursive mutex, MPU, stackful calendar slots,
changing `interrupts.h` globally, stack canaries, IRQn names in the
device header.

Canaries and named IRQn are listed in [rtos.md](rtos.md) as optional
later. They do not change the scheduler. They are quality-of-life
on a chip with no MPU: a stack overflow today can smash neighbouring
`.bss`.
