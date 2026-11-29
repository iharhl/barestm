# RTOS design notes (WIP)

Why [`barestm::rtos_preempt`](rtos.md) looks the way it does, how its core
data structures work, and which alternatives were rejected. Usage and
contracts are in [rtos.md](rtos.md).

## Design idea

A lightweight preemptive kernel for hard real-time work on small
Cortex-M0+ parts.
Hard real-time here means every wait has a known, small worst case, not
that the kernel is fast. Each choice below prefers a bound that can be read
off the source over a feature:

- Fixed priorities and a static task table, so the task set and who can
  preempt whom are fixed at build time.
- Constant-time scheduling: a 16-bit ready bitmap and one FIFO per
  priority.
- Priority-ceiling mutexes, so a task waits for at most one critical
  section of a less urgent task.
- No heap: every TCB, stack, and kernel object is a static, so RAM use is
  known at link time.

The kernel is opt-in through a CMake link, like the allocator. A `main`
loop plus short interrupts is enough for a lot of firmware and costs no
RAM. The kernel is for concurrent blocking waits, such as a control task
that wakes on a UART byte or a 10 ms timeout while a background task keeps
running. Task-level deadlines on an M0+ are hundreds of microseconds to
milliseconds; tens of microseconds still belong in interrupts. FreeRTOS,
RTX, and CMSIS-RTOS do not fit `-nostdlib`, the coding rules, or a few KB
of RAM.

Hardware limitation in Cortex-M0+:

- **No BASEPRI.** Cortex-M3 and up can mask only the less urgent
  interrupts. M0+ can only mask all of them (PRIMASK), so any interrupt
  may wait for the kernel's longest critical section.
- **A few KB of SRAM.** A stackful task needs 256-512 B, so three or
  four tasks can take a big chunk of it. The kernel itself adds a 36 B
  TCB per task and the idle task's 128 B stack.
- **No MPU.** It is optional on M0+, and the kernel does not rely on one.
  A stack overflow cannot be stopped, only detected: the kernel paints
  stacks and checks them on every switch. A runaway task cannot be
  contained either.

## Scheduling policy

**Preemptive with fixed priority** was chosen. The CPU always runs the most
urgent ready task, and a tick or IRQ can switch the moment a more urgent
task wakes.

Considered but rejected:

- **Free-form cooperative yield.** A task keeps the CPU until it yields
  or blocks. The scheduler runs from a tick or an interrupt, it is
  small and needs less locking. But a busy loop in a task that never
  yields blocks all the other tasks.
- **Time-triggered calendar.** A fixed timetable of call-and-return
  slots on one stack, e.g. control at 0-2 ms and comms at 2-3 ms of
  every 10 ms cycle. It suits periodic work with known/hard time
  limits but is not flexible enough for more generic use-cases.

Now regarding the handling of the same priority:
**Strict priority, FIFO within a priority** was chosen. Round-robin time
slicing at equal priority was rejected. It adds work and jitter every
tick.

## Static vs Dynamic

**Static task table** is chosen. Tasks come from a const table and are
never created or deleted at runtime, and every TCB, stack, semaphore, and
mutex is a static. RAM use is then fixed at link time: if the image links,
nothing can run out of memory at runtime.

**Dynamic task** creation was rejected. Creating and deleting tasks at
runtime costs more than it gives here:

- It needs a heap. Fragmentation in a few KB is costly, and whether an
  allocation succeeds, and how long it takes, depends on history, which a
  hard real-time task cannot accept.
- Deletion needs cleanup rules. A task deleted while holding a mutex
  leaves it locked for good, and one deleted while waiting on a semaphore
  leaves a stale queue entry.
- Dynamic task can be replaced by a static task that waits on a
  semaphore.

The kernel and `barestm::malloc` cannot share an image at all. The heap
grows toward `_estack`, which the kernel keeps for the handler stack,
and a context switch in the middle of a heap call would corrupt the
free list.

## Data structures

### TCB (Task Control Block)

The TCB (36-44 B, depends if wdg functionality enabled) holds four kinds of state:

- **Context:** the saved stack pointer and the stack base, which carries
  the overflow guard.
- **Scheduling:** the base priority from the task table, the running
  priority (raised while a mutex is held), and the task state.
- **Waiting:** a tick countdown shared by delays and wait timeouts, the
  outcome of the last wait, the pending event flags, and one wait word: the
  event mask or a queue item in transit.
- **Links:** `next` for the ready FIFO or wait queue the task is in (never
  both), a pointer back to that wait queue, and the mutexes it holds,
  newest first.

![rtos_tcb_t field layout and where each pointer points](images/rtos-tcb.svg)

`sp` stays at offset 0 so PendSV can load it directly. Struct has no padding.

### Task stack

A switched-out task's registers are saved on its own stack, and `sp` in
the TCB points at them. The CPU pushes half of them on exception entry and
PendSV pushes the rest.

![Stack of a switched-out task, with the saved context expanded](images/rtos-stack.svg)

A new task starts with only this 16-word context at the top of its stack,
built at init so that the first switch into it starts the task function.

### Ready FIFOs

Each priority has one FIFO, stored as a circular singly linked list. The
kernel keeps only a pointer to the tail; the tail links to the head, so
one pointer reaches both ends. A 16-bit bitmap marks the non-empty FIFOs,
and its lowest set bit picks the next task.

![Ready bitmap and per-priority circular FIFOs](images/rtos-ready-fifos.svg)

Adding at either end and removing the head take constant time. Both
inserts link the task in after the tail; adding at the tail also moves
the tail pointer. A ring cannot unlink a middle node cheaply, but a ready
task only ever leaves from the head, so this costs nothing and saves a
head pointer per priority.

Idle never blocks, so at least one FIFO is always non-empty.

### Semaphore wait queue

Each semaphore keeps a list of waiting tasks, ordered by priority and
first-come within a priority. A give wakes the first waiter and hands it
the unit directly, so no other task can take it in between.

A waiter also leaves from the middle when its timeout expires. The tick
finds expired tasks by walking the task table, so it knows the task but
not the semaphore. Each waiter therefore points back to the list head,
and the tick unlinks it from there.

![Semaphore wait queue with back pointers](images/rtos-sem-wait-queue.svg)

A give and a timeout leave the woken task in the same state, so the
waker also records the wait result, and the take returns it.

## Who switches

SysTick or an ISR decides that a more urgent task should run. The question
is which code then saves one task's registers and restores the other's.

**PendSV** was chosen. SysTick and ISRs only request a switch. PendSV, at
the lowest exception priority, performs it once every other handler has
finished, so no ISR can change the ready queues mid-switch.

Rejected options:

- **Switch inside SysTick or the ISR.** Potential race condition: a device
  IRQ ca preemt the switch and change the ready queues mid-update.
- **SVC system call.** Unprivileged tasks would need SVC to call the
  kernel. Without an MPU they can still write any RAM, kernel data
  included, so this protects nothing and makes every kernel call an
  exception.

## Semaphores

The common case is an ISR posting and a task waiting for it.

**Counting semaphores with priority-ordered waiters (chosen).** A give
never blocks, so ISRs can post. Gives that arrive before the task runs are
counted, not lost, and with several waiters the most urgent runs first.

Rejected options:

- **Binary semaphores.** The count saturates at 1, so a second give
  before the task runs is lost and an ISR that fires twice looks like
  one event.
- **FIFO waiter order.** A less urgent task that started waiting
  first would run before a more urgent one.
- **A separate `give_from_isr`.** FreeRTOS needs one because its ISRs use
  a different lock on cores with BASEPRI and request the switch
  themselves.

## Events

The common case is one task waking on any of several sources like a UART
byte, a timer, or a stop request.

**Per-task flags, wake on any bit in a mask, clear the matched bits.** The
flags live in the waiter's TCB, so a set call is O(1). A semaphore or queue
waiter also sits in `WAITING`, but with a wait queue head, so a set method
can tell the two apart. The setter clears the matched bits before the
waiter runs, so a repeat set call in between stays pending.

Rejected options:

- **Event group objects.** Several tasks may wait on one group. Broadcast
  to several tasks is rare enough to skip this.
- **Wait-for-all and optional clear.** The mode would need flag bits
  reserved for options or a TCB byte that adds padding.

## Queues

A mechanism to communicate data between threads. The common case is an ISR
or a task passing a value, such as a received byte or a buffer index, to
one task.

**Word items with direct hand-over.** Each item is one `uint32_t`
in a ring the caller provides.

A send that finds a receiver waiting writes the item into the receiver's
`wait_arg` and wakes it. A receive that frees a slot moves a blocked
sender's item from its `wait_arg` into the ring. Both wait queues use the
semaphore's back pointers, so the tick handles queue timeouts with no extra
code.

Rejected options:

- **Items of any size.** Extra complexity not needed for a lightweight RTOS.
- **A separate ISR send.** A send with timeout 0 never blocks, so it can be
  called from any context.

## Mutexes

Without a priority rule, a mutex inverts priorities: a low-priority task
holds the lock, a medium-priority task preempts it for a long time, and a
high-priority task waiting for the lock is delayed by work less urgent
than its own.

**Immediate priority ceiling** is chose to solve this. Locking raises the
holder to the mutex's ceiling. Together with "never block while holding",
a legal contender can never encounter a busy mutex, which removes the wait
queue and timeout. The cost is that each ceiling must be set correctly.

Rejected possibilities:

- **Semaphores only.** Avoids inversion by not sharing data,
  but mutual exclusion is still needed.
- **Priority inheritance.** Would cost more memory and harder to
  implement.
- **Recursive mutexes.** A nesting count hides who owns what and
  costs too much to handle in the kernel.

## Time

**Periodic tick.** SysTick interrupts at `RTOS_TICK_HZ` from the
core clock. It needs no extra timer, its cost is bounded by the task
count, and it gives delays, timeouts, and the task watchdog one shared
unit.

**Tickless idle**, which stops the tick while nothing is due, was left
out: it needs a wake-up timer and clock policy that a kernel this small
does not justify.
