#include "unity.h"

#include <stdint.h>
#include <string.h>

/*
 * Host tests for core/malloc.c.
 *
 * Host setup (mirrors crash_dump_test):
 *   - unit/stubs/{interrupts,system}.h shadow the firmware headers
 *   - MALLOC_HEAP_START / MALLOC_HEAP_END redirect onto host_ram[]
 *   - system_halt() records a call and returns
 *   - malloc_host_reset() clears allocator statics between cases
 *   - malloc.c renames malloc/free/realloc/calloc so this binary does
 *     not replace host libc / ASan (ELF global namespace on Linux CI)
 *
 * memcpy/memset come from host libc. Do not compile core/mem.c into
 * this binary: libc already provides those strong symbols (and this test
 * suite targets allocator logic).
 */

#define MALLOC_HOST_HEAP_USABLE 1024U
#define MALLOC_HOST_RAM_SIZE    (MALLOC_HOST_HEAP_USABLE + STACK_MARGIN)

static uint8_t host_ram[MALLOC_HOST_RAM_SIZE] __attribute__((aligned(8)));
static volatile int halt_count;

void system_halt(void)
{
    halt_count++;
}

void malloc_host_reset(void);

#define MALLOC_HEAP_START (host_ram)
#define MALLOC_HEAP_END   (host_ram + MALLOC_HOST_RAM_SIZE)

/* Darwin string.h turns memcpy/memset into macros; drop them so mem.h
   (pulled in by malloc.c) can declare the libc symbols. */
#undef memcpy
#undef memset

#include "interrupts.h"
#include "system.h"
#include "malloc.c"

void setUp(void)
{
    halt_count = 0;
    malloc_host_reset();
    memset(host_ram, 0xA5, sizeof(host_ram));
}

void tearDown(void) {}

void test_malloc_zero_returns_null(void)
{
    TEST_ASSERT_NULL(malloc(0));
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_free_null_is_safe(void)
{
    free(NULL);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_malloc_free_roundtrip(void)
{
    uint8_t *p = malloc(16);

    TEST_ASSERT_NOT_NULL(p);
    p[0]  = 0x11U;
    p[15] = 0x22U;
    free(p);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_split_allows_multiple_small_allocs(void)
{
    void *a = malloc(16);
    void *b = malloc(32);
    void *c = malloc(8);

    TEST_ASSERT_NOT_NULL(a);
    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_NOT_NULL(c);
    TEST_ASSERT_TRUE(a != b);
    TEST_ASSERT_TRUE(b != c);
    TEST_ASSERT_TRUE(a != c);

    free(a);
    free(b);
    free(c);
}

void test_coalesce_reclaims_large_block(void)
{
    void *a = malloc(64);
    void *b = malloc(64);
    void *c = malloc(64);

    TEST_ASSERT_NOT_NULL(a);
    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_NOT_NULL(c);

    free(a);
    free(c);
    free(b);

    /* After coalescing the three 64-byte payloads (+ headers), a ~200-byte
       request must succeed from the single merged free block. */
    void *big = malloc(200);
    TEST_ASSERT_NOT_NULL(big);
    free(big);
}

void test_no_split_keeps_whole_block(void)
{
    /* Force leftover < MALLOC_MIN_BLOCK_SIZE so malloc takes the whole free block
       instead of splitting. */
    void *p = malloc(MALLOC_HOST_HEAP_USABLE - MALLOC_HEADER_SIZE -
                     (MALLOC_MIN_BLOCK_SIZE - MALLOC_ALIGN));
    void *q;

    TEST_ASSERT_NOT_NULL(p);
    q = malloc(1);
    TEST_ASSERT_NULL(q);
    free(p);
    TEST_ASSERT_NOT_NULL(malloc(16));
}

void test_free_outside_heap_is_silent(void)
{
    uint8_t outsider;

    (void)malloc(8); /* ensure heap_ready */
    free(&outsider);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_realloc_outside_heap_returns_null(void)
{
    uint8_t outsider;

    (void)malloc(8);
    TEST_ASSERT_NULL(realloc(&outsider, 16));
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_realloc_corrupted_magic_halts(void)
{
    uint8_t *p = malloc(16);
    block_t *b;

    TEST_ASSERT_NOT_NULL(p);
    b      = block_from_data(p);
    b->hdr = (b->hdr & ~MALLOC_MAGIC_MASK) | 0xDEAD0000U;

    TEST_ASSERT_NULL(realloc(p, 64));
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_calloc_zeros_memory(void)
{
    uint8_t *p = calloc(1U, 32U);
    size_t i;

    TEST_ASSERT_NOT_NULL(p);
    for (i = 0U; i < 32U; i++) {
        TEST_ASSERT_EQUAL_UINT8(0U, p[i]);
    }
    free(p);
}

void test_calloc_overflow_returns_null(void)
{
    TEST_ASSERT_NULL(calloc((UINT32_MAX / 2U) + 1U, 4U));
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_realloc_null_acts_like_malloc(void)
{
    void *p = realloc(NULL, 24);

    TEST_ASSERT_NOT_NULL(p);
    free(p);
}

void test_realloc_zero_frees(void)
{
    void *p = malloc(16);

    TEST_ASSERT_NOT_NULL(p);
    TEST_ASSERT_NULL(realloc(p, 0));
}

void test_realloc_grow_preserves_bytes(void)
{
    uint8_t *p = malloc(8);
    uint8_t *q;
    size_t i;

    TEST_ASSERT_NOT_NULL(p);
    for (i = 0U; i < 8U; i++) {
        p[i] = (uint8_t)(0x30U + i);
    }

    q = realloc(p, 64);
    TEST_ASSERT_NOT_NULL(q);
    for (i = 0U; i < 8U; i++) {
        TEST_ASSERT_EQUAL_UINT8((uint8_t)(0x30U + i), q[i]);
    }
    free(q);
}

void test_realloc_shrink_returns_same_pointer(void)
{
    void *p = malloc(64);
    void *q;

    TEST_ASSERT_NOT_NULL(p);
    q = realloc(p, 8);
    TEST_ASSERT_EQUAL_PTR(p, q);
    free(q);
}

void test_malloc_overflow_returns_null(void)
{
    TEST_ASSERT_NULL(malloc(UINT32_MAX));
    TEST_ASSERT_NULL(malloc(UINT32_MAX - 1U));
    TEST_ASSERT_NULL(malloc(UINT32_MAX - 3U));
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_realloc_overflow_returns_null_not_old_ptr(void)
{
    void *p = malloc(16);
    void *q;

    TEST_ASSERT_NOT_NULL(p);
    q = realloc(p, UINT32_MAX);
    TEST_ASSERT_NULL(q);
    /* Original block must remain valid for the caller to free. */
    free(p);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
}

void test_oom_returns_null(void)
{
    void *blocks[128];
    size_t n = 0U;
    size_t i;

    while (n < (sizeof(blocks) / sizeof(blocks[0]))) {
        void *p = malloc(32);
        if (p == NULL) {
            break;
        }
        blocks[n++] = p;
    }

    TEST_ASSERT_TRUE(n > 0U);
    TEST_ASSERT_NULL(malloc(32));

    for (i = 0U; i < n; i++) {
        free(blocks[i]);
    }
}

void test_double_free_halts(void)
{
    void *p = malloc(16);

    TEST_ASSERT_NOT_NULL(p);
    free(p);
    TEST_ASSERT_EQUAL_INT(0, halt_count);
    free(p);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_realloc_already_freed_halts(void)
{
    void *p = malloc(16);

    TEST_ASSERT_NOT_NULL(p);
    free(p);
    TEST_ASSERT_NULL(realloc(p, 32));
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_corrupted_magic_halts(void)
{
    uint8_t *p = malloc(16);
    block_t *b;

    TEST_ASSERT_NOT_NULL(p);
    b      = block_from_data(p);
    b->hdr = (b->hdr & ~MALLOC_MAGIC_MASK) | 0xDEAD0000U;

    free(p);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

void test_corrupted_size_halts(void)
{
    uint8_t *p = malloc(16);
    block_t *b;

    TEST_ASSERT_NOT_NULL(p);
    b = block_from_data(p);
    /* Zero the size field; keep magic and used bit so magic check passes. */
    b->hdr = (b->hdr & ~MALLOC_SIZE_MASK) | MALLOC_USED_FLAG;

    free(p);
    TEST_ASSERT_EQUAL_INT(1, halt_count);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_malloc_zero_returns_null);
    RUN_TEST(test_free_null_is_safe);
    RUN_TEST(test_malloc_free_roundtrip);
    RUN_TEST(test_split_allows_multiple_small_allocs);
    RUN_TEST(test_coalesce_reclaims_large_block);
    RUN_TEST(test_no_split_keeps_whole_block);
    RUN_TEST(test_free_outside_heap_is_silent);
    RUN_TEST(test_realloc_outside_heap_returns_null);
    RUN_TEST(test_realloc_corrupted_magic_halts);
    RUN_TEST(test_calloc_zeros_memory);
    RUN_TEST(test_calloc_overflow_returns_null);
    RUN_TEST(test_realloc_null_acts_like_malloc);
    RUN_TEST(test_realloc_zero_frees);
    RUN_TEST(test_realloc_grow_preserves_bytes);
    RUN_TEST(test_realloc_shrink_returns_same_pointer);
    RUN_TEST(test_malloc_overflow_returns_null);
    RUN_TEST(test_realloc_overflow_returns_null_not_old_ptr);
    RUN_TEST(test_oom_returns_null);
    RUN_TEST(test_double_free_halts);
    RUN_TEST(test_realloc_already_freed_halts);
    RUN_TEST(test_corrupted_magic_halts);
    RUN_TEST(test_corrupted_size_halts);
    return UNITY_END();
}
