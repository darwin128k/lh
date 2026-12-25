/**
 * @file raster.cpp
 * @brief Regression tests for analytical edge coverage and caller-owned scratch.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/raster.h>

TEST(draw_raster, shallow_diagonal_integrates_each_crossed_pixel)
{
    alignas(8) lh_byte_t storage[64];
    alignas(8) lh_byte_t temporary[64];
    lh_memory_arena_t arena;
    lh_memory_arena_t scratch;
    lh_memory_arena_init(&arena, storage, sizeof(storage));
    lh_memory_arena_init(&scratch, temporary, sizeof(temporary));

    lh_draw_raster_edge_t edges[3];
    lh_draw_raster_edge_init(edges, 0, 0, 4, 0);
    lh_draw_raster_edge_init(edges + 1, 4, 0, 0, 1);
    lh_draw_raster_edge_init(edges + 2, 0, 1, 0, 0);
    lh_draw_mask_t mask;
    lh_s32_t left, top;
    ASSERT_EQ(lh_draw_raster_try_edges(edges, 3U, &arena, &scratch, &left, &top, &mask),
              lh_bool_true);
    EXPECT_EQ(left, 0);
    EXPECT_EQ(top, 0);
    ASSERT_EQ(lh_draw_mask_get_width(&mask), 4U);
    ASSERT_EQ(lh_draw_mask_get_height(&mask), 1U);
    const lh_byte_t expected[] = {223, 159, 96, 32};
    for (lh_usize_t i = 0; i < 4U; ++i)
    {
        EXPECT_EQ(lh_draw_mask_get_pixels(&mask)[i], expected[i]);
    }
    EXPECT_EQ(lh_memory_arena_get_offset(&scratch), 0U);

    /* Reversing all directed edges must produce the same magnitude. */
    lh_draw_raster_edge_init(edges, 4, 0, 0, 0);
    lh_draw_raster_edge_init(edges + 1, 0, 1, 4, 0);
    lh_draw_raster_edge_init(edges + 2, 0, 0, 0, 1);
    lh_memory_arena_reset(&arena);
    ASSERT_EQ(lh_draw_raster_try_edges(edges, 3U, &arena, &scratch, &left, &top, &mask),
              lh_bool_true);
    for (lh_usize_t i = 0; i < 4U; ++i)
    {
        EXPECT_EQ(lh_draw_mask_get_pixels(&mask)[i], expected[i]);
    }
}

TEST(draw_raster, scratch_exhaustion_does_not_consume_output_arena)
{
    alignas(8) lh_byte_t storage[64], temporary[8];
    lh_memory_arena_t arena, scratch;
    lh_memory_arena_init(&arena, storage, sizeof(storage));
    lh_memory_arena_init(&scratch, temporary, sizeof(temporary));
    lh_draw_raster_edge_t edges[3];
    lh_draw_raster_edge_init(edges, 0, 0, 4, 0);
    lh_draw_raster_edge_init(edges + 1, 4, 0, 0, 1);
    lh_draw_raster_edge_init(edges + 2, 0, 1, 0, 0);
    lh_draw_mask_t mask;
    lh_s32_t left, top;
    EXPECT_EQ(lh_draw_raster_try_edges(edges, 3U, &arena, &scratch, &left, &top, &mask),
              lh_bool_false);
    EXPECT_EQ(lh_memory_arena_get_offset(&arena), 0U);
    EXPECT_EQ(lh_memory_arena_get_offset(&scratch), 0U);
    EXPECT_EQ(lh_draw_raster_try_edges(edges, 3U, &arena, &arena, &left, &top, &mask),
              lh_bool_false);
}

TEST(draw_raster, flatten_capacity_failure_preserves_edge_count)
{
    lh_draw_raster_edge_t edges[2];
    lh_usize_t count = 1U;
    EXPECT_EQ(lh_draw_raster_flatten_quad(edges, &count, 2U, 0, 0, 1, 2, 2, 0, 2), lh_bool_false);
    EXPECT_EQ(count, 1U);
}
