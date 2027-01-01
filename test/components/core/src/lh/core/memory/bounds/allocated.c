#include <string.h>

#include <lh/core/memory/bounds/allocated.h>
#include <lh/core/memory/bounds/allocated/initializer.h>
#include <lh/core/runtime/allocator.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
memory_bounds_allocated_size_zero_for_uninitialized(lh_test_t *test)
{
    lh_memory_bounds_allocated_t a = lh_memory_bounds_allocated_initializer();
    lh_test_check_eq(test, lh_memory_bounds_get_size(&a), 0u);
}

lh_void
memory_bounds_allocated_size_matches_resized_size(lh_test_t *test)
{
    lh_memory_bounds_allocated_t a = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_resize(&a, 16);
    lh_test_check_eq(test, lh_memory_bounds_get_size(&a), 16u);
    lh_memory_bounds_allocated_clear(&a);
}

lh_void
memory_bounds_allocated_resize_grows_from_empty_and_is_writable(lh_test_t *test)
{
    lh_memory_bounds_allocated_t a = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_resize(&a, 8);

    lh_test_require_eq(test, lh_memory_bounds_get_size(&a), 8u);
    lh_ptr begin = lh_memory_bounds_get_begin(&a);
    lh_test_require_ne(test, begin, lh_null);
    memset(begin, 0xAB, 8);

    lh_memory_bounds_allocated_clear(&a);
}

lh_void
memory_bounds_allocated_resize_grows_and_preserves_prefix(lh_test_t *test)
{
    lh_memory_bounds_allocated_t a = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_resize(&a, 4);
    unsigned char *bytes = (unsigned char *)lh_memory_bounds_get_begin(&a);
    bytes[0] = 1;
    bytes[1] = 2;
    bytes[2] = 3;
    bytes[3] = 4;

    lh_memory_bounds_allocated_resize(&a, 8);
    lh_test_require_eq(test, lh_memory_bounds_get_size(&a), 8u);
    unsigned char *grown = (unsigned char *)lh_memory_bounds_get_begin(&a);
    lh_test_check_eq(test, grown[0], 1u);
    lh_test_check_eq(test, grown[1], 2u);
    lh_test_check_eq(test, grown[2], 3u);
    lh_test_check_eq(test, grown[3], 4u);

    lh_memory_bounds_allocated_clear(&a);
}

lh_void
memory_bounds_allocated_resize_zero_size_leaves_empty(lh_test_t *test)
{
    lh_memory_bounds_allocated_t a = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_resize(&a, 8);
    lh_memory_bounds_allocated_resize(&a, 0);

    lh_test_check_eq(test, lh_memory_bounds_get_size(&a), 0u);
    lh_test_check(test, lh_memory_bounds_is_uninitialized(&a));
}

lh_void
memory_bounds_allocated_clear_frees_and_resets_uninitialized_noop(lh_test_t *test)
{
    lh_memory_bounds_allocated_t a = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_clear(&a);
    lh_test_check(test, lh_memory_bounds_is_uninitialized(&a));

    lh_memory_bounds_allocated_resize(&a, 4);
    lh_memory_bounds_allocated_clear(&a);
    lh_test_check(test, lh_memory_bounds_is_uninitialized(&a));
}

lh_void
memory_bounds_allocated_exchange_transfers_ownership_and_empties_other(lh_test_t *test)
{
    lh_memory_bounds_allocated_t a = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_t b = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_resize(&b, 6);
    lh_ptr b_begin = lh_memory_bounds_get_begin(&b);

    lh_memory_bounds_allocated_exchange(&a, &b);

    lh_test_check_eq(test, lh_memory_bounds_get_begin(&a), b_begin);
    lh_test_check_eq(test, lh_memory_bounds_get_size(&a), 6u);
    lh_test_check(test, lh_memory_bounds_is_uninitialized(&b));

    lh_memory_bounds_allocated_clear(&a);
}

lh_void
memory_bounds_allocated_exchange_frees_previous_owner_of_self(lh_test_t *test)
{
    lh_memory_bounds_allocated_t a = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_t b = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_resize(&a, 4);
    lh_memory_bounds_allocated_resize(&b, 6);
    lh_ptr b_begin = lh_memory_bounds_get_begin(&b);

    lh_memory_bounds_allocated_exchange(&a, &b);

    lh_test_check_eq(test, lh_memory_bounds_get_begin(&a), b_begin);
    lh_memory_bounds_allocated_clear(&a);
}

lh_void
memory_bounds_allocated_exchange_same_object_just_frees(lh_test_t *test)
{
    lh_memory_bounds_allocated_t a = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_resize(&a, 4);

    lh_memory_bounds_allocated_exchange(&a, &a);

    lh_test_check(test, lh_memory_bounds_is_uninitialized(&a));
}

lh_void
memory_bounds_allocated_death_clear_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_bounds_allocated_clear(lh_null));
}

lh_void
memory_bounds_allocated_death_resize_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_bounds_allocated_resize(lh_null, 4));
}

lh_void
memory_bounds_allocated_exchange_of_two_empty_is_allowed(lh_test_t *test)
{
    lh_memory_bounds_allocated_t a = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_t b = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_exchange(&a, &b); /* no longer an error */
}

lh_void
memory_bounds_allocated_try_resize_failure_and_refused_release_preserve_original_block(
    lh_test_t *test)
{
    lh_memory_bounds_allocated_t block = lh_memory_bounds_allocated_initializer();
    lh_memory_bounds_allocated_resize(&block, 8);

    unsigned char *data = (unsigned char *)lh_memory_bounds_get_begin(&block);
    data[0] = 73;
    lh_memory_allocator_t saved;
    lh_memory_allocator_assign(&saved, lh_runtime_allocator_get());

    lh_memory_allocator_set_alloc_cb(lh_runtime_allocator_get_mut(), lh_null);
    lh_test_check(test, !lh_memory_bounds_allocated_try_resize(&block, 16));
    lh_test_check_eq(test, lh_memory_bounds_get_begin(&block), data);
    lh_test_check_eq(test, lh_memory_bounds_get_size(&block), 8u);
    lh_test_check_eq(test, data[0], 73u);
    lh_memory_allocator_set_dealloc_cb(lh_runtime_allocator_get_mut(), lh_null);
    lh_test_check(test, !lh_memory_bounds_allocated_try_resize(&block, 0));
    lh_test_check_eq(test, lh_memory_bounds_get_begin(&block), data);
    lh_test_check_eq(test, lh_memory_bounds_get_size(&block), 8u);
    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &saved);
    lh_test_check(test, lh_memory_bounds_allocated_try_resize(&block, 0));
    lh_test_check_eq(test, lh_memory_bounds_get_begin(&block), lh_null);
    lh_test_check_eq(test, lh_memory_bounds_get_size(&block), 0u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_bounds_allocated_size, zero_for_uninitialized),
    lh_test_entry_of(memory_bounds_allocated_size, matches_resized_size),
    lh_test_entry_of(memory_bounds_allocated_resize, grows_from_empty_and_is_writable),
    lh_test_entry_of(memory_bounds_allocated_resize, grows_and_preserves_prefix),
    lh_test_entry_of(memory_bounds_allocated_resize, zero_size_leaves_empty),
    lh_test_entry_of(memory_bounds_allocated_clear, frees_and_resets_uninitialized_noop),
    lh_test_entry_of(memory_bounds_allocated_exchange, transfers_ownership_and_empties_other),
    lh_test_entry_of(memory_bounds_allocated_exchange, frees_previous_owner_of_self),
    lh_test_entry_of(memory_bounds_allocated_exchange, same_object_just_frees),
    lh_test_entry_of(memory_bounds_allocated_death, clear_null_self),
    lh_test_entry_of(memory_bounds_allocated_death, resize_null_self),
    lh_test_entry_of(memory_bounds_allocated, exchange_of_two_empty_is_allowed),
    lh_test_entry_of(memory_bounds_allocated_try_resize,
                     failure_and_refused_release_preserve_original_block),
};

const lh_test_list_t lh_core_memory_bounds_allocated_tests = lh_test_list_initializer(entries);
