#include "malloc.h"
#include <stdint.h>

#include <interrupts.h>
#include <system.h>

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wanalyzer-malloc-leak"
#pragma GCC diagnostic ignored "-Wanalyzer-use-after-free"
#endif

#ifndef MALLOC_STACK_MARGIN
#define MALLOC_STACK_MARGIN 256U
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

#define HEADER_SIZE    4U
#define MIN_BLOCK_SIZE 8U   /* header + next-pointer slot */

typedef struct {
    uint32_t hdr;   /* packed word: magic | block-size | used-flag */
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
 *              when free, the first 4 bytes of payload hold the
 *              free-list "next" pointer:
 *
 *   free_list -> [free A] -> [free B] -> [free C] -> NULL
 */
#define SIZE_MASK    0x0000FFFEU   /* bits 15:1  - block size */
#define USED_FLAG    0x00000001U   /* bit 0      - used / free  */
#define HEAP_MAGIC   0xCAFEU       /* 16-bit signature */
#define MAGIC_MASK   0xFFFF0000U   /* bits 31:16 */
#define MAGIC_VALUE  0xCAFE0000U   /* HEAP_MAGIC in position */

/* Extract fields from packed hdr field. */
#define block_size(b)     ((b)->hdr & SIZE_MASK)
#define block_used(b)     ((b)->hdr & USED_FLAG)
#define block_free(b)     (!block_used(b))
#define block_magic_ok(b) (((b)->hdr & MAGIC_MASK) == MAGIC_VALUE)

/* Encode a new header value. */
static uint32_t block_encode(uint32_t size, int used)
{
    return MAGIC_VALUE
         | (size & SIZE_MASK)
         | (used ? USED_FLAG : 0U);
}

/* ------------------------------------------------------------------ */
/*  Heap state                                                        */
/* ------------------------------------------------------------------ */

static block_t *free_list;       /* sorted by address                        */
static uint8_t *heap_start_ptr;  /* first usable byte after static data      */
static uint8_t *heap_end_ptr;    /* one past last usable byte (stack margin) */
static int heap_ready;           /* set after first heap_init                */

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
    return (n + 3U) & ~3U;
}

/* Given a user pointer, recover the block header. */
static block_t *block_from_data(void *ptr)
{
    return (block_t *)((uint8_t *)ptr - HEADER_SIZE);
}

/* Given a block header, return the payload.
 * Used blocks: this is the pointer malloc returns to the caller.
 * Free blocks: the first 4 bytes here store the free-list "next" link. */
static void *data_from_block(const block_t *b)
{
    return (uint8_t *)b + HEADER_SIZE;
}

/*
 * Physical successor in the heap (may or may not be in the free list).
 * Used for coalescing: when a block is freed, we check whether the next
 * physical block is also free and merge them.
 */
static block_t *next_phys(const block_t *b)
{
    return (block_t *)((uint8_t *)b + block_size(b));
}

static int is_within_heap(const void *p)
{
    return (const uint8_t *)p >= heap_start_ptr
        && (const uint8_t *)p < heap_end_ptr;
}

/*
 * Called on magic mismatch. Halts immediately so a debugger can
 * inspect the crash-dump region (the corrupted block is still in RAM).
 */
static void heap_corruption(void)
{
    system_halt();
}

/*
 * Physical predecessor in the heap. Walks forward from heap_start;
 * protected by is_within_heap so a corrupted size field won't spin
 * forever.
 */
static block_t *prev_phys(block_t *b)
{
    block_t *prev = NULL;
    block_t *cur = (block_t *)heap_start_ptr;

    while ((uint8_t *)cur < (uint8_t *)b && is_within_heap(cur)) {
        if (!block_magic_ok(cur)) {
            heap_corruption();
        }
        prev = cur;
        cur = next_phys(cur);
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
    block_t *cur = free_list;

    while (cur != NULL && (uint8_t *)cur < (uint8_t *)b) {
        if (!block_magic_ok(cur)) {
            heap_corruption();
        }
        prev = cur;
        cur = *(block_t **)data_from_block(cur);  /* advance: follow next */
    }

    if (prev == NULL) {
        free_list = b;
    } else {
        *(block_t **)data_from_block(prev) = b;   /* prev -> b */
    }
    *(block_t **)data_from_block(b) = cur;        /* b -> old cur (or NULL) */
}

/* Remove block from the free list. */
// cppcheck-suppress constParameterPointer
static void free_list_remove(block_t *b)
{
    // cppcheck-suppress constVariablePointer
    block_t *prev = NULL;
    block_t *cur = free_list;

    while (cur != NULL && cur != b) {
        if (!block_magic_ok(cur)) {
            heap_corruption();
        }
        prev = cur;
        cur = *(block_t **)data_from_block(cur);  /* advance: follow next */
    }

    if (cur == NULL) {
        return;
    }

    /* Unlink b: prev (or free_list) skips straight to b's successor. */
    if (prev == NULL) {
        free_list = *(block_t **)data_from_block(b);
    } else {
        *(block_t **)data_from_block(prev) =
            *(block_t **)data_from_block(b);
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
    block_t *next = next_phys(b);

    /* Forward merge:
     *   before:  [## free b ##][## free next ##]
     *   after:   [####### free b (b+next) #######]
     */
    if (is_within_heap(next) && block_free(next)) {
        if (!block_magic_ok(next)) {
            heap_corruption();
        }
        free_list_remove(next);
        b->hdr += block_size(next); /* only updates header size. */
    }

    /* Backward merge:
     *   before:  [## free prev ##][## free b ##]
     *   after:   [###### free prev (prev+b) ######]
     */
    block_t *prev = prev_phys(b);
    if (prev != NULL && block_free(prev)) {
        free_list_remove(prev);
        prev->hdr += block_size(b);
        b = prev;  /* merged block is now at prev */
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
    if (end > start + MALLOC_STACK_MARGIN) {
        end -= MALLOC_STACK_MARGIN;
    } else {
        end = start;   /* RAM too small for both heap and stack margin */
    }

    heap_start_ptr = (uint8_t *)start;
    heap_end_ptr   = (uint8_t *)end;
    total          = (uint32_t)(end - start);

    /* Carve a single free block spanning the entire heap. */
    if (total >= MIN_BLOCK_SIZE) {
        block_t *initial = (block_t *)heap_start_ptr;
        initial->hdr = block_encode(total, 0);   /* 0 = free */
        *(block_t **)data_from_block(initial) = NULL;  /* free-list next */
        free_list = initial;
    }

    heap_ready = 1;
}

/* ------------------------------------------------------------------ */
/*  Public APIs                                                       */
/* ------------------------------------------------------------------ */

void *malloc(size_t size)
{
    if (size == 0U) {
        return NULL;
    }

    irq_disable();

    heap_init();

    /* Total block size needed: header + aligned user request. */
    uint32_t needed = align_up((uint32_t)size) + HEADER_SIZE;
    if (needed < (uint32_t)size) {
        /* align_up or addition overflowed - size is too large. */
        irq_enable();
        return NULL;
    }
    if (needed < MIN_BLOCK_SIZE) {
        needed = MIN_BLOCK_SIZE;
    }

    /* First-fit: walk the free list.
     * prev trails cur so we can relink when cur is allocated. */
    // cppcheck-suppress constVariablePointer
    block_t *prev = NULL;
    block_t *cur  = free_list;

    while (cur != NULL) {
        if (!block_magic_ok(cur)) {
            heap_corruption();
        }

        if (block_size(cur) >= needed) {
            uint32_t remaining = block_size(cur) - needed;

            if (remaining >= MIN_BLOCK_SIZE) {
                /*
                 * Split the free block at cur:
                 *
                 *   before:  [------------ free cur ------------]
                 *   after:   [## used cur ##][--- free split ---]
                 *            |<-- needed -->|<-- remaining ---->|
                 */
                block_t *split = (block_t *)((uint8_t *)cur + needed);
                split->hdr = block_encode(remaining, 0);
                /* Hand free-list successor of cur to split; cur's
                   payload becomes user data. */
                *(block_t **)data_from_block(split) =
                    *(block_t **)data_from_block(cur);

                /* Update hdr of cur with the needed size. */
                cur->hdr = block_encode(needed, 1);

                /* split takes cur place in the free list. */
                if (prev == NULL) {
                    free_list = split;
                } else {
                    *(block_t **)data_from_block(prev) = split;
                }
            } else {
                /*
                 * cur fits, but leftover < MIN_BLOCK_SIZE so it cannot
                 * be a standalone free block. Give the whole cur to the
                 * caller:
                 *
                 *   before:  [-------- free cur --------]
                 *   after:   [######## used cur ########]
                 *
                 * Magic and size in hdr are already correct - only the
                 * used bit needs flipping.
                 */
                cur->hdr |= USED_FLAG;

                /* Unlink cur from the free list (prev -> cur's next). */
                if (prev == NULL) {
                    free_list = *(block_t **)data_from_block(cur);
                } else {
                    *(block_t **)data_from_block(prev) =
                        *(block_t **)data_from_block(cur);
                }
            }

            irq_enable();
            return data_from_block(cur);
        }

        /* cur too small - step to the next free block via its link. */
        prev = cur;
        cur  = *(block_t **)data_from_block(cur);
    }

    /* No free block is large enough - out of memory. */
    irq_enable();
    return NULL;
}

void free(void *ptr)
{
    if (ptr == NULL) {
        return;
    }

    irq_disable();

    if (!heap_ready) {
        irq_enable();
        return;
    }

    block_t *b = block_from_data(ptr);

    /*
     * Silently ignore pointers that don't belong to our heap
     * and pointers already freed.
     */
    if (!is_within_heap(b) || block_free(b)) {
        irq_enable();
        return;
    }

    if (!block_magic_ok(b)) {
        heap_corruption();
    }

    /* Clear the used flag (bit 0). Magic and size bits stay intact. */
    b->hdr &= ~USED_FLAG;
    coalesce(b);

    irq_enable();
}

void *realloc(void *ptr, size_t size)
{
    if (ptr == NULL) {
        return malloc(size);
    }

    if (size == 0U) {
        free(ptr);
        return NULL;
    }

    irq_disable();

    if (!heap_ready) {
        irq_enable();
        return NULL;
    }

    const block_t *b = block_from_data(ptr);

    /*
     * Silently return NULL for pointers that don't belong to our heap
     * or were already freed.
     */
    if (!is_within_heap(b) || block_free(b)) {
        irq_enable();
        return NULL;
    }

    if (!block_magic_ok(b)) {
        heap_corruption();
    }

    uint32_t aligned   = align_up((uint32_t)size);
    uint32_t data_size = block_size(b) - HEADER_SIZE;

    if (aligned < (uint32_t)size) {
        /* align_up overflowed - size is too large. */
        irq_enable();
        return NULL;
    }

    /* Already fits. */
    if (aligned <= data_size) {
        irq_enable();
        return ptr;
    }

    /*
     * Need a bigger block. Re-enable IRQs before calling malloc/free
     * - each of them does its own IRQ gate, and we want to keep the
     * critical section as short as possible.
     */
    irq_enable();

    void *new_ptr = malloc(size);
    if (new_ptr == NULL) {
        return NULL;
    }

    memcpy(new_ptr, ptr, data_size);
    free(ptr);
    return new_ptr;
}

void *calloc(size_t nmemb, size_t size)
{
    /* Check for multiplication overflow. */
    size_t total;
    if (nmemb != 0U && size > (size_t)(-1) / nmemb) {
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
