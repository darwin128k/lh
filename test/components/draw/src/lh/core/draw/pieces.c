/**
 * @file pieces.c
 * @brief Playing a display list piece by piece: lines and squares, from the
 *        list and from its fills.
 */

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/fill/backend.h>
#include <lh/core/draw/pieces.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_math_rect_t
pieces_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* @p what and the four numbers of @p r. */
lh_test_string_t
pieces_text_of(char what, const lh_math_rect_t *r)
{
    lh_test_string_t out = lh_test_string_from_char(what, 1U);

    lh_test_string_append_number(&out, lh_math_rect_get_x(r));
    lh_test_string_append_char(&out, ',');
    lh_test_string_append_number(&out, lh_math_rect_get_y(r));
    lh_test_string_append_char(&out, ',');
    lh_test_string_append_number(&out, lh_math_rect_get_width(r));
    lh_test_string_append_char(&out, ',');
    lh_test_string_append_number(&out, lh_math_rect_get_height(r));
    return out;
}

/* Every call as text, a blank between two. */
lh_void
pieces_log_call(lh_test_string_t *log, lh_test_string_t call)
{
    if (log->size != 0U)
    {
        lh_test_string_append_char(log, ' ');
    }
    lh_test_string_append_string(log, call);
}

/* The last backend: "b<damage>", "f<rect>", "e". */
struct recorder
{
    lh_test_string_t calls;
    lh_draw_backend_t backend;
};

typedef struct recorder recorder_t;

lh_void
pieces_recorder_begin(lh_ptr context, const lh_math_rect_t *damage)
{
    struct recorder *self = (struct recorder *)context;
    pieces_log_call(&self->calls, pieces_text_of('b', damage));
}

lh_void
pieces_recorder_fill_rect(lh_ptr context, const lh_math_rect_t *r, lh_u32_t color)
{
    struct recorder *self = (struct recorder *)context;
    (lh_void) color;
    pieces_log_call(&self->calls, pieces_text_of('f', r));
}

lh_void
pieces_recorder_end(lh_ptr context)
{
    struct recorder *self = (struct recorder *)context;
    pieces_log_call(&self->calls, lh_test_string_from("e"));
}

lh_void
pieces_recorder_start(struct recorder *self)
{
    lh_test_string_clear(&self->calls);
    lh_draw_backend_init(&self->backend);
    lh_draw_backend_set_begin(&self->backend, pieces_recorder_begin);
    lh_draw_backend_set_fill_rect(&self->backend, pieces_recorder_fill_rect);
    lh_draw_backend_set_end(&self->backend, pieces_recorder_end);
}

/* A bar across the top row of cells, a square in the third row only. */
lh_test_block_t
pieces_record_scene(lh_void)
{
    lh_array_t target;
    lh_array_init(&target, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t bar = pieces_rect(0, 2, 32, 4);
    const lh_math_rect_t square = pieces_rect(10, 17, 4, 4);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &bar, 0xFFFFFFFFU);
    lh_draw_canvas_end_chunk(&canvas);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &square, 0xFF0000FFU);
    lh_draw_canvas_end_chunk(&canvas);

    const lh_byte_t *data = (const lh_byte_t *)lh_array_get_begin(&target);
    lh_test_block_t out = lh_test_block_from(data, lh_array_get_size(&target));
    lh_array_deinit(&target);
    return out;
}

lh_math_size_t
size_of(lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_size_t s;
    lh_math_size_init(&s, w, h);
    return s;
}

lh_void
draw_pieces_lines_play_the_full_screen_once_per_row(lh_test_t *test)
{
    const lh_test_block_t list = pieces_record_scene();
    struct recorder r;
    pieces_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = pieces_rect(0, 0, 32, 24);
    const lh_math_size_t cell = size_of(8, 8);
    const lh_math_size_t line = size_of(32, 8);

    lh_test_require(test, lh_draw_pieces_try_play(&machine, list.data, list.size, &screen, &screen,
                                                  &cell, &line));
    lh_test_check_string_eq(test, r.calls,
                            "b0,0,32,8 f0,2,32,4 e b0,8,32,8 e b0,16,32,8 f10,17,4,4 e");
}

lh_void
draw_pieces_squares_go_row_by_row_and_are_cut_at_the_screen_edge(lh_test_t *test)
{
    const lh_test_block_t list = pieces_record_scene();
    struct recorder r;
    pieces_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = pieces_rect(0, 0, 32, 24);
    const lh_math_size_t cell = size_of(8, 8);
    const lh_math_size_t square = size_of(16, 16);

    lh_test_require(test, lh_draw_pieces_try_play(&machine, list.data, list.size, &screen, &screen,
                                                  &cell, &square));
    lh_test_check_string_eq(
        test, r.calls,
        "b0,0,16,16 f0,2,16,4 e b16,0,16,16 f16,2,16,4 e b0,16,16,8 f10,17,4,4 e b16,16,16,8 e");
}

lh_void
draw_pieces_a_damage_grows_to_the_cells_and_a_line_is_cut_to_it(lh_test_t *test)
{
    const lh_test_block_t list = pieces_record_scene();
    struct recorder r;
    pieces_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = pieces_rect(0, 0, 32, 24);
    const lh_math_size_t cell = size_of(8, 8);
    const lh_math_size_t line = size_of(32, 8);
    const lh_math_rect_t damage = pieces_rect(11, 18, 30, 1); /* runs off the right edge */

    lh_test_require(test, lh_draw_pieces_try_play(&machine, list.data, list.size, &screen, &damage,
                                                  &cell, &line));
    lh_test_check_string_eq(test, r.calls, "b8,16,24,8 f10,17,4,4 e");
}

lh_void
draw_pieces_a_small_damage_takes_only_the_squares_it_meets(lh_test_t *test)
{
    const lh_test_block_t list = pieces_record_scene();
    struct recorder r;
    pieces_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = pieces_rect(0, 0, 32, 24);
    const lh_math_size_t cell = size_of(8, 8);
    const lh_math_size_t square = size_of(16, 16);
    const lh_math_rect_t damage = pieces_rect(12, 4, 6, 2); /* cells (8..24, 0..8) */

    lh_test_require(test, lh_draw_pieces_try_play(&machine, list.data, list.size, &screen, &damage,
                                                  &cell, &square));
    lh_test_check_string_eq(test, r.calls, "b8,0,8,8 f8,2,8,4 e b16,0,8,8 f16,2,8,4 e");
}

lh_void
draw_pieces_one_piece_the_size_of_the_screen_is_the_whole_frame(lh_test_t *test)
{
    const lh_test_block_t list = pieces_record_scene();
    struct recorder r;
    pieces_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = pieces_rect(0, 0, 32, 24);
    const lh_math_size_t pixel = size_of(1, 1);
    const lh_math_size_t whole = size_of(32, 24);

    lh_test_require(test, lh_draw_pieces_try_play(&machine, list.data, list.size, &screen, &screen,
                                                  &pixel, &whole));
    lh_test_check_string_eq(test, r.calls, "b0,0,32,24 f0,2,32,4 f10,17,4,4 e");
}

lh_void
draw_pieces_a_damage_off_the_screen_plays_nothing(lh_test_t *test)
{
    const lh_test_block_t list = pieces_record_scene();
    struct recorder r;
    pieces_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = pieces_rect(0, 0, 32, 24);
    const lh_math_size_t cell = size_of(8, 8);
    const lh_math_rect_t damage = pieces_rect(40, 0, 8, 8);

    lh_test_require(test, lh_draw_pieces_try_play(&machine, list.data, list.size, &screen, &damage,
                                                  &cell, &cell));
    lh_test_check_eq(test, r.calls.size, 0U);
}

lh_void
draw_pieces_a_broken_list_stops_at_the_first_piece(lh_test_t *test)
{
    lh_test_block_t list = pieces_record_scene();
    lh_test_block_append_byte(&list, 0xAB); /* a byte after the last chunk */
    struct recorder r;
    pieces_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = pieces_rect(0, 0, 32, 24);
    const lh_math_size_t cell = size_of(8, 8);
    const lh_math_size_t line = size_of(32, 8);

    lh_test_check(test, !lh_draw_pieces_try_play(&machine, list.data, list.size, &screen, &screen,
                                                 &cell, &line));
    lh_test_check_string_eq(test, r.calls, "b0,0,32,8 f0,2,32,4 e");
    lh_test_check_death(
        test, lh_draw_pieces_play(&machine, list.data, list.size, &screen, &screen, &cell, &line));
}

lh_void
draw_pieces_the_walk_goes_row_by_row_over_whole_pieces(lh_test_t *test)
{
    const lh_math_rect_t screen = pieces_rect(0, 0, 32, 24);
    const lh_math_rect_t damage = pieces_rect(11, 18, 30, 1);
    const lh_math_size_t cell = size_of(8, 8);
    const lh_math_size_t square = size_of(16, 16);
    lh_math_rect_t region;

    const lh_math_rect_t off = pieces_rect(40, 0, 8, 8);
    lh_test_check(test, !lh_draw_pieces_try_get_region(&screen, &off, &cell, &region));
    lh_test_require(test, lh_draw_pieces_try_get_region(&screen, &damage, &cell, &region));
    lh_test_check_string_eq(test, pieces_text_of('r', &region), "r8,16,24,8");

    const lh_math_rect_t all = pieces_rect(8, 8, 24, 16);
    lh_test_string_t walk;
    lh_test_string_clear(&walk);
    lh_math_rect_t first;
    lh_draw_pieces_get_first(&all, &square, &first);
    lh_math_rect_t whole = first;
    do
    {
        pieces_log_call(&walk, pieces_text_of('p', &whole));
    } while (lh_draw_pieces_try_get_next(&all, &first, &whole));
    lh_test_check_string_eq(test, walk, "p0,0,16,16 p16,0,16,16 p0,16,16,16 p16,16,16,16");
}

/* The same frame both ways: the list played per piece, and its fills
   played once over the region and then drawn per piece. */
lh_void
expect_fills_match_the_list(lh_test_t *test, lh_math_rect_t damage, lh_math_size_t cell,
                            lh_math_size_t piece)
{
    const lh_test_block_t list = pieces_record_scene();
    const lh_math_rect_t screen = pieces_rect(0, 0, 32, 24);

    struct recorder direct;

    pieces_recorder_start(&direct);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &direct.backend, &direct);
    lh_test_require(test, lh_draw_pieces_try_play(&machine, list.data, list.size, &screen, &damage,
                                                  &cell, &piece));

    lh_math_rect_t region;
    lh_test_require(test, lh_draw_pieces_try_get_region(&screen, &damage, &cell, &region));
    lh_array_t fills;
    lh_array_init(&fills, sizeof(lh_draw_fill_t));
    lh_draw_backend_t fill_backend;
    lh_draw_fill_backend_init(&fill_backend);
    lh_draw_machine_init(&machine, &fill_backend, &fills);
    lh_test_require(test, lh_draw_machine_try_play(&machine, list.data, list.size, &region));

    struct recorder played;

    pieces_recorder_start(&played);
    lh_array_t band;
    lh_array_init(&band, sizeof(lh_usize_t));
    lh_test_require(
        test, lh_draw_pieces_try_play_fills(&played.backend, &played,
                                            (const lh_draw_fill_t *)lh_array_get_begin(&fills),
                                            lh_array_get_size(&fills), &region, &piece, &band));
    lh_test_check_strings_eq(test, played.calls, direct.calls);
    lh_array_deinit(&band);
    lh_array_deinit(&fills);
}

lh_void
draw_pieces_fills_played_once_draw_what_the_list_does_piece_by_piece(lh_test_t *test)
{
    const lh_math_rect_t screen = pieces_rect(0, 0, 32, 24);
    expect_fills_match_the_list(test, screen, size_of(8, 8), size_of(32, 8));
    expect_fills_match_the_list(test, screen, size_of(8, 8), size_of(16, 16));
    expect_fills_match_the_list(test, screen, size_of(8, 8), size_of(8, 8));
    expect_fills_match_the_list(test, screen, size_of(1, 1), size_of(32, 24));
    expect_fills_match_the_list(test, pieces_rect(11, 18, 30, 1), size_of(8, 8), size_of(32, 8));
    expect_fills_match_the_list(test, pieces_rect(12, 4, 6, 2), size_of(8, 8), size_of(16, 16));
}

lh_void
draw_pieces_fills_need_a_complete_backend(lh_test_t *test)
{
    lh_draw_backend_t empty;
    lh_draw_backend_init(&empty);
    lh_array_t band;
    lh_array_init(&band, sizeof(lh_usize_t));
    const lh_math_rect_t region = pieces_rect(0, 0, 8, 8);
    const lh_math_size_t piece = size_of(8, 8);

    lh_test_check(
        test, !lh_draw_pieces_try_play_fills(&empty, lh_null, lh_null, 0U, &region, &piece, &band));
    lh_test_check_death(
        test, lh_draw_pieces_play_fills(&empty, lh_null, lh_null, 0U, &region, &piece, &band));
    lh_array_deinit(&band);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_pieces, lines_play_the_full_screen_once_per_row),
    lh_test_entry_of(draw_pieces, squares_go_row_by_row_and_are_cut_at_the_screen_edge),
    lh_test_entry_of(draw_pieces, a_damage_grows_to_the_cells_and_a_line_is_cut_to_it),
    lh_test_entry_of(draw_pieces, a_small_damage_takes_only_the_squares_it_meets),
    lh_test_entry_of(draw_pieces, one_piece_the_size_of_the_screen_is_the_whole_frame),
    lh_test_entry_of(draw_pieces, a_damage_off_the_screen_plays_nothing),
    lh_test_entry_of(draw_pieces, a_broken_list_stops_at_the_first_piece),
    lh_test_entry_of(draw_pieces, the_walk_goes_row_by_row_over_whole_pieces),
    lh_test_entry_of(draw_pieces, fills_played_once_draw_what_the_list_does_piece_by_piece),
    lh_test_entry_of(draw_pieces, fills_need_a_complete_backend),
};

const lh_test_list_t lh_core_draw_pieces_tests = lh_test_list_initializer(entries);
