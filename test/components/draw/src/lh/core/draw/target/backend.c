/**
 * @file backend.c
 * @brief A display list recorded, played by the machine into a memory target.
 */

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target/backend.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_math_rect_t
target_backend_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

#define WHITE 0xFFFFFFFFU
#define BLACK 0x000000FFU
#define RED 0xFF0000FFU

/* A card at (1, 1): white 4x3, clipped; a black dot inside it at (1, 1) that
   would spill out of the card, clipped away; a red pixel at (6, 4). */
lh_test_block_t
record_card(lh_void)
{
    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    const lh_math_rect_t area = target_backend_rect(0, 0, 4, 3);
    const lh_math_rect_t dot = target_backend_rect(1, 1, 10, 1);
    const lh_math_rect_t pixel = target_backend_rect(6, 4, 1, 1);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_CLIPS_CHILDREN);
    lh_draw_canvas_translate(&canvas, 1, 1);
    lh_draw_canvas_clip(&canvas, &area);
    lh_draw_canvas_fill_rect(&canvas, &area, WHITE);
    lh_draw_canvas_fill_rect(&canvas, &dot, BLACK);
    lh_draw_canvas_unclip(&canvas);
    lh_draw_canvas_translate(&canvas, -1, -1);
    lh_draw_canvas_end_chunk(&canvas);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&canvas, &pixel, RED);
    lh_draw_canvas_end_chunk(&canvas);

    const lh_byte_t *data = (const lh_byte_t *)lh_array_get_begin(&list);
    lh_test_block_t out = lh_test_block_from(data, lh_array_get_size(&list));
    lh_array_deinit(&list);
    return out;
}

/* The target as text: '.' empty, 'W' white, 'B' black, 'R' red, '?' other. */
lh_test_string_t
picture(const lh_draw_target_t *target, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_test_string_t out = {0};
    for (lh_math_scalar_t y = 0; y < h; ++y)
    {
        for (lh_math_scalar_t x = 0; x < w; ++x)
        {
            const lh_u32_t c = lh_draw_target_get_color(target, x, y);
            const char pixel = c == 0U      ? '.'
                               : c == WHITE ? 'W'
                               : c == BLACK ? 'B'
                               : c == RED   ? 'R'
                                            : '?';
            lh_test_string_append_char(&out, pixel);
        }
        lh_test_string_append_char(&out, '\n');
    }
    return out;
}

lh_void
draw_target_backend_has_only_fill_rect(lh_test_t *test)
{
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);

    lh_test_check(test, lh_draw_backend_is_complete(&backend));
    lh_test_check_eq(test, lh_draw_backend_get_begin(&backend), lh_null);
    lh_test_check_eq(test, lh_draw_backend_get_end(&backend), lh_null);
}

lh_void
draw_target_backend_the_machine_draws_a_list_into_pixels(lh_test_t *test)
{
    const lh_test_block_t list = record_card();
    lh_byte_t pixels[8U * 6U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 8, 6, 8U * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    lh_math_rect_t screen;
    lh_draw_target_get_bounds(&target, &screen);

    lh_test_require(test, lh_draw_machine_try_play(&machine, list.data, list.size, &screen));
    lh_test_check_string_eq(test, picture(&target, 8, 6),
                            "........\n"
                            ".WWWW...\n"
                            ".WBBB...\n"
                            ".WWWW...\n"
                            "......R.\n"
                            "........\n");
}

lh_void
draw_target_backend_a_damaged_region_redraws_only_its_pixels(lh_test_t *test)
{
    const lh_test_block_t list = record_card();
    lh_byte_t pixels[8U * 6U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 8, 6, 8U * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    const lh_math_rect_t damage = target_backend_rect(3, 2, 4, 3);

    lh_test_require(test, lh_draw_machine_try_play(&machine, list.data, list.size, &damage));
    lh_test_check_string_eq(test, picture(&target, 8, 6),
                            "........\n"
                            "........\n"
                            "...BB...\n"
                            "...WW...\n"
                            "......R.\n"
                            "........\n");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_target_backend, has_only_fill_rect),
    lh_test_entry_of(draw_target_backend, the_machine_draws_a_list_into_pixels),
    lh_test_entry_of(draw_target_backend, a_damaged_region_redraws_only_its_pixels),
};

const lh_test_list_t lh_core_draw_target_backend_tests = lh_test_list_initializer(entries);
