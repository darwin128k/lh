#include <lh/core/array.h>
#include <lh/core/memory/arena.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
memory_arena_allocates_grows_tip_in_place_and_resets(lh_test_t *test)
{
    _Alignas(8) lh_byte_t buffer[128];
    lh_memory_arena_t arena;
    lh_memory_arena_init(&arena, buffer, sizeof(buffer));

    lh_test_check_eq(test, lh_memory_arena_get_offset(&arena), 0U);
    lh_test_check_eq(test, lh_memory_arena_get_free_size(&arena), 128U);

    lh_ptr p1 = lh_memory_arena_try_alloc(&arena, 10U);
    lh_test_require_ne(test, p1, lh_null);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&arena), 16U);

    /* Tip realloc grows in place without moving p1. */
    lh_ptr p1_grown = lh_memory_arena_try_realloc(&arena, p1, 10U, 24U);
    lh_test_check_eq(test, p1_grown, p1);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&arena), 24U);

    /* Deallocating tip rewinds offset. */
    lh_memory_arena_dealloc(&arena, p1_grown);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&arena), 0U);

    /* Exhausting capacity returns null. */
    lh_test_check_eq(test, lh_memory_arena_try_alloc(&arena, 256U), lh_null);

    lh_test_require_ne(test, lh_memory_arena_try_alloc(&arena, 32U), lh_null);
    lh_memory_arena_reset(&arena);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&arena), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_arena, allocates_grows_tip_in_place_and_resets),
};

const lh_test_list_t lh_core_memory_arena_tests = lh_test_list_initializer(entries);
