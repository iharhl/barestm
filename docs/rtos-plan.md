# RTOS plan and decisions

This is the design record for the optional kernel in [`rtos/`](../rtos/).
Why these rules exist, and what we rejected. How the code, API, and
switcher work: [rtos.md](rtos.md).

**Where things stand.** Firmware can link `barestm::rtos_preempt` today.
`barestm::rtos_calendar` is the next target and has no code yet. This
tree does not vendor FreeRTOS or RTX. One firmware image runs one
scheduler.

## Why a kernel at all

A `main` loop plus short interrupts is already real-time enough for a
lot of C0 firmware, and it costs no extra RAM. Use that until it hurts.

The kernel is for concurrent blocking waits. A control task that must
wake on a UART byte *or* a 10 ms timeout *or* a button, while a
background task still runs, is ugly as hand-written state machines.
A 1 ms control loop next to a 100 ms LED blinker goes the same way.

Hard real-time here means the worst-case wait is known and small enough.
Task-level work on this chip is the hundreds of microseconds to
milliseconds class. Deadlines of tens of microseconds still belong in
interrupts. The kernel keeps task waits bounded with static tasks, no
heap on that path, short ISRs that only wake someone, and mutexes that
cannot invert priorities.

## Why write it here

FreeRTOS, RTX, and CMSIS-RTOS fight `-nostdlib`, the coding rules, and
6 KB RAM. Opt-in is a CMake link, like malloc. Firmware that skips
`barestm::rtos_preempt` keeps the weak `isr_pendsv` and `isr_systick`
halt aliases in `core/startup.c` and behaves as it does today.

## What the chip forces

STM32C011F6: Cortex-M0+, 32 KB flash, 6 KB SRAM, 12 MHz reset clock.
No memory protection unit. No BASEPRI.

On Cortex-M3 and up, BASEPRI masks interrupts below a threshold and
leaves urgent ones running. M0+ does not have it. A kernel critical
section masks all normal interrupts through PRIMASK. NMI and HardFault
still run.

RAM limits the design. Each stackful task wants 256-512 B if the
function does real work. Three or four of those eat a third to half of
SRAM. How many stacks you create is still a RAM decision.

[`irq_enable()`](../core/interrupts.h) is a raw `cpsie i`. It always
unmasks. The allocator already depends on that. Changing `interrupts.h`
for the kernel would break malloc, which stays a separate product.
Kernel locks save and restore PRIMASK themselves.

There is no MPU, so a task that runs off the end of its stack can smash
neighbouring `.bss`. The kernel paints stacks and checks them on every
switch. That catches overflow earlier. Neighbouring `.bss` is still
writable until then.

## Two kinds of scheduler

Two policies showed up. They are different products. Both would own
SysTick and who runs, so they cannot share an image. Firmware links
the one it wants.

```mermaid
flowchart LR
  fwA[Firmware A] --> preempt[barestm rtos_preempt]
  fwB[Firmware B later] --> calendar[barestm rtos_calendar]
  fwA --> startup[barestm firmware]
  fwB --> startup
```

**Preemptive, fixed priority.** The CPU always runs the most urgent
task that is ready. A tick or a device IRQ can steal the CPU the
moment a more urgent task wakes. Hard and background work share that
scheduler. Hard work gets a more urgent priority number and, if you
want, a CPU budget. Background work gets a worse number and no budget.

This is what v1 ships as `barestm::rtos_preempt`.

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
UART byte arrives." The ISR stashes data, the slot processes it later.

This is the next product, `barestm::rtos_calendar`. No code yet. Own
headers when it exists, so calendar apps do not include preemptive-only
APIs.

**Free-form cooperative yield.** Each task runs until it remembers to
call `yield()`. Small, and familiar if you come from Arduino loops.
One busy `for(;;)` that never yields blows every other wait. There is
no MPU to contain that task, and killing it is unsafe. See [When a job
runs too long](#when-a-job-runs-too-long). A cooperative product is
still worth building. It should be a timetable. Build the calendar for
that. Leave `yield()` off the preemptive kernel.

**Hybrid.** Hard tasks preempt, and a calendar runs in the leftover
time. On paper you get both. The timetable is only true when nothing
urgent is running. Slot "2.0-3.0 ms comms" might start at 4 ms, and you
still have two owners of SysTick. One image, one policy.

Calendar slots, when that target is built, are call-and-return on MSP.
Stackful slots that pause and resume would be a second preemptive
kernel, and 6 KB cannot afford a PSP stack per slot if the point of
calendar is one stack.

## Where it lives

The kernel is optional firmware. The bootloader and `tests/stub_fw`
stay kernel-free. [`fw_jump()`](../bootloader/fw_jump.c) already stops
SysTick and clears PendSV, because IAP owns that tick during an update.

Sources sit in [`rtos/`](../rtos/), next to `core/` and `drivers/`.

Named `IRQn` constants in the device header would replace the bare `5U`
in the example. Not done yet.

### Why malloc cannot share the image

[`barestm::malloc`](malloc.md) assumes one stack descending from
`_estack`. It disables IRQs, then calls `irq_enable()`, which always
unmasks. A nested disable would unmask too soon. A switch to another
task would too. The heap also grows toward the same `_estack` the
kernel wants for the handler stack.

Giving the heap only to background tasks leaves the overlap, and a
hard task must not allocate on the real-time path anyway. Wrapping
malloc in a mutex only fixes reentrancy. The heap still grows into
the stacks, and `irq_enable()` still always unmasks.

On 6 KB you pick stacks or a heap. v1 refuses to link both.

## Task model

### Lifetime

Some kernels create and delete tasks at any time, with stacks from the
heap. That needs malloc. Fragmentation on 6 KB is ugly. Delete while
holding a mutex deadlocks whoever waits on it.

v1 is static. Create before `rtos_start()`, never after, never delete.
The task set is a compile-time fact, like mutex ceilings. The first
switch discards the `main()` stack. TCB, stack, and kernel objects
must live as long as the kernel. A task that returns from its function
halts. There is no join.

### Priority numbers

Priority is a small integer. 0 is the most urgent. 14 is the least
urgent a user task may use. That matches ARM exception priority, where
a lower number wins. Unix `nice` uses the other mapping. A bigger
number is less urgent.

Sixteen levels fit a 16-bit ready bitmap. An 8-task / 8-priority first
guess was too tight, and a byte-wide bitmap saved no RAM.

A newly ready task preempts only if it is strictly more urgent. Same
priority is FIFO. No time slice. Walking every TCB every tick is cheap
at a handful of tasks. A delta-timeout list can wait until the 1 ms
scan misses an IRQ-latency budget.

### Same priority, no round-robin

Round-robin would rotate same-priority tasks on the tick, so two
background workers that both compute would share the CPU. That is extra
work every millisecond, and it adds jitter. A "priority 5 critical
section" can then be interrupted by another priority 5 task.

It also tempts you to dump everything at priority 5 and hope fairness
saves you. On this chip, give tasks different numbers. Two priority-5
hogs that never block. The first starves the second. That is a
priority mistake. For periodic sharing, use the calendar.

### Idle

If the ready bitmap is empty, the switcher has nowhere to go and
halts. Asking the application to create that task is easy to forget.
`rtos_start()` creates idle at priority 15. Users get 0-14. Idle never
yields. A user task at 15 could never preempt it anyway. Reserving 15
makes that hole impossible.

## Who switches

If the switch ran inside SysTick, a device IRQ could preempt the
switcher and mutate the ready queues mid-move. That race already
happened once during bring-up. SysTick and IRQs only request a switch.
PendSV runs it after those higher exceptions have finished.

SVC as a syscall/switch is another exception for little gain on a
kernel this small. Blocking APIs pend PendSV themselves.

There is no BASEPRI, so the switcher masks all normal interrupts while
it walks the FIFOs. SysTick and device IRQs can still preempt a
running task. They cannot preempt the switcher.

Tasks use PSP. Kernel C, ISRs, PendSV, and crash-dump C use MSP at
`_estack`. Calendar, if built, runs on MSP.

Do not change `irq_enable()` to save and restore. Malloc still uses
"disable, then always unmask." The kernel has its own nest-safe lock.
Do not delay, yield, or wait on a semaphore while holding it. Those
paths must take PendSV. Restoring a still-masked PRIMASK would return
before the switch.

Blocking in an ISR is a deadlock. A mutex from IRQ is undefined. The
ceiling is a task rule. The IRQ path is `rtos_sem_give_from_isr`. Ack
the hardware, wake a waiter or bump the count, maybe pend PendSV,
return.

## Semaphores

A counting semaphore is an integer. `give` increments it, `take` waits
until it can decrement. Typical use is an ISR posting and a task
waiting.

Waiters sit in one FIFO, arrival order. `give` wakes the head.
Priority is ignored on that line. If only one task waits, FIFO and
"wake the most urgent" are the same. If two priorities wait on the
same semaphore and the less urgent one arrived first, it wakes first.
That is the hole.

v1 keeps FIFO. Design for one waiter. Shared data uses a mutex.
Wake-highest is a short walk. Add it when someone has several waiters
on one event.

Message queues copy bytes into a buffer. That costs RAM we do not have.
A counting semaphore plus a static slot in the application is enough to
start. Queues stay out of v1.

## Mutexes

Two tasks must not write the same counter at once. A mutex is the
lock they take turns on.

A mutex with no priority rule inverts priorities. A low-priority
logger takes the lock, a medium-priority task preempts the logger and
runs for a long time, and a high-priority control loop sits waiting
for the lock. The control loop is delayed by someone who should never
have beaten it.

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

v1 uses immediate ceiling. Not recursive. Not from an ISR. No timeout.
There is no wait queue. Immediate ceiling plus "do not block while
holding" means a legal contender cannot observe a busy mutex. If the
mutex already has an owner, lock is a ceiling or configuration bug and
halts.

Recursive mutexes hide ownership behind a nesting count. Out of v1.
Double-lock is a halt.

### Do not wait while holding

A critical section here is lock, compute, unlock. If you `rtos_delay`
while holding, you still own the mutex and you are asleep. Everyone
else who needs it is stuck. The ceiling does not help, because the
holder is not running. Same with a waiting `sem_take`. You can
deadlock if the other task needs that mutex to `give`.

v1 halts if you would block with a mutex held.

## Time

SysTick is a countdown timer in the core. v1 programs a 1 ms tick from
`SYSTEM_CORE_CLOCK_HZ`. You can change the period. The scheduler rules
stay the same. Reload must fit in SysTick's 24-bit counter.

Tickless idle would stop the periodic tick and program a one-shot wake
for the next timeout. That needs a wake timer and more clock policy.
v1 stays at 12 MHz with a 1 ms tick.

## When a job runs too long

`budget_ticks` is a per-job CPU cap. A job is a stretch of work
between waits. Wall-clock slots are the calendar product.

The kernel does not know what "safe" means for a motor vs an LED.

Aborting and restarting the task can rewind a stack. It cannot undo
PWM, statics, or a half-written UART byte. A held mutex deadlocks the
next locker. Driving a GPIO "safe state" from the kernel would guess
pins. Calling `system_reset()` from the hook fits an unattended board.
It is slow, and a plant may jerk. The kernel never calls it on its
own. The hook may.

v1 detects in the kernel and reacts in the app. The weak default
halts. Override the hook to limp-home, then halt or reset.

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

Each item is out for a reason already above. Collected here so you can
scan them.

**malloc in the same image.** Heap layout and `irq_enable()` fight the
kernel. See [Why malloc cannot share the image](#why-malloc-cannot-share-the-image).

**Create and delete after start.** Needs a heap, and delete-while-holding
deadlocks whoever waits. See [Lifetime](#lifetime).

**Message queues.** Copies and buffers cost RAM. Use a semaphore plus a
static slot. See [Semaphores](#semaphores).

**Round-robin at the same priority.** Extra tick work, extra jitter,
wrong habit on this chip. See [Same priority, no round-robin](#same-priority-no-round-robin).

**Tickless idle.** Needs a programmable wake and a clock policy. Stay
at 12 MHz, 1 ms. See [Time](#time).

**Priority inheritance and recursive mutexes.** v1 is ceiling plus halt
if you would block while holding. See [Mutexes](#mutexes).

**MPU.** This part does not have one. Stack paint is the overflow check
we can afford.

**Stackful calendar slots.** That would be a second preemptive kernel.
See [Two kinds of scheduler](#two-kinds-of-scheduler).

**Changing `irq_enable()` globally.** Malloc still uses the old
contract. See [Who switches](#who-switches).

**Named `IRQn` in the device header.** The example still uses a bare
`5U` for `EXTI0_1`. See [Where it lives](#where-it-lives).
