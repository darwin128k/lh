#include <stdlib.h>
#include <string.h>

#include <lh/config.h>
#include <lh/core/attribute/unused.h>
#include <lh/core/cast/const.h>
#include <lh/core/memory/allocator.h>
#include <lh/core/memory/allocator/initializer.h>
#include <lh/core/size/limits.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

static lh_usize_t g_test_alloc_last_size = 0;
static int g_test_alloc_calls = 0;
static int g_test_dealloc_calls = 0;

LH_COMPILER_EXTERN_C_BEGIN

lh_ptr
test_alloc_malloc(lh_self_ptr self, lh_usize_t size)
{
    LH_ATTRIBUTE_UNUSED(self);
    ++g_test_alloc_calls;
    g_test_alloc_last_size = size;
    return lh_cast_static(lh_ptr, malloc(lh_cast_static(size_t, size)));
}

lh_void
test_dealloc_free(lh_self_ptr self, lh_ptr ptr)
{
    LH_ATTRIBUTE_UNUSED(self);
    ++g_test_dealloc_calls;
    free(ptr);
}

lh_void
test_dealloc_alt(lh_self_ptr self, lh_ptr ptr)
{
    LH_ATTRIBUTE_UNUSED(self);
    free(ptr);
}

lh_ptr
test_alloc_other(lh_self_ptr self, lh_usize_t size)
{
    LH_ATTRIBUTE_UNUSED(self);
    LH_ATTRIBUTE_UNUSED(size);
    return lh_cast_static(lh_ptr, malloc(1));
}

lh_ptr
test_alloc_always_null(lh_self_ptr self, lh_usize_t size)
{
    LH_ATTRIBUTE_UNUSED(self);
    LH_ATTRIBUTE_UNUSED(size);
    return lh_null;
}

static int g_test_realloc_calls = 0;

lh_ptr
test_realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size, lh_usize_t size)
{
    LH_ATTRIBUTE_UNUSED(self);
    LH_ATTRIBUTE_UNUSED(old_size);
    ++g_test_realloc_calls;
    return realloc(ptr, lh_cast_static(size_t, size));
}

lh_ptr
test_realloc_always_null(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size, lh_usize_t size)
{
    LH_ATTRIBUTE_UNUSED(self);
    LH_ATTRIBUTE_UNUSED(old_size);
    LH_ATTRIBUTE_UNUSED(ptr);
    LH_ATTRIBUTE_UNUSED(size);
    return lh_null;
}

/* A stateful allocator: everything it does is recorded in its context. */
struct test_counting_heap
{
    int allocs;
    int deallocs;
    int reallocs;
    lh_usize_t last_old_size;
    lh_usize_t last_new_size;
};

typedef struct test_counting_heap test_counting_heap_t;

lh_ptr
test_heap_alloc(lh_self_ptr self, lh_usize_t size)
{
    ++lh_cast_static(test_counting_heap_t *, self)->allocs;
    return malloc(lh_cast_static(size_t, size));
}

lh_void
test_heap_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    ++lh_cast_static(test_counting_heap_t *, self)->deallocs;
    free(ptr);
}

lh_ptr
test_heap_realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size, lh_usize_t new_size)
{
    test_counting_heap_t *heap = lh_cast_static(test_counting_heap_t *, self);
    ++heap->reallocs;
    heap->last_old_size = old_size;
    heap->last_new_size = new_size;
    return realloc(ptr, lh_cast_static(size_t, new_size));
}

LH_COMPILER_EXTERN_C_END

lh_void
memory_allocator_context_reaches_every_callback(lh_test_t *test)
{
    test_counting_heap_t heap = {0};
    lh_memory_allocator_t a = lh_memory_allocator_empty_initializer();
    lh_memory_allocator_set(&a, test_heap_alloc, test_heap_dealloc);
    lh_memory_allocator_set_realloc_cb(&a, test_heap_realloc);
    lh_memory_allocator_set_context(&a, &heap);
    lh_test_check_eq(test, lh_memory_allocator_get_context(&a), (lh_ptr)&heap);

    lh_ptr p = lh_memory_allocator_alloc(&a, 16);
    lh_test_require_ne(test, p, lh_null);
    p = lh_memory_allocator_realloc(&a, p, 16, 64);
    lh_test_require_ne(test, p, lh_null);
    lh_memory_allocator_dealloc(&a, p);

    lh_test_check_eq(test, heap.allocs, 1);
    lh_test_check_eq(test, heap.reallocs, 1);
    lh_test_check_eq(test, heap.deallocs, 1);
    lh_test_check_eq(test, heap.last_old_size, 16u); // realloc learns the block's current size
    lh_test_check_eq(test, heap.last_new_size, 64u);
}

lh_void
memory_allocator_context_two_allocators_keep_separate_state(lh_test_t *test)
{
    test_counting_heap_t first = {0};
    test_counting_heap_t second = {0};
    lh_memory_allocator_t a = lh_memory_allocator_initializer_with_context(
        test_heap_alloc, test_heap_dealloc, lh_null, &first);
    lh_memory_allocator_t b = lh_memory_allocator_initializer_with_context(
        test_heap_alloc, test_heap_dealloc, lh_null, &second);

    lh_memory_allocator_dealloc(&a, lh_memory_allocator_alloc(&a, 8));
    lh_memory_allocator_dealloc(&a, lh_memory_allocator_alloc(&a, 8));
    lh_memory_allocator_dealloc(&b, lh_memory_allocator_alloc(&b, 8));

    lh_test_check_eq(test, first.allocs, 2);
    lh_test_check_eq(test, first.deallocs, 2);
    lh_test_check_eq(test, second.allocs, 1);
    lh_test_check_eq(test, second.deallocs, 1);
}

lh_void
memory_allocator_context_assign_copies_it_init_and_deinit_clear_it(lh_test_t *test)
{
    test_counting_heap_t heap = {0};
    lh_memory_allocator_t a = lh_memory_allocator_initializer_with_context(
        test_heap_alloc, test_heap_dealloc, lh_null, &heap);
    lh_memory_allocator_t b = lh_memory_allocator_empty_initializer();
    lh_test_check_eq(test, lh_memory_allocator_get_context(&b), lh_null);

    lh_memory_allocator_assign(&b, &a);
    lh_test_check_eq(test, lh_memory_allocator_get_context(&b), (lh_ptr)&heap);

    lh_memory_allocator_init(&b, test_heap_alloc, test_heap_dealloc);
    lh_test_check_eq(test, lh_memory_allocator_get_context(&b), lh_null);

    lh_memory_allocator_deinit(&a);
    lh_test_check_eq(test, lh_memory_allocator_get_context(&a), lh_null);
}

lh_void
memory_allocator_set_alloc_cb_keeps_dealloc(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer(test_alloc_malloc, test_dealloc_free);
    lh_memory_allocator_set_alloc_cb(&a, test_alloc_other);
    lh_test_check_eq(test, lh_memory_allocator_get_alloc_cb(&a), test_alloc_other);
    lh_test_check_eq(test, lh_memory_allocator_get_dealloc_cb(&a), test_dealloc_free);
}

lh_void
memory_allocator_set_dealloc_cb_keeps_alloc(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer(test_alloc_malloc, test_dealloc_free);
    lh_memory_allocator_set_dealloc_cb(&a, test_dealloc_alt);
    lh_test_check_eq(test, lh_memory_allocator_get_alloc_cb(&a), test_alloc_malloc);
    lh_test_check_eq(test, lh_memory_allocator_get_dealloc_cb(&a), test_dealloc_alt);
}

lh_void
memory_allocator_getters_return_stored_callbacks(lh_test_t *test)
{
    const lh_memory_allocator_t a =
        lh_memory_allocator_initializer(test_alloc_malloc, test_dealloc_free);
    lh_test_check_eq(test, lh_memory_allocator_get_alloc_cb(&a), test_alloc_malloc);
    lh_test_check_eq(test, lh_memory_allocator_get_dealloc_cb(&a), test_dealloc_free);
}

lh_void
memory_allocator_init_matches_set(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_empty_initializer();
    lh_memory_allocator_t b = lh_memory_allocator_empty_initializer();
    lh_memory_allocator_init(&a, test_alloc_malloc, test_dealloc_free);
    lh_memory_allocator_set(&b, test_alloc_malloc, test_dealloc_free);
    lh_test_check_eq(test, lh_memory_allocator_get_alloc_cb(&a),
                     lh_memory_allocator_get_alloc_cb(&b));
    lh_test_check_eq(test, lh_memory_allocator_get_dealloc_cb(&a),
                     lh_memory_allocator_get_dealloc_cb(&b));
}

lh_void
memory_allocator_deinit_clears_callbacks(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer(test_alloc_malloc, test_dealloc_free);
    lh_memory_allocator_deinit(&a);
    lh_test_check_eq(test, lh_memory_allocator_get_alloc_cb(&a), lh_null);
    lh_test_check_eq(test, lh_memory_allocator_get_dealloc_cb(&a), lh_null);
}

lh_void
memory_allocator_alloc_dealloc_roundtrip_with_malloc_free(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_empty_initializer();
    g_test_alloc_calls = 0;
    g_test_dealloc_calls = 0;
    lh_memory_allocator_set(&a, test_alloc_malloc, test_dealloc_free);

    lh_ptr p = lh_memory_allocator_alloc(&a, 32);
    lh_test_require_ne(test, p, lh_null);
    lh_test_check_eq(test, g_test_alloc_calls, 1);
    lh_test_check_eq(test, g_test_alloc_last_size, 32u);

#if (LH_LIBRARY_OPTION_MEMORY_ALLOCATOR_INIT_ALLOCATED == LH_LIBRARY_OPTION_ON)
    unsigned char *bytes = lh_cast_static(unsigned char *, p);
    for (lh_usize_t i = 0; i < 32; ++i)
    {
        lh_test_check_eq(test, bytes[i], 0u);
    }
#endif

    memset(p, 0xAB, 32);
    lh_memory_allocator_dealloc(&a, p);
    lh_test_check_eq(test, g_test_dealloc_calls, 1);
}

lh_void
memory_allocator_dealloc_null_pointer_noop(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer(test_alloc_malloc, test_dealloc_free);
    g_test_dealloc_calls = 0;
    lh_memory_allocator_dealloc(&a, lh_null);
    lh_test_check_eq(test, g_test_dealloc_calls, 0);
}

lh_void
memory_allocator_realloc_same_size_returns_same_pointer(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_empty_initializer();
    lh_memory_allocator_set(&a, test_alloc_malloc, test_dealloc_free);
    lh_ptr p = lh_memory_allocator_alloc(&a, 16);
    lh_test_require_ne(test, p, lh_null);
    lh_ptr q = lh_memory_allocator_realloc(&a, p, 16, 16);
    lh_test_check_eq(test, q, p);
    lh_memory_allocator_dealloc(&a, p);
}

lh_void
memory_allocator_realloc_null_old_pointer_allocates(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_empty_initializer();
    lh_memory_allocator_set(&a, test_alloc_malloc, test_dealloc_free);
    lh_ptr p = lh_memory_allocator_realloc(&a, lh_null, 0, 24);
    lh_test_require_ne(test, p, lh_null);
    lh_memory_allocator_dealloc(&a, p);
}

lh_void
memory_allocator_realloc_zero_new_size_frees_and_returns_null(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_empty_initializer();
    g_test_dealloc_calls = 0;
    lh_memory_allocator_set(&a, test_alloc_malloc, test_dealloc_free);
    lh_ptr p = lh_memory_allocator_alloc(&a, 8);
    lh_test_require_ne(test, p, lh_null);
    lh_ptr r = lh_memory_allocator_realloc(&a, p, 8, 0);
    lh_test_check_eq(test, r, lh_null);
    lh_test_check_eq(test, g_test_dealloc_calls, 1);
}

lh_void
memory_allocator_realloc_grows_and_copies_prefix(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_empty_initializer();
    lh_memory_allocator_set(&a, test_alloc_malloc, test_dealloc_free);
    lh_ptr p = lh_memory_allocator_alloc(&a, 4);
    lh_test_require_ne(test, p, lh_null);
    unsigned char *b = lh_cast_static(unsigned char *, p);
    b[0] = 1;
    b[1] = 2;
    b[2] = 3;
    b[3] = 4;

    lh_ptr q = lh_memory_allocator_realloc(&a, p, 4, 8);
    lh_test_require_ne(test, q, lh_null);
    unsigned char *b2 = lh_cast_static(unsigned char *, q);
    lh_test_check_eq(test, b2[0], 1u);
    lh_test_check_eq(test, b2[1], 2u);
    lh_test_check_eq(test, b2[2], 3u);
    lh_test_check_eq(test, b2[3], 4u);

    lh_memory_allocator_dealloc(&a, q);
}

lh_void
memory_allocator_realloc_cb_two_arg_initializer_has_none(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer(test_alloc_malloc, test_dealloc_free);
    lh_test_check_eq(test, lh_memory_allocator_get_realloc_cb(&a), lh_null);
}

lh_void
memory_allocator_realloc_cb_initializer_with_realloc_stores_it(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer_with_realloc(
        test_alloc_malloc, test_dealloc_free, test_realloc);
    lh_test_check_eq(test, lh_memory_allocator_get_alloc_cb(&a), test_alloc_malloc);
    lh_test_check_eq(test, lh_memory_allocator_get_dealloc_cb(&a), test_dealloc_free);
    lh_test_check_eq(test, lh_memory_allocator_get_realloc_cb(&a), test_realloc);
}

lh_void
memory_allocator_realloc_cb_set_and_get(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer(test_alloc_malloc, test_dealloc_free);
    lh_memory_allocator_set_realloc_cb(&a, test_realloc);
    lh_test_check_eq(test, lh_memory_allocator_get_realloc_cb(&a), test_realloc);
    lh_memory_allocator_set_realloc_cb(&a, lh_null);
    lh_test_check_eq(test, lh_memory_allocator_get_realloc_cb(&a), lh_null);
}

lh_void
memory_allocator_realloc_cb_changing_alloc_or_dealloc_drops_it(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer_with_realloc(
        test_alloc_malloc, test_dealloc_free, test_realloc);
    lh_memory_allocator_set_alloc_cb(&a, test_alloc_other);
    lh_test_check_eq(test, lh_memory_allocator_get_realloc_cb(&a), lh_null);

    lh_memory_allocator_set_realloc_cb(&a, test_realloc);
    lh_memory_allocator_set_dealloc_cb(&a, test_dealloc_alt);
    lh_test_check_eq(test, lh_memory_allocator_get_realloc_cb(&a), lh_null);

    lh_memory_allocator_set_realloc_cb(&a, test_realloc);
    lh_memory_allocator_set(&a, test_alloc_malloc, test_dealloc_free);
    lh_test_check_eq(test, lh_memory_allocator_get_realloc_cb(&a), lh_null);
}

lh_void
memory_allocator_realloc_cb_assign_copies_it(lh_test_t *test)
{
    lh_memory_allocator_t src = lh_memory_allocator_initializer_with_realloc(
        test_alloc_malloc, test_dealloc_free, test_realloc);
    lh_memory_allocator_t dst = lh_memory_allocator_empty_initializer();
    lh_memory_allocator_assign(&dst, &src);
    lh_test_check_eq(test, lh_memory_allocator_get_realloc_cb(&dst), test_realloc);
}

lh_void
memory_allocator_realloc_cb_deinit_clears_it(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer_with_realloc(
        test_alloc_malloc, test_dealloc_free, test_realloc);
    lh_memory_allocator_deinit(&a);
    lh_test_check_eq(test, lh_memory_allocator_get_realloc_cb(&a), lh_null);
}

lh_void
memory_allocator_realloc_uses_native_realloc_when_set(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer_with_realloc(
        test_alloc_malloc, test_dealloc_free, test_realloc);
    lh_ptr p = lh_memory_allocator_alloc(&a, 4);
    lh_test_require_ne(test, p, lh_null);
    memcpy(p, "abcd", 4);

    g_test_alloc_calls = 0;
    g_test_dealloc_calls = 0;
    g_test_realloc_calls = 0;
    lh_ptr q = lh_memory_allocator_realloc(&a, p, 4, 64);
    lh_test_require_ne(test, q, lh_null);
    lh_test_check_eq(test, g_test_realloc_calls, 1);
    lh_test_check_eq(test, g_test_alloc_calls, 0);
    lh_test_check_eq(test, g_test_dealloc_calls, 0);
    lh_test_check_eq(test, memcmp(q, "abcd", 4), 0);

    lh_memory_allocator_dealloc(&a, q);
}

lh_void
memory_allocator_realloc_falls_back_without_native_realloc(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer(test_alloc_malloc, test_dealloc_free);
    lh_ptr p = lh_memory_allocator_alloc(&a, 4);
    lh_test_require_ne(test, p, lh_null);
    memcpy(p, "abcd", 4);

    g_test_alloc_calls = 0;
    g_test_dealloc_calls = 0;
    lh_ptr q = lh_memory_allocator_realloc(&a, p, 4, 64);
    lh_test_require_ne(test, q, lh_null);
    lh_test_check_eq(test, g_test_alloc_calls, 1);
    lh_test_check_eq(test, g_test_dealloc_calls, 1);
    lh_test_check_eq(test, memcmp(q, "abcd", 4), 0);

    lh_memory_allocator_dealloc(&a, q);
}

#if (LH_LIBRARY_OPTION_MEMORY_ALLOCATOR_INIT_ALLOCATED == LH_LIBRARY_OPTION_ON)
lh_void
memory_allocator_realloc_native_growth_zeroes_new_tail(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer_with_realloc(
        test_alloc_malloc, test_dealloc_free, test_realloc);
    lh_ptr p = lh_memory_allocator_alloc(&a, 4);
    lh_test_require_ne(test, p, lh_null);
    memset(p, 0x5A, 4);

    lh_ptr q = lh_memory_allocator_realloc(&a, p, 4, 256);
    lh_test_require_ne(test, q, lh_null);
    unsigned char *b = lh_cast_static(unsigned char *, q);
    for (int i = 0; i < 4; ++i)
    {
        lh_test_check_eq(test, b[i], 0x5Au);
    }
    for (int i = 4; i < 256; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, b[i], 0u);
    }

    lh_memory_allocator_dealloc(&a, q);
}
#endif

lh_void
memory_allocator_death_set_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(
        test, lh_memory_allocator_set(lh_null, test_alloc_malloc, test_dealloc_free));
}

lh_void
memory_allocator_death_get_alloc_cb_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, (lh_void)lh_memory_allocator_get_alloc_cb(lh_null));
}

/* Allocator failures are lh_runtime_check_* — they die in every build. */

lh_void
memory_allocator_death_alloc_uninitialized_callback(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_empty_initializer();
    lh_test_check_death(test, lh_memory_allocator_alloc(&a, 1));
}

lh_void
memory_allocator_death_alloc_callback_returns_null(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_empty_initializer();
    lh_memory_allocator_set(&a, test_alloc_always_null, test_dealloc_free);
    lh_test_check_death(test, lh_memory_allocator_alloc(&a, 8));
}

lh_void
memory_allocator_death_dealloc_without_callback(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_empty_initializer();
    int x = 0;
    lh_test_check_death(test, lh_memory_allocator_dealloc(&a, lh_cast_static(lh_ptr, &x)));
}

lh_void
memory_allocator_death_native_realloc_returns_null(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer_with_realloc(
        test_alloc_malloc, test_dealloc_free, test_realloc_always_null);
    lh_ptr p = lh_memory_allocator_alloc(&a, 4);
    lh_test_check_death(test, (lh_void)lh_memory_allocator_realloc(&a, p, 4, 8));
    lh_memory_allocator_dealloc(&a, p);
}

lh_void
memory_allocator_death_alloc_zero_overflow(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_initializer(test_alloc_malloc, test_dealloc_free);
    lh_test_check_death(test, (lh_void)lh_memory_allocator_alloc_zero(&a, LH_USIZE_T_MAX, 2));
}

lh_void
memory_allocator_death_realloc_zero_size_without_dealloc_callback(lh_test_t *test)
{
    lh_memory_allocator_t a = lh_memory_allocator_empty_initializer();
    int x = 0;
    lh_test_check_death(test, (lh_void)lh_memory_allocator_realloc(&a, &x, sizeof x, 0));
}

lh_void
memory_allocator_try_failures_preserve_the_original_block(lh_test_t *test)
{
    lh_memory_allocator_t allocator;
    lh_memory_allocator_init(&allocator, test_alloc_always_null, test_dealloc_free);
    lh_test_check_eq(test, lh_memory_allocator_try_alloc(&allocator, 8U), lh_null);
    lh_memory_allocator_set_alloc_cb(&allocator, test_alloc_malloc);
    lh_ptr block = lh_memory_allocator_try_alloc(&allocator, 8U);
    lh_test_require_ne(test, block, lh_null);
    memcpy(block, "keep", 5U);
    lh_memory_allocator_set_realloc_cb(&allocator, test_realloc_always_null);
    lh_test_check_eq(test, lh_memory_allocator_try_realloc(&allocator, block, 8U, 16U), lh_null);
    lh_test_check_text_eq(test, lh_cast_static(const char *, block), "keep");
    /* Clearing native realloc exercises the alloc/copy/free fallback on failure. */
    lh_memory_allocator_set_alloc_cb(&allocator, test_alloc_always_null);
    lh_test_check_eq(test, lh_memory_allocator_try_realloc(&allocator, block, 8U, 16U), lh_null);
    lh_test_check_text_eq(test, lh_cast_static(const char *, block), "keep");
    lh_memory_allocator_dealloc(&allocator, block);
}

lh_void
memory_allocator_try_fallback_resizes_and_zero_size_releases(lh_test_t *test)
{
    lh_memory_allocator_t allocator;
    lh_memory_allocator_init(&allocator, test_alloc_malloc, test_dealloc_free);
    lh_ptr block = lh_memory_allocator_try_realloc(&allocator, lh_null, 0U, 8U);
    lh_test_require_ne(test, block, lh_null);
    memcpy(block, "keep", 5U);
    lh_ptr grown = lh_memory_allocator_try_realloc(&allocator, block, 8U, 16U);
    lh_test_require_ne(test, grown, lh_null);
    lh_test_check_text_eq(test, lh_cast_static(const char *, grown), "keep");
    lh_test_check_eq(test, lh_memory_allocator_try_realloc(&allocator, grown, 16U, 16U), grown);
    lh_test_check_eq(test, lh_memory_allocator_try_realloc(&allocator, grown, 16U, 0U), lh_null);
}

lh_void
memory_allocator_try_alloc_zero_zeroes_and_rejects_overflow(lh_test_t *test)
{
    lh_memory_allocator_t allocator;
    lh_memory_allocator_init(&allocator, test_alloc_malloc, test_dealloc_free);
    lh_test_check_eq(test, lh_memory_allocator_try_alloc_zero(&allocator, LH_USIZE_T_MAX, 2U),
                     lh_null);
    const lh_byte_t *block =
        lh_cast_static(const lh_byte_t *, lh_memory_allocator_try_alloc_zero(&allocator, 4U, 3U));
    lh_test_require_ne(test, block, lh_null);
    lh_test_check_eq(test, g_test_alloc_last_size, 12U);
    for (lh_usize_t i = 0; i < 12U; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, block[i], 0U);
    }
    lh_memory_allocator_dealloc(&allocator, lh_cast_const(lh_byte_t *, block));
}

lh_void
memory_allocator_try_dealloc_reports_a_missing_callback(lh_test_t *test)
{
    lh_memory_allocator_t allocator = lh_memory_allocator_empty_initializer();
    int x = 0;
    lh_test_check(test, lh_memory_allocator_try_dealloc(&allocator, lh_null));
    lh_test_check(test, !lh_memory_allocator_try_dealloc(&allocator, &x));
    /* Without a release callback the fallback cannot hand the old block back. */
    lh_memory_allocator_set_alloc_cb(&allocator, test_alloc_malloc);
    const int before = g_test_alloc_calls;
    lh_test_check_eq(test, lh_memory_allocator_try_move(&allocator, &x, sizeof x, 2U * sizeof x),
                     lh_null);
    lh_test_check_eq(test, g_test_alloc_calls, before);
}

lh_void
memory_allocator_try_resize_needs_a_native_callback(lh_test_t *test)
{
    lh_memory_allocator_t allocator;
    lh_memory_allocator_init(&allocator, test_alloc_malloc, test_dealloc_free);
    lh_ptr block = lh_memory_allocator_alloc(&allocator, 4U);
    lh_test_check_eq(test, lh_memory_allocator_try_resize(&allocator, block, 4U, 8U), lh_null);
    lh_memory_allocator_set_realloc_cb(&allocator, test_realloc);
    const int before = g_test_realloc_calls;
    block = lh_memory_allocator_try_resize(&allocator, block, 4U, 8U);
    lh_test_require_ne(test, block, lh_null);
    lh_test_check_eq(test, g_test_realloc_calls, before + 1);
    lh_memory_allocator_dealloc(&allocator, block);
}

lh_void
memory_allocator_realloc_needs_alloc_follows_the_resize_path(lh_test_t *test)
{
    lh_memory_allocator_t allocator;
    lh_memory_allocator_init(&allocator, test_alloc_malloc, test_dealloc_free);
    int x = 0;
    lh_test_check(test, !lh_memory_allocator_realloc_needs_alloc(&allocator, &x, 4U, 0U));
    lh_test_check(test, lh_memory_allocator_realloc_needs_alloc(&allocator, lh_null, 0U, 4U));
    lh_test_check(test, !lh_memory_allocator_realloc_needs_alloc(&allocator, &x, 4U, 4U));
    lh_test_check(test, lh_memory_allocator_realloc_needs_alloc(&allocator, &x, 4U, 8U));
    lh_memory_allocator_set_realloc_cb(&allocator, test_realloc);
    lh_test_check(test, !lh_memory_allocator_realloc_needs_alloc(&allocator, &x, 4U, 8U));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_allocator_context, reaches_every_callback),
    lh_test_entry_of(memory_allocator_context, two_allocators_keep_separate_state),
    lh_test_entry_of(memory_allocator_context, assign_copies_it_init_and_deinit_clear_it),
    lh_test_entry_of(memory_allocator_set_alloc_cb, keeps_dealloc),
    lh_test_entry_of(memory_allocator_set_dealloc_cb, keeps_alloc),
    lh_test_entry_of(memory_allocator_getters, return_stored_callbacks),
    lh_test_entry_of(memory_allocator_init, matches_set),
    lh_test_entry_of(memory_allocator_deinit, clears_callbacks),
    lh_test_entry_of(memory_allocator_alloc_dealloc, roundtrip_with_malloc_free),
    lh_test_entry_of(memory_allocator_dealloc, null_pointer_noop),
    lh_test_entry_of(memory_allocator_realloc, same_size_returns_same_pointer),
    lh_test_entry_of(memory_allocator_realloc, null_old_pointer_allocates),
    lh_test_entry_of(memory_allocator_realloc, zero_new_size_frees_and_returns_null),
    lh_test_entry_of(memory_allocator_realloc, grows_and_copies_prefix),
    lh_test_entry_of(memory_allocator_realloc_cb, two_arg_initializer_has_none),
    lh_test_entry_of(memory_allocator_realloc_cb, initializer_with_realloc_stores_it),
    lh_test_entry_of(memory_allocator_realloc_cb, set_and_get),
    lh_test_entry_of(memory_allocator_realloc_cb, changing_alloc_or_dealloc_drops_it),
    lh_test_entry_of(memory_allocator_realloc_cb, assign_copies_it),
    lh_test_entry_of(memory_allocator_realloc_cb, deinit_clears_it),
    lh_test_entry_of(memory_allocator_realloc, uses_native_realloc_when_set),
    lh_test_entry_of(memory_allocator_realloc, falls_back_without_native_realloc),
#if (LH_LIBRARY_OPTION_MEMORY_ALLOCATOR_INIT_ALLOCATED == LH_LIBRARY_OPTION_ON)
    lh_test_entry_of(memory_allocator_realloc, native_growth_zeroes_new_tail),
#endif /* (LH_LIBRARY_OPTION_MEMORY_ALLOCATOR_INIT_ALLOCATED == LH_LIBRARY_OPTION_ON) */
    lh_test_entry_of(memory_allocator_death, set_null_self),
    lh_test_entry_of(memory_allocator_death, get_alloc_cb_null_self),
    lh_test_entry_of(memory_allocator_death, alloc_uninitialized_callback),
    lh_test_entry_of(memory_allocator_death, alloc_callback_returns_null),
    lh_test_entry_of(memory_allocator_death, dealloc_without_callback),
    lh_test_entry_of(memory_allocator_death, native_realloc_returns_null),
    lh_test_entry_of(memory_allocator_death, alloc_zero_overflow),
    lh_test_entry_of(memory_allocator_death, realloc_zero_size_without_dealloc_callback),
    lh_test_entry_of(memory_allocator_try, failures_preserve_the_original_block),
    lh_test_entry_of(memory_allocator_try, fallback_resizes_and_zero_size_releases),
    lh_test_entry_of(memory_allocator_try, alloc_zero_zeroes_and_rejects_overflow),
    lh_test_entry_of(memory_allocator_try, dealloc_reports_a_missing_callback),
    lh_test_entry_of(memory_allocator_try, resize_needs_a_native_callback),
    lh_test_entry_of(memory_allocator_realloc_needs_alloc, follows_the_resize_path),
};

const lh_test_list_t lh_core_memory_allocator_tests = lh_test_list_initializer(entries);
