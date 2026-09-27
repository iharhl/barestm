#if defined(MALLOC_HOST_TEST)
/* Host Unity + ASan/libc must keep the real malloc. */
#define malloc  malloc_under_test
#define free    free_under_test
#define realloc realloc_under_test
#define calloc  calloc_under_test
#endif

#include "malloc.h"

#include "interrupts.h"
#include "mem.h"
#include "system.h"

#if defined(RTOS_ENABLED) && (RTOS_ENABLED)
#error "barestm::malloc cannot be linked with barestm::rtos_preempt"
#endif

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wanalyzer-malloc-leak"
#pragma GCC diagnostic ignored "-Wanalyzer-use-after-free"
#endif

#ifndef STACK_MARGIN
#define STACK_MARGIN 256U
#endif

/* Heap bounds. Firmware uses linker symbols; host tests may override
   MALLOC_HEAP_START / MALLOC_HEAP_END before including this file. */
#ifndef MALLOC_HEAP_START
extern uint8_t _sheap[];
#define MALLOC_HEAP_START _sheap
#endif
#ifndef MALLOC_HEAP_END
extern uint8_t _estack[];
#define MALLOC_HEAP_END _estack
#endif

/* ------------------------------------------------------------------ */
/*  Block header encoding                                             */
/* ------------------------------------------------------------------ */

#define MALLOC_ALIGN          4U
#define MALLOC_HEADER_SIZE    4U
#define MALLOC_LINK_SIZE      4U
#define MALLOC_MIN_BLOCK_SIZE (MALLOC_HEADER_SIZE + MALLOC_LINK_SIZE)
#define MALLOC_LINK_NONE      0xFFFFFFFFU

typedef struct {
    uint32_t hdr; /* packed word: magic | block-size | used-flag */
} block_t;

/*
 * Bit layout of block->hdr:
 *   31 ........................................ 16 15 ........ 1 0
 *   |<------------ MAGIC_VALUE -------------->| |<-- SIZE -->| |U|
 *
 * Block layout in memory (SIZE includes the header):
 *
 *   [ hdr 4B ][ payload ... ]
 *              ^
 *              data_from_block(b) - user pointer when used;
 *              when free, first 4 bytes hold a uint32_t offset to the
 *              next free block, or MALLOC_LINK_NONE:
 *
 *   free_list -> [free A] -> [free B] -> [free C] -> MALLOC_LINK_NONE
 */
#define MALLOC_SIZE_MASK  0x0000FFFEU /* bits 15:1  - block size */
#define MALLOC_USED_FLAG  0x00000001U /* bit 0      - used / free  */
#define MALLOC_HEAP_MAGIC 0xCAFEU     /* 16-bit signature */
#define MALLOC_MAGIC_MASK 0xFFFF0000U /* bits 31:16 */
#define MALLOC_MAGIC_VALUE \
    ((uint32_t)MALLOC_HEAP_MAGIC << 16U) /* MALLOC_HEAP_MAGIC in position */

/* Extract fields from packed hdr field. */
#define MALLOC_BLOCK_SIZE(b) ((b)->hdr & MALLOC_SIZE_MASK)
#define MALLOC_BLOCK_USED(b) ((b)->hdr & MALLOC_USED_FLAG)
#define MALLOC_BLOCK_FREE(b) (!MALLOC_BLOCK_USED(b))
#define MALLOC_BLOCK_MAGIC_OK(b) \
    (((b)->hdr & MALLOC_MAGIC_MASK) == MALLOC_MAGIC_VALUE)

/* Encode a new header value. */
static uint32_t block_encode(uint32_t size, int used)
{
    return MALLOC_MAGIC_VALUE | (size & MALLOC_SIZE_MASK) |
           (used ? MALLOC_USED_FLAG : 0U);
}

/* ------------------------------------------------------------------ */
/*  Heap state                                                        */
/* ------------------------------------------------------------------ */

static block_t *free_list;      /* sorted by address                        */
static uint8_t *heap_start_ptr; /* first usable byte after static data      */
static uint8_t *heap_end_ptr;   /* one past last usable byte (stack margin) */
static int heap_ready;          /* set after first heap_init                */

#if defined(MALLOC_HOST_TEST)
/* Clear state between test cases. */
void malloc_host_reset(void)
{
    free_list      = NULL;
    heap_start_ptr = NULL;
    heap_end_ptr   = NULL;
    heap_ready     = 0;
}
#endif /* MALLOC_HOST_TEST */

/* ------------------------------------------------------------------ */
/*  Helpers                                                           */
/* ------------------------------------------------------------------ */

static uint32_t align_up(uint32_t n)
{
    return (n + (MALLOC_ALIGN - 1U)) & ~(MALLOC_ALIGN - 1U);
}

/* Given a user pointer, recover the block header. */
static block_t *block_from_data(void *ptr)
{
    return (block_t *)((uint8_t *)ptr - MALLOC_HEADER_SIZE);
}

/* Given a block header, return the payload.
 * Used blocks: this is the pointer malloc returns to the caller.
 * Free blocks: the first MALLOC_LINK_SIZE bytes store the free-list link. */
static void *data_from_block(const block_t *b)
{
    return (uint8_t *)b + MALLOC_HEADER_SIZE;
}

// cppcheck-suppress constParameterPointer
static void free_list_set_next(block_t *b, const block_t *next)
{
    uint32_t offset = MALLOC_LINK_NONE;

    if (next != NULL) {
        offset = (uint32_t)((const uint8_t *)next - heap_start_ptr);
    }
    *(uint32_t *)data_from_block(b) = offset;
}

static block_t *free_list_get_next(const block_t *b)
{
    uint32_t offset = *(const uint32_t *)data_from_block(b);

    if (offset == MALLOC_LINK_NONE) {
        return NULL;
    }
    return (block_t *)(heap_start_ptr + offset);
}

/*
 * Physical successor in the heap (may or may not be in the free list).
 * Used for coalescing: when a block is freed, we check whether the next
 * physical block is also free and merge them.
 */
static block_t *next_phys(const block_t *b)
{
    return (block_t *)((uint8_t *)b + MALLOC_BLOCK_SIZE(b));
}

static int is_within_heap(const void *p)
{
    return (const uint8_t *)p >= heap_start_ptr &&
           (const uint8_t *)p < heap_end_ptr;
}

/* True if size is a legal physical step that stays inside the heap. */
static int malloc_block_size_sane(const block_t *b)
{
    const uint32_t sz = MALLOC_BLOCK_SIZE(b);
    const uint8_t *end;

    if (sz < MALLOC_MIN_BLOCK_SIZE || (sz % MALLOC_ALIGN) != 0U) {
        return 0;
    }

    end = (const uint8_t *)b + sz;
    if (end < (const uint8_t *)b || end > heap_end_ptr) {
        return 0;
    }

    return 1;
}

/*
 * Physical predecessor in the heap. Walks forward from heap_start;
 * rejects zero / unaligned / out-of-range sizes so a corrupted header
 * cannot spin forever or HardFault.
 */
static block_t *prev_phys(block_t *b)
{
    block_t *prev = NULL;
    block_t *cur  = (block_t *)heap_start_ptr;

    while ((uint8_t *)cur < (uint8_t *)b && is_within_heap(cur)) {
        if (!MALLOC_BLOCK_MAGIC_OK(cur) || !malloc_block_size_sane(cur)) {
            system_halt();
            return NULL;
        }
        prev = cur;
        cur  = next_phys(cur);
    }

    return prev;
}

/* ------------------------------------------------------------------ */
/*  Free-list maintenance                                             */
/* ------------------------------------------------------------------ */

/* Insert block into the free list preserving address order.
 * The "next" links live in each free block's payload. */
static void free_list_insert(block_t *b)
{
    /* cppcheck does not trace writes through data_from_block casts. */
    // cppcheck-suppress constVariablePointer
    block_t *prev = NULL;
    block_t *cur  = free_list;

    while (cur != NULL && (uint8_t *)cur < (uint8_t *)b) {
        if (!MALLOC_BLOCK_MAGIC_OK(cur)) {
            system_halt();
            return;
        }
        prev = cur;
        cur  = free_list_get_next(cur); /* advance: follow next */
    }

    if (prev == NULL) {
        free_list = b;
    } else {
        free_list_set_next(prev, b); /* prev -> b */
    }
    free_list_set_next(b, cur); /* b -> old cur (or NULL) */
}

/* Remove block from the free list. */
// cppcheck-suppress constParameterPointer
static void free_list_remove(block_t *b)
{
    // cppcheck-suppress constVariablePointer
    block_t *prev = NULL;
    block_t *cur  = free_list;

    while (cur != NULL && cur != b) {
        if (!MALLOC_BLOCK_MAGIC_OK(cur)) {
            system_halt();
            return;
        }
        prev = cur;
        cur  = free_list_get_next(cur); /* advance: follow next */
    }

    if (cur == NULL) {
        return;
    }

    /* Unlink b: prev (or free_list) skips straight to b's successor. */
    if (prev == NULL) {
        free_list = free_list_get_next(b);
    } else {
        free_list_set_next(prev, free_list_get_next(b));
    }
}

/* ------------------------------------------------------------------ */
/*  Coalesce                                                          */
/* ------------------------------------------------------------------ */

/*
 * Merge a newly-freed block with physically adjacent free neighbours
 * (both forward and backward), then re-insert the merged block into
 * the free list. The free list is kept sorted by address, so inserting
 * the merged block preserves the ordering.
 */
static void coalesce(block_t *b)
{
    /* Validate b before next_phys - a bad size can hang or mis-merge. */
    if (!malloc_block_size_sane(b)) {
        system_halt();
        return;
    }

    block_t *next = next_phys(b);

    /* Forward merge:
     *   before:  [## free b ##][## free next ##]
     *   after:   [####### free b (b+next) #######]
     */
    if (is_within_heap(next) && MALLOC_BLOCK_FREE(next)) {
        if (!MALLOC_BLOCK_MAGIC_OK(next) || !malloc_block_size_sane(next)) {
            system_halt();
            return;
        }
        free_list_remove(next);
        b->hdr =
            block_encode(MALLOC_BLOCK_SIZE(b) + MALLOC_BLOCK_SIZE(next), 0);
    }

    /* Backward merge:
     *   before:  [## free prev ##][## free b ##]
     *   after:   [###### free prev (prev+b) ######]
     */
    block_t *prev = prev_phys(b);
    if (prev != NULL && MALLOC_BLOCK_FREE(prev)) {
        free_list_remove(prev);
        prev->hdr =
            block_encode(MALLOC_BLOCK_SIZE(prev) + MALLOC_BLOCK_SIZE(b), 0);
        b = prev; /* merged block is now at prev */
    }

    free_list_insert(b);
}

/* ------------------------------------------------------------------ */
/*  Heap initialisation                                               */
/* ------------------------------------------------------------------ */

/*
 * One-time init. On the first call to malloc() / free() / realloc(),
 * carves a single free block spanning the entire heap region (stack
 * margin excluded). Subsequent calls are no-ops.
 */
static void heap_init(void)
{
    uintptr_t start;
    uintptr_t end;
    uint32_t total;

    if (heap_ready) {
        return;
    }

    start = (uintptr_t)MALLOC_HEAP_START;
    end   = (uintptr_t)MALLOC_HEAP_END;

    /* Reserve stack headroom at the top of RAM. */
    if (end > start + STACK_MARGIN) {
        end -= STACK_MARGIN;
    } else {
        end = start; /* RAM too small for both heap and stack margin */
    }

    heap_start_ptr = (uint8_t *)start;
    heap_end_ptr   = (uint8_t *)end;
    total          = (uint32_t)(end - start);

    /* Carve a single free block spanning the entire heap. */
    if (total >= MALLOC_MIN_BLOCK_SIZE) {
        block_t *initial = (block_t *)heap_start_ptr;
        initial->hdr     = block_encode(total, 0); /* 0 = free */
        free_list_set_next(initial, NULL);
        free_list = initial;
    }

    heap_ready = 1;
}

/* ------------------------------------------------------------------ */
/*  Public APIs                                                       */
/* ------------------------------------------------------------------ */

void *malloc(uint32_t size)
{
    if (size == 0U) {
        return NULL;
    }

    const uint32_t primask = irq_save();

    heap_init();

    /* Total block size needed: header + aligned user request. */
    uint32_t needed = align_up(size) + MALLOC_HEADER_SIZE;
    if (needed < size || needed > MALLOC_SIZE_MASK) {
        /* align_up or addition overflowed - size is too large. */
        irq_restore(primask);
        return NULL;
    }
    if (needed < MALLOC_MIN_BLOCK_SIZE) {
        needed = MALLOC_MIN_BLOCK_SIZE;
    }

    /* First-fit: walk the free list.
     * prev trails cur so we can relink when cur is allocated. */
    // cppcheck-suppress constVariablePointer
    block_t *prev = NULL;
    block_t *cur  = free_list;

    while (cur != NULL) {
        if (!MALLOC_BLOCK_MAGIC_OK(cur)) {
            system_halt();
#if defined(MALLOC_HOST_TEST)
            irq_restore(primask);
            return NULL;
#endif
        }

        if (MALLOC_BLOCK_SIZE(cur) >= needed) {
            uint32_t remaining = MALLOC_BLOCK_SIZE(cur) - needed;

            if (remaining >= MALLOC_MIN_BLOCK_SIZE) {
                /*
                 * Split the free block at cur:
                 *
                 *   before:  [------------ free cur ------------]
                 *   after:   [## used cur ##][--- free split ---]
                 *            |<-- needed -->|<-- remaining ---->|
                 */
                block_t *split = (block_t *)((uint8_t *)cur + needed);
                split->hdr     = block_encode(remaining, 0);
                /* Hand free-list successor of cur to split; cur's
                   payload becomes user data. */
                free_list_set_next(split, free_list_get_next(cur));

                /* Update hdr of cur with the needed size. */
                cur->hdr = block_encode(needed, 1);

                /* split takes cur place in the free list. */
                if (prev == NULL) {
                    free_list = split;
                } else {
                    free_list_set_next(prev, split);
                }
            } else {
                /*
                 * cur fits, but leftover < MALLOC_MIN_BLOCK_SIZE so it cannot
                 * be a standalone free block. Give the whole cur to the
                 * caller:
                 *
                 *   before:  [-------- free cur --------]
                 *   after:   [######## used cur ########]
                 *
                 * Magic and size in hdr are already correct - only the
                 * used bit needs flipping.
                 */
                cur->hdr |= MALLOC_USED_FLAG;

                /* Unlink cur from the free list (prev -> cur's next). */
                if (prev == NULL) {
                    free_list = free_list_get_next(cur);
                } else {
                    free_list_set_next(prev, free_list_get_next(cur));
                }
            }

            irq_restore(primask);
            return data_from_block(cur);
        }

        /* cur too small - step to the next free block via its link. */
        prev = cur;
        cur  = free_list_get_next(cur);
    }

    /* No free block is large enough - out of memory. */
    irq_restore(primask);
    return NULL;
}

void free(void *ptr)
{
    if (ptr == NULL) {
        return;
    }

    const uint32_t primask = irq_save();

    if (!heap_ready) {
        irq_restore(primask);
        return;
    }

    block_t *b = block_from_data(ptr);

    /* Silently ignore pointers that don't belong to our heap. */
    if (!is_within_heap(b)) {
        irq_restore(primask);
        return;
    }

    /* Halt on corrupt header or double-free. */
    if (!MALLOC_BLOCK_MAGIC_OK(b) || !malloc_block_size_sane(b) ||
        MALLOC_BLOCK_FREE(b)) {
        system_halt();
#if defined(MALLOC_HOST_TEST)
        irq_restore(primask);
        return;
#endif
    }

    /* Clear the used flag (bit 0). Magic and size bits stay intact. */
    b->hdr &= ~MALLOC_USED_FLAG;
    coalesce(b);

    irq_restore(primask);
}

void *realloc(void *ptr, uint32_t size)
{
    if (ptr == NULL) {
        return malloc(size);
    }

    if (size == 0U) {
        free(ptr);
        return NULL;
    }

    const uint32_t primask = irq_save();

    if (!heap_ready) {
        irq_restore(primask);
        return NULL;
    }

    const block_t *b = block_from_data(ptr);

    /* Silently return NULL for pointers that don't belong to our heap. */
    if (!is_within_heap(b)) {
        irq_restore(primask);
        return NULL;
    }

    /* Halt on corrupt header or double-free. */
    if (!MALLOC_BLOCK_MAGIC_OK(b) || !malloc_block_size_sane(b) ||
        MALLOC_BLOCK_FREE(b)) {
        system_halt();
#if defined(MALLOC_HOST_TEST)
        irq_restore(primask);
        return NULL;
#endif
    }

    uint32_t aligned   = align_up(size);
    uint32_t data_size = MALLOC_BLOCK_SIZE(b) - MALLOC_HEADER_SIZE;

    if (aligned < size) {
        /* align_up overflowed - size is too large. */
        irq_restore(primask);
        return NULL;
    }

    /* Already fits. */
    if (aligned <= data_size) {
        irq_restore(primask);
        return ptr;
    }

    /*
     * Need a bigger block. Restore PRIMASK before calling malloc/free
     * - each of them does its own IRQ gate, and we want to keep the
     * critical section as short as possible.
     */
    irq_restore(primask);

    void *new_ptr = malloc(size);
    if (new_ptr == NULL) {
        return NULL;
    }

    memcpy(new_ptr, ptr, data_size);
    free(ptr);
    return new_ptr;
}

void *calloc(uint32_t nmemb, uint32_t size)
{
    uint32_t total;

    if (nmemb != 0U && size > (UINT32_MAX / nmemb)) {
        return NULL;
    }
    total = nmemb * size;

    void *ptr = malloc(total);
    if (ptr == NULL) {
        return NULL;
    }

    /* Zero the allocation. IRQs are already enabled (malloc drops its
       gate before returning), so memset runs without disabled IRQs. */
    memset(ptr, 0, total);
    return ptr;
}

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
