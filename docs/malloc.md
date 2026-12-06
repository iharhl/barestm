# Lightweight allocator

This document explains how the opt-in bare-metal allocator works. Source of
truth: [`malloc.c`](../services/malloc/malloc.c) / [`malloc.h`](../services/malloc/malloc.h).


## Opting in

```cmake
target_link_libraries(my_fw PRIVATE barestm::malloc)
```

That pulls in `malloc.c` (`malloc` / `free` / `realloc` / `calloc`).
An application that does not link this target has no heap and no dynamic
allocation symbols.

## Memory location

Example SRAM layour for STM32C011 is shown below. There, you see the
heap spans `[_sheap, _eheap)`.
The [`sections.ld`](../core/linker/sections.ld) places `_sheap` after
`.noinit` and sets `_eheap = _estack - _stack_size` (`STACK_SIZE`
defaults to **256 bytes**).

![SRAM layout: heap between _sheap and _eheap, stack below _estack](images/malloc-ram.svg)

At link time, `sections.ld` asserts `_sheap <= _eheap`, rejecting static RAM usage that leaves less than `STACK_SIZE` for the stack.
This does not check actual stack usage or guarantee any usable
heap space.

There is **no** hardware stack/heap collision check at runtime for M0+.
If the stack outgrows `STACK_SIZE`, it can corrupt the heap undetected.

## Block format

Every chunk of heap memory is a block with a 4-byte header followed by a
payload. The size field **includes** the header.

![Used block: 4-byte header and payload; the header packs magic, size / 2 and the used bit](images/malloc-block.svg)

A free block has the same header with `U = 0`. The first payload word holds
its free-list link: a `uint32_t` byte offset from heap start to the next free
block, or `MALLOC_LINK_NONE` (`0xFFFFFFFF`) at the end. So the minimum block
size is **8 bytes**.

![Free block: header with U = 0, next offset in the first payload word, rest unused](images/malloc-free-block.svg)

### Header bit packing

| Field | Bits | Meaning |
|-------|------|---------|
| Magic | 31:16 | `0xCAFE` - corruption guard |
| Size | 15:1 | Total block size divided by 2 (sizes are 4-byte aligned, so no bits are lost) |
| Used | 0 | `1` = allocated, `0` = free |


## Physical layout and free list

The heap has two views of the same blocks:

![Blocks back to back in address order; free_list links the free ones, skipping used blocks](images/malloc-heap-layout.svg)

- **Physical order** (the row): blocks sit back to back, so the next block
  starts `size` bytes after this one, used or free. Coalescing uses this view.
- **Free list** (the arcs): a singly linked list of only the free blocks,
  sorted by address and starting at `free_list`. Used blocks carry no link.


## Coalescing

On `free`, the block is merged with physically adjacent free neighbours
so the heap does not shatter into tiny free fragments. Because the free
list is address-sorted, one walk finds the free blocks just before
(`prev`) and after (`next`) `b` (a free physical neighbour is always
one of them).

### Forward

```
  before:  [## free b ##][## free next ##]
  after:   [##### free b (b+next) #####]
```

If `next` starts where `b` ends, `b` takes over `next`'s list slot and
its header gets the combined size.

### Backward

```
  before:  [## free prev ##][## free b ##]
  after:   [##### free prev (prev+b) #####]
```

If `prev` ends where `b` starts, `prev` absorbs `b` and stays in place.
Otherwise `b` is linked between `prev` and `next`.


## Public APIs

```c
void *malloc(size_t size);
```

- **Input:** `size` is the number of payload bytes requested, excluding the header.
- **Returns:** a 4-byte-aligned pointer to uninitialized memory, or `NULL` if
  `size` is zero, the request is too large, or no free block fits.
- **Behavior:** initializes the heap on first use, then takes the first free
  block that fits. Splits it if the remainder can hold another free block;
  otherwise uses the whole block. Detected bad header magic calls `system_panic()`.
  Saves and restores the caller's interrupt state around heap operations.

```c
void free(void *ptr);
```

- **Input:** `ptr` is an allocation returned by this allocator that has not
  already been freed, or `NULL`.
- **Returns:** nothing (`void`).
- **Behavior:** releases the block and merges adjacent free blocks for reuse.
  `NULL` is a no-op; an uninitialized heap or a pointer outside the heap is
  ignored. Detected header corruption or double-free calls `system_panic()`.
  Saves and restores the caller's interrupt state around heap operations.

```c
void *realloc(void *ptr, size_t size);
```

- **Inputs:** `ptr` is a live allocation from this allocator or `NULL`;
  `size` is the new payload size in bytes.
- **Returns:** a pointer to the resized allocation, which may move. For a
  nonzero size, allocation failure or an oversized request returns `NULL`
  and leaves the original allocation intact. An uninitialized heap or a
  pointer outside the heap also returns `NULL` when `ptr` is non-NULL.
- **Behavior:** `ptr == NULL` acts as `malloc(size)`; otherwise `size == 0`
  frees the block and returns `NULL`. If the request fits the existing
  payload, returns the same pointer without splitting. Growth allocates a
  new block, copies the old payload, and frees the old block; additional
  bytes are uninitialized. Detected header corruption or an already-freed
  block calls `system_panic()`. Restores the caller's interrupt state before
  allocating and copying on the growth path.

```c
void *calloc(size_t num, size_t size);
```

- **Inputs:** `num` is the element count; `size` is the size of each element
  in bytes.
- **Returns:** a 4-byte-aligned pointer to `num * size` zeroed bytes, or `NULL`
  if either input is zero, multiplication overflows, or allocation fails.
- **Behavior:** checks multiplication for overflow, calls `malloc`, then
  zeroes the allocated bytes. Zeroing happens after `malloc` restores the
  caller's interrupt state, which may still have interrupts disabled.


## IRQ / concurrency model

Heap mutations save PRIMASK, mask IRQs, and restore PRIMASK on the way
out. Nested thread-mode callers keep the outer mask. That protects
**thread-mode** callers against preemption by normal interrupts.

Limitations:

- The heap is not reentrant. Do not call from interrupt context.
- When growing a block, `realloc` restores the caller's interrupt state
  before allocating, copying, and freeing. `malloc` and `free` each disable
  interrupts during their own heap changes, then restore the previous state.

## Corruption handling

Free-list walks and free/realloc of a live block check header magic and
size before the used bit, so a coalesced-away header
is treated as corruption rather than a quiet double-free. An in-heap
already-free block (double-free / already-freed `realloc`) also halts, and so
does a freed block that overlaps its free-list neighbours.
Pointers outside the heap stay silent. Failure calls `system_panic()`,
which records the caller's address in the crash record (boot-data region),
then halts.
