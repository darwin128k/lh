/**
 * @file raster.c
 * @brief Regression tests for analytical edge coverage and caller-owned scratch.
 */

#include <lh/core/draw/raster.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
draw_raster_shallow_diagonal_integrates_each_crossed_pixel(lh_test_t *test)
{
    _Alignas(8) lh_byte_t storage[64];
    _Alignas(8) lh_byte_t temporary[64];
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
    lh_test_require_eq(test,
                       lh_draw_raster_try_edges(edges, 3U, &arena, &scratch, &left, &top, &mask),
                       lh_bool_true);
    lh_test_check_eq(test, left, 0);
    lh_test_check_eq(test, top, 0);
    lh_test_require_eq(test, lh_draw_mask_get_width(&mask), 4U);
    lh_test_require_eq(test, lh_draw_mask_get_height(&mask), 1U);
    const lh_byte_t expected[] = {223, 159, 96, 32};
    for (lh_usize_t i = 0; i < 4U; ++i)
    {
        lh_test_check_eq(test, lh_draw_mask_get_pixels(&mask)[i], expected[i]);
    }
    lh_test_check_eq(test, lh_memory_arena_get_offset(&scratch), 0U);

    /* Reversing all directed edges must produce the same magnitude. */
    lh_draw_raster_edge_init(edges, 4, 0, 0, 0);
    lh_draw_raster_edge_init(edges + 1, 0, 1, 4, 0);
    lh_draw_raster_edge_init(edges + 2, 0, 0, 0, 1);
    lh_memory_arena_reset(&arena);
    lh_test_require_eq(test,
                       lh_draw_raster_try_edges(edges, 3U, &arena, &scratch, &left, &top, &mask),
                       lh_bool_true);
    for (lh_usize_t i = 0; i < 4U; ++i)
    {
        lh_test_check_eq(test, lh_draw_mask_get_pixels(&mask)[i], expected[i]);
    }
}

lh_void
draw_raster_scratch_exhaustion_does_not_consume_output_arena(lh_test_t *test)
{
    _Alignas(8) lh_byte_t storage[64], temporary[8];
    lh_memory_arena_t arena, scratch;
    lh_memory_arena_init(&arena, storage, sizeof(storage));
    lh_memory_arena_init(&scratch, temporary, sizeof(temporary));
    lh_draw_raster_edge_t edges[3];
    lh_draw_raster_edge_init(edges, 0, 0, 4, 0);
    lh_draw_raster_edge_init(edges + 1, 4, 0, 0, 1);
    lh_draw_raster_edge_init(edges + 2, 0, 1, 0, 0);
    lh_draw_mask_t mask;
    lh_s32_t left, top;
    lh_test_check_eq(test,
                     lh_draw_raster_try_edges(edges, 3U, &arena, &scratch, &left, &top, &mask),
                     lh_bool_false);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&arena), 0U);
    lh_test_check_eq(test, lh_memory_arena_get_offset(&scratch), 0U);
    lh_test_check_eq(test, lh_draw_raster_try_edges(edges, 3U, &arena, &arena, &left, &top, &mask),
                     lh_bool_false);
}

lh_void
draw_raster_flatten_capacity_failure_preserves_edge_count(lh_test_t *test)
{
    lh_draw_raster_edge_t edges[2];
    lh_usize_t count = 1U;
    lh_test_check_eq(test, lh_draw_raster_flatten_quad(edges, &count, 2U, 0, 0, 1, 2, 2, 0, 2),
                     lh_bool_false);
    lh_test_check_eq(test, count, 1U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_raster, shallow_diagonal_integrates_each_crossed_pixel),
    lh_test_entry_of(draw_raster, scratch_exhaustion_does_not_consume_output_arena),
    lh_test_entry_of(draw_raster, flatten_capacity_failure_preserves_edge_count),
};

const lh_test_list_t lh_core_draw_raster_tests = lh_test_list_initializer(entries);
