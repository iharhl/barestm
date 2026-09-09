# Lightweight allocator

This document explains how the opt-in bare-metal allocator works. Source of
truth: [`malloc.c`](../core/malloc.c) / [`malloc.h`](../core/malloc.h).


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
  [ crash dump ][ .data ][ .bss ][ .noinit ][ heap ... ][ stack ]
                                            ^ –––––>     <––––– ^
                                         _sheap              _estack
```

- `_sheap` is defined in [`sections.ld`](../core/linker/sections.ld)
  after `.noinit`.
- `_estack` is the top of RAM (initial MSP).
- The allocator treats the usable heap as
  `[_sheap, _estack - STACK_MARGIN)`.
- Default margin is **256 bytes** (`STACK_MARGIN`, shared with linker `_stack_margin`).
  There is **no** hardware stack/heap collision check at runtime - if the
  stack grows into the heap, corruption is silent until something faults.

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
            data_from_block(b) == user pointer when used
```

### Header bit packing (`hdr`)

```
 31                    16 15             1 0
 +----------------------+----------------+-+
 | magic                | size (bytes)   |U|
 +----------------------+----------------+-+
```

| Field | Bits | Meaning |
|-------|------|---------|
| Magic | 31:16 | `0xCAFE` - corruption tripwire |
| Size | 15:1 | Total block size in bytes (always 4-byte aligned, bit 0 of size is unused) |
| Used | 0 | `1` = allocated, `0` = free |

Minimum block size is **8 bytes**: 4-byte header + 4-byte freelist offset
slot (`uint32_t` byte offset from heap start, or `0xFFFFFFFF` for end).

Alignment is **4 bytes only**. Do not rely on this allocator for `uint64_t` /
`double` on Cortex-M0+ (unaligned access traps); use static 8-byte-aligned
buffers for those.


## Free list vs physical layout

Two different views of the same memory:

### 1. Physical order (address order in RAM)

Blocks sit back-to-back. `next_phys(b)` is `(uint8_t *)b + MALLOC_BLOCK_SIZE(b)`,
whether neighbours are free or used. Coalescing uses this view.

```
  [ used A ][ free A ][ used B ][ free B ][ used C ]
```

### 2. Free list (singly linked, address-sorted)

Only **free** blocks appear on `free_list`. The link is a `uint32_t` offset
from heap start in the first 4 bytes of the free block’s **payload**:

```
  free block:
  [ hdr (free) ][ next offset | ........ unused ........ ]

  free_list -> [free A] -> [free B] -> [free C] -> MALLOC_LINK_NONE
```

Walking the free list:

```c
cur = free_list_get_next(cur);   /* follow offset link */
```

`prev` trails `cur` during searches so the list can be relinked when `cur`
is allocated or replaced by a split remainder.

Used blocks do **not** carry a next pointer; their payload is entirely owned
by the caller.


## `malloc`

High-level flow:

1. Reject `size == 0` and overflowed `needed`.
2. Disable IRQs; init the heap if needed.
3. First-fit search of the free list for a block with `MALLOC_BLOCK_SIZE >= needed`.
4. Either **split** or take the **whole** block.
5. Enable IRQs.
6. Return `data_from_block(cur)` (payload pointer) if found.
   Return `NULL` if no free block is large enough.

### Split (leftover is large enough)

When `remaining = MALLOC_BLOCK_SIZE(cur) - needed` is at least `MALLOC_MIN_BLOCK_SIZE`:

```
  before:  [------------ free cur ------------]
  after:   [## used cur ##][--- free split ---]
           |<-- needed -->|<-- remaining ---->|
```

Steps:

1. `split = (uint8_t *)cur + needed` - byte offset into the same region
   (not `block_t *` arithmetic).
2. Write a free header on `split` with size `remaining`.
3. Copy `cur`’s free-list next pointer onto `split` (hand off the list link;
   `cur`’s payload is about to become user data).
4. Rewrite `cur`’s header with size `needed`, used = 1
   (`malloc_block_encode` - size changed).
5. Point `free_list` / `prev` at `split` instead of `cur`.

### No split (leftover too small)

If the block fits but leftover is smaller than `MALLOC_MIN_BLOCK_SIZE`, a leftover
free block would be illegal. The allocator gives the **entire** `cur` to the
caller (internal fragmentation at the end):

```
  before:  [-------- free cur --------]
  after:   [######## used cur ########]
```

Magic and size in `hdr` are already correct, so only the used bit is set:

```c
cur->hdr |= MALLOC_USED_FLAG;
```

Then `cur` is unlinked from the free list (`prev` -> `cur`’s former next).


## `free`

1. `free(NULL)` is a no-op.
2. Recover the header: `block_from_data(ptr)` = `ptr - 4`.
3. Ignore pointers outside the heap.
4. Bad magic, not sane size, or an already-free block ->
   `system_halt()` (heap corruption / double-free).
5. Clear the used bit (`hdr &= ~MALLOC_USED_FLAG`); size/magic stay as-is.
6. `coalesce(b)` then re-insert into the free list.


## Coalescing

On `free`, merge with physically adjacent free neighbours so the heap does
not shatter into tiny free fragments.

### Forward

```
  before:  [## free b ##][## free next ##]
  after:   [####### free b (b+next) #######]
```

Remove `next` from the free list; rewrite `b`’s header with the combined
size via `malloc_block_encode` (magic/used stay free).

### Backward

```
  before:  [## free prev ##][## free b ##]
  after:   [###### free prev (prev+b) ######]
```

`prev_phys` walks from `_sheap` to find the physical predecessor. Remove
`prev` from the free list, absorb `b` into `prev`, then continue with
`b = prev`.

Finally `free_list_insert` puts the merged block back in address order.


## `realloc` / `calloc`

**`realloc(ptr, size)`**

- `ptr == NULL` -> `malloc(size)`.
- `size == 0` -> `free(ptr)`, return `NULL`.
- Pointer outside the heap -> `NULL`.
- Already-freed in-heap pointer -> `system_halt()`.
- If the existing payload already fits the aligned request -> return `ptr`
  (no shrink/split).
- Otherwise `malloc` a new block, `memcpy` the old payload, `free` the old
  pointer. Overflowing sizes return `NULL`.

**`calloc(nmemb, size)`**

- Reject `nmemb * size` overflow.
- `malloc` then `memset` to zero (memset runs with IRQs enabled).

## IRQ / concurrency model

Heap mutations save PRIMASK, mask IRQs, and restore PRIMASK on the way
out. Nested thread-mode callers keep the outer mask. That protects
**thread-mode** callers against preemption by normal interrupts.

Limitations:

- The heap is not reentrant. Do not call from interrupt context.
- `realloc`’s grow path restores PRIMASK before calling `malloc`/`free`
  again (those take their own locks).

## Corruption handling

Free-list walks and free/realloc of a live block check header magic and
size (`malloc_block_size_sane`) before the used bit, so a coalesced-away header
is treated as corruption rather than a quiet double-free. An in-heap
already-free block (double-free / already-freed `realloc`) also halts.
Pointers outside the heap stay silent. Failure calls
`system_halt()` so a debugger can inspect SRAM
(including the reserved crash-dump region).

## Testing notes

Host Unity tests live in [`tests/unit/malloc_test.c`](../tests/unit/malloc_test.c).
They:

- Shadow firmware headers via [`tests/unit/stubs/`](../tests/unit/stubs/).
- Override `MALLOC_HEAP_START` / `MALLOC_HEAP_END` onto a simulated buffer.
- Compile with `-fno-builtin-malloc` (and friends) so the host does not
  rewrite calls to libc.
- `MALLOC_HOST_TEST` renames `malloc` / `free` / `realloc` / `calloc` so
  the test binary does not replace host libc (Linux CI + ASan).
