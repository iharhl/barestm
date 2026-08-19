# RTOS plan and decisions

This file is the design record for the optional kernel in [`rtos/`](../rtos/).
It is written for someone who has not sat through the planning. If you
need the API, start-up sequence, and pictures, use [rtos.md](rtos.md).

**Where things stand.** Firmware can link `barestm::rtos_preempt` today.
A second product, `barestm::rtos_calendar`, is planned and has no code
yet. This tree does not vendor FreeRTOS or RTX. One firmware image
runs one scheduler, not both.

## Why a kernel at all

A `main` loop plus short interrupts is already real-time enough for a
lot of C0 firmware, and it costs no extra RAM. Use that until it hurts.

The kernel is for concurrent blocking waits. A control task that must
wake on a UART byte *or* a 10 ms timeout *or* a button, while a
background task still runs, is ugly as hand-written state machines.
Several periodic jobs with different periods go the same way.

Hard real-time here means the worst-case wait is known and small enough,
not "the OS can interrupt people." Task-level work on this chip is the
hundreds of microseconds to milliseconds class. Deadlines of tens of
microseconds still belong in interrupts. The kernel's job is to keep
task waits bounded: static tasks, no heap on that path, short ISRs that
only wake someone, mutexes that cannot invert priorities.

## Why write it here

FreeRTOS, RTX, and CMSIS-RTOS fight `-nostdlib`, the coding rules, and
6 KB RAM. Opt-in is a CMake link, the same shape as malloc. Firmware
that does not link `barestm::rtos_preempt` keeps the weak `isr_pendsv`
and `isr_systick` halt aliases in `core/startup.c` and behaves as it
does today.

## What the chip forces

STM32C011F6: Cortex-M0+, 32 KB flash, 6 KB SRAM, 12 MHz reset clock.
No memory protection unit. No BASEPRI.

BASEPRI is the usual Cortex-M trick for "mask interrupts below this
priority, leave the urgent ones running." M0+ does not have it. A
kernel critical section therefore masks **all** normal interrupts
through PRIMASK. NMI and HardFault still run.

RAM is what actually limits the design. Each stackful task wants
256-512 B if the function does real work. Three or four of those eat a
third to half of SRAM. The 16-task cap later in this file is headroom.
How many stacks you create is still a RAM decision.

[`irq_enable()`](../core/interrupts.h) is a raw `cpsie i`. It always
unmasks. The allocator already depends on that. Kernel locks save and
restore PRIMASK themselves in [`rtos_crit.h`](../rtos/rtos_crit.h).
Changing `interrupts.h` for the kernel would break malloc, which stays
a separate product.

There is no MPU, so a task that runs off the end of its stack can smash
neighbouring `.bss`. v1 fills each stack with `0xA5` and checks the
bottom word plus the saved PSP on every switch. That catches overflow
earlier. It is not protection.

## Two kinds of scheduler

A scheduler is a policy for "who runs now." Two honest policies showed
up. They are different products, not modes of one kernel. Both would
own SysTick and the answer to "who runs," so they cannot share an
image. Firmware links the one it wants.

```mermaid
flowchart LR
  fwA[Firmware A] --> preempt[barestm rtos_preempt]
  fwB[Firmware B later] --> calendar[barestm rtos_calendar]
  fwA --> startup[barestm firmware]
  fwB --> startup
```

**Preemptive, fixed priority.** The CPU always runs the most urgent
task that is ready. A tick or a device IRQ can steal the CPU the
moment a more urgent task wakes. "Hard" vs "background" is not a second
scheduler. Hard work gets a more urgent priority number and, if you
want, a CPU budget. Background work gets a worse number and
`budget_ticks == 0`.

This is what v1 ships as `barestm::rtos_preempt`. Demo:
[`example/rtos_preempt/`](../example/rtos_preempt/). Host tests:
[`tests/unit/rtos_test.c`](../tests/unit/rtos_test.c).

**Calendar.** A timetable you can read on paper:

```
every 10 ms cycle:
  0.0-2.0 ms   control
  2.0-3.0 ms   comms
  3.0-4.0 ms   leds
  4.0-10 ms    idle / slack
```

Each slot is a function that runs and returns. One stack. No pause
inside a slot. Expected runtime is the slot width. Overrun uses the
same miss hook as the preemptive kernel. Awkward for "wake me when this
UART byte arrives": the ISR stashes data, the slot processes it later.

This is the next product, `barestm::rtos_calendar`. No code yet. Own
headers when it exists, so calendar apps do not include preemptive-only
APIs.

**Free-form cooperative yield.** Each task runs until it remembers to
call `yield()`. Small, and familiar if you come from Arduino loops.
One busy `for(;;)` that never yields blows every other wait. There is
no MPU to contain that task, and killing it is unsafe. See deadline
miss below. A cooperative product is still worth building. It should
be a timetable, not willpower. That is the calendar, not a `yield()`
API on the preemptive kernel.

**Hybrid.** Hard tasks preempt, and a calendar runs in the leftover
time. On paper you get both. The timetable is only true when nothing
urgent is running. Slot "2.0-3.0 ms comms" might start at 4 ms. Slot
budgets go soft, and you still have two owners of SysTick. One image,
one policy.

Calendar slots, when that target is built, are call-and-return on MSP.
Stackful slots that pause and resume would be a second preemptive
kernel with a prettier API, and 6 KB cannot afford a PSP stack per slot
if the selling point is a cheap timetable.

## Where it lives in the tree

The kernel is optional firmware, not part of boot. The bootloader and
`tests/stub_fw` stay kernel-free. [`fw_jump()`](../bootloader/fw_jump.c)
already stops SysTick and clears PendSV, because IAP owns that tick
during an update.

Sources sit in [`rtos/`](../rtos/), next to `core/` and `drivers/`.
Public headers are split by topic: `rtos_task.h`, `rtos_sem.h`,
`rtos_mutex.h`, `rtos_miss.h`, `rtos_crit.h`. CMake adds the
subdirectory before the FetchContent early `return()` in the root
`CMakeLists.txt`, so a consumer who never links the target still has
the `barestm::rtos_preempt` alias defined.

The example pends `EXTI0_1` by writing `NVIC_ISPR`. That register is at
`NVIC_BASE + 0x100` (`0xE000E200`). ARM documents offsets from the
system-control space at `0xE000E000`. Adding `0x200` to `NVIC_BASE`
lands in the wrong place. The comment lives in
[`stm32c011xx.h`](../device/stm32c011xx/stm32c011xx.h). Named `IRQn`
constants in the device header would make the example less magic. They
are not a scheduler change. Not done yet.

### Why malloc cannot share the image

[`barestm::malloc`](malloc.md) assumes one stack descending from
`_estack`. It disables IRQs, then calls `irq_enable()`, which always
unmasks. That is not nest-safe and not task-aware. The heap also grows
toward the same `_estack` the kernel wants for the handler stack.

Giving the heap only to background tasks does not fix the layout, and a
hard task must not allocate on the real-time path anyway. Wrapping
malloc in a mutex fixes reentrancy, not the heap-vs-stacks overlap, and
not the `irq_enable()` contract.

v1 `#error`s if both targets are linked. `BAREST_HAS_RTOS` and
`BAREST_HAS_MALLOC` fire both ways, in `rtos_task.h` / `rtos_task.c` and
`malloc.h` / `malloc.c`. On 6 KB that is the honest answer: pick
stacks or a heap, not both.

## Tasks

`isr_reset` still calls `main()`. You create objects and tasks there,
then call `rtos_start()`. That call never returns. CRT and the vector
table stay where they already are.

### Lifetime

Some kernels let you create and delete tasks at any time, with stacks
from the heap. That needs malloc. Fragmentation on 6 KB is ugly.
Delete while holding a mutex is a deadlock factory.

v1 is static. Create before `rtos_start()`, never after, never delete.
The task set is a compile-time fact, like mutex ceilings. TCB, stack,
and kernel objects must live as long as the kernel. The first PendSV
rebases MSP to `_estack` and discards the `main()` call chain, so a
stack allocated in `main` as an automatic array is gone.

Create after start, a TCB that is already in the registry, or a 17th
user task, calls `system_halt()`. A task that returns from its function
lands in `rtos_task_exit()` and also halts. There is no join.

### Priority numbers

Priority is a small integer. **0 is the most urgent.** 14 is the least
urgent a user task may use. That matches ARM exception priority, where
a lower number wins. It is the opposite of Unix `nice`, where a bigger
number is "more nice" and less urgent.

Sixteen levels match a 16-bit ready bitmap: the scheduler finds the
most urgent ready task by walking from bit 0. An 8-task / 8-priority
first guess was too tight, and a byte-wide bitmap was not a RAM win.

Ready state is that bitmap plus one circular FIFO per priority. A newly
ready task preempts only if it is **strictly** more urgent, meaning a
smaller `run_prio`. A task that was preempted goes back to the FIFO
head. It still had the CPU. Yield and wake go to the tail.

Walking every TCB every tick is cheap at a handful of tasks. A
delta-timeout list can wait until the 1 ms scan actually misses an
IRQ-latency budget.

| Knob | v1 value |
| --- | --- |
| User tasks | at most 16 (`RTOS_TASK_MAX`, CMake cache). Idle is extra. |
| Tick | 1000 Hz (`RTOS_TICK_HZ`, CMake cache). Reload must fit in SysTick's 24 bits. |
| Priorities | 16 levels, 0 = highest. Users 0-14. Idle owns 15. |
| Same priority | FIFO. No time slice. |
| Stack | app-provided, 8-byte aligned, at least 64 B, which is exactly the initial frame. |

SRAM still dies first if you actually create 16 stacks. The cap is not
a promise that 16 is a good idea.

### Same priority, no round-robin

Round-robin would rotate same-priority tasks on the tick, so two
background workers that both compute would share the CPU. That is extra
work every millisecond, and it adds jitter: a "priority 5 critical
section" can now be interrupted by another priority 5 task.

It also tempts you to dump everything at priority 5 and hope fairness
saves you. On this chip, give tasks different numbers. Two priority-5
hogs that never block: the first starves the second. That is a
priority mistake. Calendar is a better story for periodic sharing
anyway.

### Idle

Something has to run when every user task is sleeping. If the ready
bitmap is empty, `rtos_sched_next` has nowhere to go and halts. Asking
the application to create that idle task is easy to forget.

`rtos_start()` creates an internal idle task at priority 15, 256 B
stack, `wfi` in a loop. It does not count against `RTOS_TASK_MAX`.
User `rtos_task_create` with priority 15 or worse halts.
`RTOS_PRIO_USER_LOWEST` is 14.

Idle never yields. Preemption is strict, so a user task at 15 would
never steal the CPU from idle anyway. Reserving 15 makes that hole
impossible.

## How the CPU moves from task to task

On Cortex-M, a running task can be interrupted by a device IRQ, by
SysTick, or by PendSV. Those are exceptions with priorities. Reset
device IRQs sit at priority 0, the most urgent. SysTick is set to
`0x80`. PendSV is set to `0xC0`, the least urgent exception the kernel
uses.

The actual register save and restore happens in PendSV, not in SysTick.
If the switch ran inside SysTick, a device IRQ could preempt the
switcher and mutate the ready queues mid-move. That race already
happened once during bring-up. PendSV is the classic Cortex-M answer:
SysTick and IRQs only *request* a switch. The switch itself runs when
those higher exceptions have finished.

SVC as a syscall/switch is another exception for little gain on a
kernel this small. Blocking APIs pend PendSV themselves.

PendSV masks interrupts for the whole switch (`cpsid` around
`rtos_sched_next`). There is no BASEPRI, so a higher-priority IRQ
would otherwise walk the FIFOs inside the pop. SysTick and device IRQs
can still preempt a running **task**. They cannot preempt the switcher.

Tasks run on the process stack pointer (PSP). Kernel C, ISRs, PendSV,
and crash-dump C run on the main stack pointer (MSP) at `_estack`.
PendSV writes `_estack` into MSP before `rtos_sched_next`, so the first
return through PSP does not leave `main()` frames under later ISRs.
Crash dump already picks MSP vs PSP from EXC_RETURN, then resets SP to
`_estack`. Do not park a task stack at the top of RAM. PendSV returns
with `0xFFFFFFFD`, which is thread mode using PSP.

Calendar, if built, runs on MSP. No per-slot PSP stacks.

### Kernel locks and irq_enable

A critical section has to stop SysTick and device IRQs from touching
the same queues. BASEPRI would let a few IRQs through. The core does
not have it.

Changing `irq_enable()` globally to save/restore would be the tidy
fix. Malloc still uses "disable, then always unmask." The two products
stay separate, so v1 does not change `interrupts.h`.

The kernel has its own nest-safe save/restore: `rtos_crit_enter` /
`rtos_crit_exit`. Do not call `irq_enable()` inside the kernel.

Do not delay, yield, or wait on a semaphore while holding that lock.
Those paths must take PendSV. Restoring a still-masked PRIMASK would
return before the switch. Nested `rtos_crit_enter` around a free mutex
lock or a try-once `sem_take` is fine. A blocking `rtos_sem_take`
restores PRIMASK with `ISB` before reading `wait_result`, so PendSV
runs before the caller looks at the result.

`rtos_start()` enters a critical section and never exits it.
`rtos_port_start()` force-enables IRQs with `cpsie i` once SysTick and
the first PendSV are armed.

### What an ISR may call

Blocking in an ISR is a deadlock. A mutex from IRQ is undefined here:
the ceiling is a task rule.

The only kernel API from IRQ is `rtos_sem_give_from_isr`. Ack the
hardware, wake a waiter or bump the count, maybe pend PendSV, return.
Pend only if the woken task is strictly more urgent than whoever is
current. Calling `give_from_isr` from thread context, or
`give` / `take` / `delay` / `lock` from an ISR, halts.

The USART IRQ can still preempt a mutex holder. That is fine if the ISR
is short and never takes the mutex.

## Semaphores

A semaphore here is a doorbell, not a lock. Someone `give`s, someone
`take`s. Typical use: an ISR posts, a task waits. That is how
[`example/rtos_preempt`](../example/rtos_preempt/) wakes `hard_task`.

`take` with timeout 0 tries once and returns. `RTOS_WAIT_FOREVER` is
`UINT32_MAX`. The count saturates at `UINT32_MAX` instead of wrapping.
The ISR path is `rtos_sem_give_from_isr`.

Waiters stand in one FIFO per semaphore, arrival order. `give` wakes
the head. Priority is ignored on that line. If only one task waits,
FIFO and "wake the most urgent" are the same. If two priorities wait
on the same semaphore and the less urgent one arrived first, it wakes
first. That is the hole.

v1 keeps FIFO and documents the contract: design for one waiter.
Shared data uses a mutex, not a semaphore. Wake-highest is a short
walk. Add it when someone actually has several waiters on one event.

Message queues copy bytes into a buffer. That costs RAM this chip does
not have to spare. A counting semaphore plus a static slot in the
application is enough to start. Queues stay out of v1.

`rtos_delay(0)` is yield, also spelled `rtos_yield()`. The running task
goes to the tail of its FIFO.

## Mutexes

A mutex is mutual exclusion for shared data. Two tasks must not write
the same counter at once.

A mutex with no priority rule has a famous failure. A low-priority
logger takes the lock, a medium-priority task preempts the logger and
runs for a long time, and a high-priority control loop sits waiting
for the lock. The control loop is delayed by someone who should never
have beaten it. That is priority inversion.

**Semaphore-only, no mutex.** Avoids inversion by refusing shared data.
Too cute. You still need mutual exclusion.

**Priority inheritance.** When the high-priority task blocks, the
holder is boosted to that priority until it unlocks. The boost happens
after someone is already stuck. Worst-case wait depends on who shows
up. Nested boosts need extra TCB state. Fine for a general-purpose OS.
Awkward when you want to say "a control task waits at most one
critical section."

**Immediate priority ceiling.** Each mutex is created with `ceiling` =
the most urgent base priority allowed to lock it, 0-14. Idle's 15 is
rejected. The moment you lock, your running priority jumps to that
ceiling, before anyone waits. A peer that is also allowed to use this
mutex cannot preempt you, because preemption is strict. A more urgent
task that is *not* allowed to lock it still can, which is why the
ceiling has to be the right number.

v1 uses immediate ceiling. Not recursive: lock by the owner again
halts. Not from an ISR. No timeout. Lock with a base priority more
urgent than the ceiling, or unlock by a stranger, also halts.

There is no wait queue. Immediate ceiling plus "do not block while
holding" means a legal contender cannot observe a busy mutex. If the
mutex already has an owner, lock is a ceiling or configuration bug and
halts.

Unlock recomputes `run_prio` from remaining held mutexes plus base
priority. Restoring "the priority from just before this lock" goes
wrong if nested unlocks happen out of order. After dropping a ceiling,
the scheduler pends a switch if someone ready is now more urgent.

Recursive mutexes hide ownership behind a nesting count. Out of v1.
Double-lock is a halt.

### Do not wait while holding

A critical section here means: lock, compute, unlock. If you
`rtos_delay` while holding, you still own the mutex and you are
asleep. Everyone else who needs it is stuck. The ceiling does not
help, because the holder is not running. The same story with
`sem_take` that waits: you can deadlock if the other task needs that
mutex to `give`.

v1 halts if you would block with a mutex held: delay, yield, or a
`sem_take` that waits. Nested lock of a free mutex is fine. A try-once
`sem_take(..., 0)` that fails is not a wait, so it is allowed. Lock of
a second mutex that is already owned also halts, same as any busy lock.

## Time

SysTick is a countdown timer in the core. The kernel programs it to
fire every 1 ms from `SYSTEM_CORE_CLOCK_HZ`. At the 12 MHz reset clock
that is reload 11999. `RTOS_TICK_HZ` is a CMake cache variable. You can
change the period. The scheduler rules stay the same. Reload must fit
in SysTick's 24-bit counter.

Tickless idle would stop the periodic tick and program a one-shot wake
for the next timeout. That needs a wake timer and more clock policy.
v1 stays at 12 MHz with a 1 ms tick.

When a task calls `rtos_delay(1)`, it is still `g_rtos_current` until
PendSV runs. If SysTick fires in that window and counts the delay down,
the 1 ms sleep becomes a no-op. `rtos_sched_tick` skips that TCB for
both delay and budget. Host test:
`test_tick_before_switch_does_not_complete_delay`.

## When a job runs too long

`budget_ticks` on create is optional. `0` means off. While the task is
still `RUNNING` at the SysTick sample, `used_ticks` goes up. Time spent
in higher-priority IRQs while that TCB is current is charged to it. A
budget of 1 can fire on the next tick.

That counter is a per-job CPU cap, not a lifetime odometer and not a
wall-clock deadline. A new job zeroes `used_ticks` on `rtos_delay(n)`
with n > 0, and on `rtos_sem_take` that succeeds or waits. Yield,
mutex lock/unlock, and preemption do not reset. The miss check is
equality, so a hook that returns fires once per job.

This answers "this IRQ handler ran too long." It does not answer "be
finished by wall-clock tick 10." That kind of timetable is the calendar
product.

When the cap is crossed, the kernel calls `rtos_on_deadline_miss`.
SysTick invokes it after dropping the kernel lock, so IRQs are
unmasked. Do not delay, take a mutex, or otherwise block in the hook.
Device IRQs at reset priority 0 can still preempt it.

The kernel does not know what "safe" means for a motor vs an LED.

Aborting and restarting the task can rewind a stack. It cannot undo
PWM, statics, or a half-written UART byte. A held mutex deadlocks the
next locker. Driving a GPIO "safe state" from the kernel would guess
pins. Always calling `system_reset()` is honest for an unattended
board, slow, and a plant may jerk. `system_reset()` is a helper the
hook may call. It is not the default.

v1 detects in the kernel and reacts in the app. The weak default writes
a `crash_dump_t` with `CRASH_FAULT_DEADLINE` and `system_halt()`s, same
shape as heap corruption. Override the hook to limp-home, then halt or
reset. The default does not return.

## Calendar, next version

Not started. Own CMake target, own headers, not linked with preempt.

1. New sources under `rtos/`. Linking both preempt and calendar on one
   executable is an error. Same malloc ban.
2. Call-and-return slots, one MSP stack.
3. A table: cycle length, each slot start and budget, function pointer.
4. Tick or another timer answers whose slot it is. Overrun goes to the
   existing miss hook.
5. Demo `example/rtos_calendar/`. Keep `tests/stub_fw` kernel-free.
6. Host tests for the timetable and overrun, stubbing the tick.

## Not in this version

These are real absences, not a leftover checklist. Each one is out for
a reason already in the sections above, collected here so a reader can
scan them.

**malloc in the same image.** Heap layout and `irq_enable()` fight the
kernel. See [Why malloc cannot share the image](#why-malloc-cannot-share-the-image).

**Create and delete after start.** Needs a heap, and delete-while-holding
is a deadlock factory. See [Lifetime](#lifetime).

**Message queues.** Copies and buffers cost RAM. Use a semaphore plus a
static slot. See [Semaphores](#semaphores).

**Round-robin at the same priority.** Extra tick work, extra jitter,
wrong habit on this chip. See [Same priority, no round-robin](#same-priority-no-round-robin).

**Tickless idle.** Needs a programmable wake and a clock policy. Stay
at 12 MHz, 1 ms. See [Time](#time).

**Priority inheritance and recursive mutexes.** Ceiling plus halt-on-
block-while-holding is the v1 story. See [Mutexes](#mutexes).

**MPU.** This part does not have one. Stack fill is the overflow check
we can afford.

**Stackful calendar slots.** That would be a second preemptive kernel.
See [Two kinds of scheduler](#two-kinds-of-scheduler).

**Changing `irq_enable()` globally.** Malloc still uses the old
contract. See [Kernel locks and irq_enable](#kernel-locks-and-irq_enable).

**Named `IRQn` in the device header.** The example hard-codes
`EXTI0_1_IRQn` as `5U`. Cleaner later, not a scheduler change. See
[Where it lives in the tree](#where-it-lives-in-the-tree).
