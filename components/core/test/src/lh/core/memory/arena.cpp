#include <lh/test/cpp.h>

#include <lh/core/array.h>
#include <lh/core/memory/arena.h>

TEST(memory_arena, allocates_grows_tip_in_place_and_resets)
{
    alignas(8) lh_byte_t buffer[128];
    lh_memory_arena_t arena;
    lh_memory_arena_init(&arena, buffer, sizeof(buffer));

    EXPECT_EQ(lh_memory_arena_get_offset(&arena), 0U);
    EXPECT_EQ(lh_memory_arena_get_free_size(&arena), 128U);

    lh_ptr p1 = lh_memory_arena_try_alloc(&arena, 10U);
    ASSERT_NE(p1, nullptr);
    EXPECT_EQ(lh_memory_arena_get_offset(&arena), 16U);

    /* Tip realloc grows in place without moving p1. */
    lh_ptr p1_grown = lh_memory_arena_try_realloc(&arena, p1, 10U, 24U);
    EXPECT_EQ(p1_grown, p1);
    EXPECT_EQ(lh_memory_arena_get_offset(&arena), 24U);

    /* Deallocating tip rewinds offset. */
    lh_memory_arena_dealloc(&arena, p1_grown);
    EXPECT_EQ(lh_memory_arena_get_offset(&arena), 0U);

    /* Exhausting capacity returns null. */
    EXPECT_EQ(lh_memory_arena_try_alloc(&arena, 256U), nullptr);

    ASSERT_NE(lh_memory_arena_try_alloc(&arena, 32U), nullptr);
    lh_memory_arena_reset(&arena);
    EXPECT_EQ(lh_memory_arena_get_offset(&arena), 0U);
}
