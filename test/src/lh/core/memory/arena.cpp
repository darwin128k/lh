#include <gtest/gtest.h>

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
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

TEST(memory_arena, backs_draw_canvas_without_os_malloc)
{
    alignas(8) lh_byte_t buffer[512];
    lh_memory_arena_t arena;
    lh_memory_arena_init(&arena, buffer, sizeof(buffer));

    lh_memory_allocator_t alloc;
    lh_memory_arena_init_allocator(&arena, &alloc);

    lh_array_t list;
    lh_array_init_by(&list, 1U, &alloc);

    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);

    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, 20, 20);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    for (int i = 0; i < 10; ++i)
    {
        lh_draw_canvas_fill_rect(&canvas, &rect, 0xFF0000FFU);
    }
    lh_draw_canvas_end_chunk(&canvas);

    EXPECT_GT(lh_array_get_size(&list), 0U);
    EXPECT_LE(lh_memory_arena_get_offset(&arena), sizeof(buffer));

    lh_array_deinit(&list);
    EXPECT_EQ(lh_memory_arena_get_offset(&arena), 0U);
}
