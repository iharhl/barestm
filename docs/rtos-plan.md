# RTOS design plan (agent brief)

How the kernel is supposed to work, and what must not be reopened without a
new design pass. How-to and pictures: [rtos.md](rtos.md). Forks and rejected
paths: [rtos-decisions.md](rtos-decisions.md). Code: [`rtos/`](../rtos/).

**Status:** v1 preemptive kernel (`barestm::rtos_preempt`) is in-tree.
The next product is `barestm::rtos_calendar` (not started). Do not vendor
FreeRTOS/RTX, do not invent a “please yield” cooperative mode, and do not
mix both schedulers in one image.

## Why a kernel at all

A main loop plus short interrupts is already real-time enough for a lot of
C0 firmware, and it costs no extra RAM. The kernel is for **concurrent
blocking waits** (UART **or** a timeout **or** a button) and several
periodic jobs that get ugly as hand-written state machines.

Hard real-time here means the **worst-case wait is known and small enough**,
not “the OS can interrupt people.” Static tasks after `rtos_start()`, a
cheap scheduler, no heap on the RT path, short ISRs that only wake tasks,
mutexes that cannot invert priorities. Deadlines of tens of microseconds
still belong in **interrupts**. Task-level RT on this chip is the hundreds
of microseconds to milliseconds class.

## Why write it

Vendor kernels (FreeRTOS, RTX, CMSIS-RTOS) fight `-nostdlib`, the coding
rules, and 6 KB RAM. This package writes its own. Opt-in is a CMake
link, same as malloc. The rest of this brief is the shape of that kernel.

## Chip constraints (do not forget)

STM32C011F6: Cortex-M0+, 32 KB flash, **6 KB SRAM**, 12 MHz reset clock,
no MPU, **no BASEPRI**. A kernel lock masks **all** normal interrupts
(`PRIMASK`). RAM is the budget: each stackful task wants 256–512 B; three
or four tasks can eat a third to half of SRAM.

[`irq_enable()`](../core/interrupts.h) always unmasks. Kernel locks must
save/restore PRIMASK ([`rtos_crit.h`](../rtos/rtos_crit.h)). Do not change
`interrupts.h` globally while malloc stays a separate product.

## Two products, one per image

They are different ideas of fairness, not modes of one kernel. Firmware
links the one it wants, the same way it links malloc or not. They cannot
share an image. Both would own SysTick and “who runs.”

```mermaid
flowchart LR
  fwA[Firmware A] --> preempt[barestm rtos_preempt]
  fwB[Firmware B later] --> calendar[barestm rtos_calendar]
  fwA --> startup[barestm firmware]
  fwB --> startup
```

### Preemptive (v1, shipped)

The CPU always runs the highest-priority task that is ready. Tick and
interrupts can steal the CPU. “Hard” vs “background” is **not** a second
scheduler: hard tasks get **high priority** (low number) and an optional
runtime budget; background tasks get low priority and `budget_ticks == 0`.

Target: `barestm::rtos_preempt`. Demo:
[`example/rtos_preempt/`](../example/rtos_preempt/). Host tests:
[`tests/unit/rtos_test.c`](../tests/unit/rtos_test.c) (port stubbed).

### Calendar (not started)

A timetable, not free-form yield. Example:

```
every 10 ms cycle:
  0.0-2.0 ms   control
  2.0-3.0 ms   comms
  3.0-4.0 ms   leds
  4.0-10 ms    idle / slack
```

A slot is a **function that returns** (one stack, call-and-return). No
pause/resume inside a slot. Expected runtime = slot width. Overrun uses
the same `rtos_on_deadline_miss` hook. Awkward for “wake me when this
UART byte arrives”: the ISR stashes data; the slot processes it.

Target later: `barestm::rtos_calendar`, own headers. Do not leak
preemptive-only APIs into a header calendar apps must include.

### Rejected on purpose

- **Vendor kernel** — fights `-nostdlib`, coding rules, and 6 KB RAM.
- **Free-form yield-coop** — one task that forgets to yield blows every
  deadline. The calendar **is** the cooperative product.
- **Hybrid** (hard tasks preempt a calendar in idle) — the timetable
  stops being the truth; slot budgets become soft. One image, one policy.
- **Task abort on miss** — cannot undo PWM/statics/UART; a held mutex
  deadlocks. Safe state is plant-specific; the kernel must not guess GPIO.

## Locked decisions

- In-tree, optional, not in the bootloader or `tests/stub_fw`.
  [`fw_jump()`](../bootloader/fw_jump.c) already stops SysTick and clears
  PendSV.
- Do **not** link `barestm::malloc` with an RTOS target (`#error` both
  ways via `BAREST_HAS_RTOS` / `BAREST_HAS_MALLOC`).
- Static tasks: create before `rtos_start()`, no delete, no create after
  start. Cap 16 user tasks, 16 priorities, **0 = highest**, same-prio FIFO
  (no round-robin). Tick 1 ms, clock stays 12 MHz for now.
- Folder [`rtos/`](../rtos/) next to `core/` / `drivers/`. Split public
  headers: `rtos_task.h`, `rtos_sem.h`, `rtos_mutex.h`, `rtos_miss.h`,
  `rtos_crit.h`. CMake: `add_subdirectory(rtos)` **before** the
  FetchContent early `return()` in the root `CMakeLists.txt`.
- Tasks on **PSP**, kernel/ISRs/PendSV/crash-dump C on **MSP** at
  `_estack`. App stacks, 8-byte aligned. PendSV is the only switch
  (lowest exception prio). SysTick above it; device IRQs above both.
- Mutex: **immediate priority ceiling**, not inheritance. Not recursive.
  Never from ISR. Unlock recomputes `run_prio` from remaining held
  mutexes plus base prio (nested unlock order must not leave a stale
  boost).
- Miss: detect in the kernel, react in the app. Weak
  `rtos_on_deadline_miss`. Default: `CRASH_FAULT_DEADLINE` crash-dump +
  `system_halt()`. `system_reset()` is a helper the hook may call. No
  task abort. Charge budget / count delay only for tasks that are **not**
  still current and waiting for PendSV.
- PendSV masks IRQs for the whole switch (no BASEPRI). `NVIC_ISPR` is
  `NVIC_BASE + 0x100` (0xE000E200), not `+ 0x200`.

## Preemptive kernel (what v1 already is)

- Internal idle task at lowest prio (15, `wfi`) so `main` cannot forget one.
- Ready set: bitmap + FIFO per priority. Preempt only if newly ready is
  **strictly** more urgent. Preempted task → FIFO **head**; yield/wake →
  **tail**.
- `rtos_delay(0)` = yield. Sem take timeout `0` = try once.
  `RTOS_WAIT_FOREVER` = `UINT32_MAX`. ISR wake:
  `rtos_sem_give_from_isr` only.
- `rtos_start()` never returns. [`isr_reset`](../core/startup.c) still
  calls `main()`.

Pitfalls that already bit once: do not mutate ready queues from SysTick
while PendSV is mid-switch; do not retire `delay(1)` on a tick that
fires after the block but before PendSV; ISPR offset is NVIC-relative.

## Next: calendar target

When building `barestm::rtos_calendar`:

1. New sources/headers under `rtos/`, separate CMake target. Linking
   both preempt and calendar on one executable is an error. Same malloc
   ban.
2. Call-and-return slots, one stack (MSP is enough). No per-slot PSP
   stacks.
3. Table: cycle length, each slot start + budget, function pointer.
4. Tick (or a timer) is the referee: “whose slot is it?” Overrun →
   existing miss hook.
5. Demo `example/rtos_calendar/`. Keep `tests/stub_fw` kernel-free.
6. Host tests for the timetable / overrun, stubbing the tick.

Still out until someone reopens the design: malloc+RTOS, task delete,
queues, round-robin, tickless idle, priority inheritance, recursive
mutex, MPU, stackful calendar slots, changing `interrupts.h` globally,
stack canaries, IRQn names in the device header.
