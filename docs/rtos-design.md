# RTOS design notes

Why [`barestm::rtos_preempt`](rtos.md) looks the way it does, and which
alternatives were rejected. Usage and contracts are in [rtos.md](rtos.md).

## When to use a kernel

A `main` loop plus short interrupts is real-time enough for a lot of C0
firmware and costs no RAM; use it until it hurts. The kernel is for
concurrent blocking waits, such as a control task that wakes on a UART
byte, a 10 ms timeout, or a button while a background task keeps running.
Written as hand-made state machines, that gets ugly quickly.

Hard real-time here means the worst-case wait is known and small enough.
Task-level work on this chip takes hundreds of microseconds to
milliseconds; deadlines of tens of microseconds still belong in
interrupts.

FreeRTOS, RTX, and CMSIS-RTOS do not fit `-nostdlib`, the coding rules, or
6 KB of RAM, so this tree has its own small kernel, opted in by a CMake
link like the allocator.

## Hardware limits

The STM32C011 is a Cortex-M0+ with 6 KB SRAM, no MPU, and no BASEPRI. On
Cortex-M3 and up, BASEPRI masks only the less urgent interrupts; on M0+ a
kernel critical section has to mask every normal interrupt through PRIMASK.

A stackful task doing real work needs 256-512 B, so three or four tasks use
a third to half of SRAM. Without an MPU, a stack overflow cannot be stopped,
only detected: the kernel paints stacks and checks them on every switch.

## Scheduling policy

**Preemptive, fixed priority (chosen).** The CPU always runs the most
urgent ready task, and a tick or IRQ can switch the moment a more urgent
task wakes.

- **Free-form cooperative yield (rejected).** Small and familiar from
  Arduino-style loops, but one busy loop that never yields breaks every
  other task's timing, and without an MPU there is no way to contain it.
- **Time-triggered calendar (possible future product).** A fixed timetable
  of call-and-return slots on one stack, e.g. control at 0-2 ms and comms
  at 2-3 ms of every 10 ms cycle. It suits periodic work and handles
  "wake on this UART byte" poorly. It would be a separate target with its
  own headers, never linked together with the preemptive kernel. Nothing is
  implemented.
- **Hybrid preemption plus calendar (rejected).** The timetable only holds
  while nothing urgent runs, and SysTick would have two owners. One image
  gets one scheduling policy.

**Strict priority, FIFO within a priority (chosen).** Round-robin time
slicing at equal priority was rejected: it adds work and jitter every
tick, lets one priority-5 task interrupt another's critical work, and
invites putting everything at one priority and hoping fairness helps. Two
equal-priority tasks that never block are a priority-assignment mistake.

Sixteen priorities fit a 16-bit ready bitmap. An 8-priority first version
was too tight, and an 8-bit bitmap saved no RAM.

## Static tasks

Tasks come from a static table and are never created or deleted at
runtime. Dynamic creation needs a heap, fragmentation on 6 KB is costly,
and deleting a task that holds a mutex deadlocks its waiters. The task
set, like mutex ceilings, is something you can read off the source.

## No heap

The kernel and `barestm::malloc` cannot share an image. The heap grows
toward `_estack`, which the kernel keeps for the handler stack; a context
switch in the middle of a heap call would corrupt the free list; and a
hard real-time task should not allocate anyway. On 6 KB, an image spends
its spare RAM on task stacks or on a heap, not both.

## Who switches

**PendSV (chosen).** SysTick and IRQs only request a switch; PendSV, at
the lowest priority, performs it after they finish. Switching inside
SysTick was tried during bring-up and raced: a device IRQ preempted the
switch and changed the ready queues mid-update. Using SVC as a system call
was rejected as an extra exception with little gain for a kernel this
small.

## Semaphores

**Counting semaphores with priority-ordered waiters (chosen).** The common
case is an ISR posting and a task waiting; with several waiters, the most
urgent runs after the give. Message queues were rejected because copying
data costs RAM; a semaphore plus a static buffer in the application covers
the need.

## Mutexes

Without a priority rule, a mutex inverts priorities: a low-priority task
holds the lock, a medium-priority task preempts it for a long time, and a
high-priority task waiting for the lock is delayed by work less urgent
than its own.

**Immediate priority ceiling (chosen).** Locking raises the holder to the
mutex's ceiling before anyone can wait, so a control task waits at most
one critical section. Together with "never block while holding", a legal
contender can never find the mutex busy, which removes the wait queue and
timeout. The cost is that each ceiling must be set correctly.

- **Semaphores only (rejected).** Avoids inversion by not sharing data,
  but mutual exclusion is still needed.
- **Priority inheritance (rejected).** The boost only starts once a task
  is already blocked, the worst-case wait depends on which tasks show up,
  and nested boosts need extra TCB state.
- **Recursive mutexes (rejected).** A nesting count hides who owns what;
  a double lock is treated as a bug and halts.

## Time

**Periodic tick at the 12 MHz reset clock (chosen).** Tickless idle, which
stops the tick and programs a one-shot wake-up for the next timeout, was
rejected: it needs a wake-up timer and more clock policy than this part
justifies.
