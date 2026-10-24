# Lightweight allocator

This document explains how the opt-in bare-metal allocator works. Source of
truth: [`malloc.c`](../services/malloc/malloc.c) / [`malloc.h`](../services/malloc/malloc.h).


## Opting in

```cmake
target_link_libraries(my_fw PRIVATE barestm::malloc)
```

That pulls in `malloc.c` (`malloc` / `free` / `realloc` / `calloc`).
Firmware that does not link this target has no heap and no dynamic
allocation symbols.

## Where the heap lives

RAM layout (simplified):

```
0x20000000                                                     
  v                                                              
  [ boot data ][ .data ][ .bss ][ .noinit ][ heap ... ][ stack ]
                                            ^ –––––>     <––––– ^
                                         _sheap              _estack
```

- `_estack` is the top of RAM (initial MSP).
- The heap is `[_sheap, _eheap)`. [`sections.ld`](../core/linker/sections.ld)
  places `_sheap` after `.noinit` and sets `_eheap = _estack - _stack_margin`
  (`STACK_MARGIN`, default **256 bytes**).
- At link time, `sections.ld` asserts `_sheap <= _eheap`, rejecting static RAM
  usage that leaves less than the reserved stack margin. This does not check
  actual stack usage or guarantee any usable heap space.
- There is **no** hardware stack/heap collision check at runtime. If the
  stack outgrows the reserved margin, it can corrupt the heap undetected.

Init (`heap_init`) runs on the first `malloc` (including via `calloc` or
`realloc(NULL, ...)`) and carves **one** free block covering that whole range.
`free` / `realloc` of a live pointer require an already-initialized heap;
calling them beforehand is a silent no-op / `NULL`.


## Block format

Every chunk of heap memory is a block with a 4-byte header followed by a
payload. The size field **includes** the header.

```
 block start                                  block end
  v                                            v
  [ hdr: 4B ][ payload: size - 4B ............ ]
             ^
             user pointer when used
```

### Header bit packing (`hdr`)

```
 31                    16 15             1 0
 +----------------------+----------------+-+
 | Magic                | Size (bytes)   |U|
 +----------------------+----------------+-+
```

| Field | Bits | Meaning |
|-------|------|---------|
| Magic | 31:16 | `0xCAFE` - corruption guard |
| Size | 15:1 | Total block size in bytes (always 4-byte aligned, bit 0 of size is unused) |
| Used | 0 | `1` = allocated, `0` = free |

Minimum block size is **8 bytes**: 4-byte header + 4-byte freelist offset
slot (`uint32_t` byte offset from heap start, or `0xFFFFFFFF` for end).


## Free list vs physical layout

Two different views of the same memory:

### 1. Physical order (address order in RAM)

Blocks sit back-to-back: the next block starts `size` bytes after this one,
whether neighbours are free or used. Coalescing uses this view.

```
  [ used A ][ free A ][ used B ][ free B ][ used C ]
```

### 2. Free list (singly linked, address-sorted)

Only **free** blocks appear on the free list. The link is a `uint32_t` offset
from heap start in the first 4 bytes of the free block’s **payload**:

```
  free block:
  [ hdr (free) ][ next offset | ........ unused ........ ]

  free list -> [free A] -> [free B] -> [free C] -> MALLOC_LINK_NONE
```

Used blocks do **not** carry a next pointer; their payload is entirely owned
by the caller.


## Coalescing

On `free`, merge with physically adjacent free neighbours so the heap does
not shatter into tiny free fragments. Because the free list is address-sorted,
one walk finds the free blocks just before (`prev`) and after (`next`) `b`;
a free physical neighbour is always one of them.

### Forward

```
  before:  [## free b ##][## free next ##]
  after:   [####### free b (b+next) #######]
```

If `next` starts where `b` ends, `b` takes over `next`'s list slot and
its header gets the combined size.

### Backward

```
  before:  [## free prev ##][## free b ##]
  after:   [###### free prev (prev+b) ######]
```

If `prev` ends where `b` starts, `prev` absorbs `b` and stays in place.
Otherwise `b` is linked between `prev` and `next`.


## Public APIs

### `malloc`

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

### `free`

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

### `realloc`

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

### `calloc`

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
