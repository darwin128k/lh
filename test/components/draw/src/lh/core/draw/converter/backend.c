/**
 * @file backend.c
 * @brief The converter as a backend: machine -> palette -> recorder.
 */

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/converter/backend.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/palette.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_math_rect_t
backend_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* Every call as text, a blank between two. */
lh_void
backend_log_call(lh_test_string_t *log, lh_test_string_t call)
{
    if (log->size != 0U)
    {
        lh_test_string_append_char(log, ' ');
    }
    lh_test_string_append_string(log, call);
}

/* The last backend: every call as text, "b", "f<x>,<y>:<colour>", "e". */
lh_void
record_begin(lh_ptr context, const lh_math_rect_t *damage)
{
    (lh_void) damage;
    backend_log_call((lh_test_string_t *)context, lh_test_string_from("b"));
}

lh_void
record_fill_rect(lh_ptr context, const lh_math_rect_t *r, lh_u32_t color)
{
    lh_test_string_t call = lh_test_string_from("f");

    lh_test_string_append_number(&call, lh_math_rect_get_x(r));
    lh_test_string_append_char(&call, ',');
    lh_test_string_append_number(&call, lh_math_rect_get_y(r));
    lh_test_string_append_char(&call, ':');
    lh_test_string_append_number(&call, color);
    backend_log_call((lh_test_string_t *)context, call);
}

lh_void
record_end(lh_ptr context)
{
    backend_log_call((lh_test_string_t *)context, lh_test_string_from("e"));
}

/* Three squares: white, red, and red at a quarter alpha. */
lh_test_block_t
backend_record_scene(lh_void)
{
    lh_array_t target;
    lh_array_init(&target, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t a = backend_rect(0, 0, 2, 2);
    const lh_math_rect_t b = backend_rect(4, 0, 2, 2);
    const lh_math_rect_t c = backend_rect(8, 0, 2, 2);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &a, 0xFFFFFFFFU);
    lh_draw_canvas_fill_rect(&canvas, &b, 0xF01010FFU);
    lh_draw_canvas_fill_rect(&canvas, &c, 0xFF000040U);
    lh_draw_canvas_end_chunk(&canvas);

    const lh_byte_t *data = (const lh_byte_t *)lh_array_get_begin(&target);
    lh_test_block_t out = lh_test_block_from(data, lh_array_get_size(&target));
    lh_array_deinit(&target);
    return out;
}

static const lh_u32_t palette_colors[] = {0x000000FFU, 0xFFFFFFFFU, 0xFF0000FFU};

lh_void
draw_converter_backend_passes_primitives_on_with_converted_colours(lh_test_t *test)
{
    const lh_test_block_t list = backend_record_scene();
    lh_draw_backend_t last;
    lh_draw_backend_init(&last);
    lh_draw_backend_set_begin(&last, record_begin);
    lh_draw_backend_set_fill_rect(&last, record_fill_rect);
    lh_draw_backend_set_end(&last, record_end);

    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, palette_colors, 3U);
    lh_test_string_t calls;
    lh_test_string_clear(&calls);
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, &lh_draw_palette_try_convert, &palette, &last, &calls);
    lh_draw_backend_t link;
    lh_draw_converter_backend_init(&link);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &link, &converter);
    const lh_math_rect_t screen = backend_rect(0, 0, 16, 16);

    /* White is index 1, the near red index 2; the quarter-alpha red is dropped. */
    lh_test_require(test, lh_draw_machine_try_play(&machine, list.data, list.size, &screen));
    lh_test_check_string_eq(test, calls, "b f0,0:1 f4,0:2 e");
}

lh_void
draw_converter_backend_works_over_a_backend_with_no_begin_or_end(lh_test_t *test)
{
    const lh_test_block_t list = backend_record_scene();
    lh_draw_backend_t last;
    lh_draw_backend_init(&last);
    lh_draw_backend_set_fill_rect(&last, record_fill_rect);

    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, palette_colors, 3U);
    lh_test_string_t calls;
    lh_test_string_clear(&calls);
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, &lh_draw_palette_try_convert, &palette, &last, &calls);
    lh_draw_backend_t link;
    lh_draw_converter_backend_init(&link);
    lh_test_check_ne(test, lh_draw_backend_get_begin(&link), lh_null);
    lh_test_check_ne(test, lh_draw_backend_get_end(&link), lh_null);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &link, &converter);
    const lh_math_rect_t screen = backend_rect(0, 0, 16, 16);

    lh_test_require(test, lh_draw_machine_try_play(&machine, list.data, list.size, &screen));
    lh_test_check_string_eq(test, calls, "f0,0:1 f4,0:2");
}

lh_void
draw_converter_backend_a_next_backend_with_no_fill_rect_is_a_checked_failure(lh_test_t *test)
{
    lh_draw_backend_t empty;
    lh_draw_backend_init(&empty);
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, palette_colors, 3U);
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, &lh_draw_palette_try_convert, &palette, &empty, lh_null);
    const lh_math_rect_t screen = backend_rect(0, 0, 16, 16);

    lh_test_check_death(test, lh_draw_converter_backend_begin(&converter, &screen));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_converter_backend, passes_primitives_on_with_converted_colours),
    lh_test_entry_of(draw_converter_backend, works_over_a_backend_with_no_begin_or_end),
    lh_test_entry_of(draw_converter_backend, a_next_backend_with_no_fill_rect_is_a_checked_failure),
};

const lh_test_list_t lh_core_draw_converter_backend_tests = lh_test_list_initializer(entries);
