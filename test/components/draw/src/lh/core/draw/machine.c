/**
 * @file machine.c
 * @brief Playing a display list on a backend that records its calls.
 */

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/machine.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/items.h>
#include <lh/test/list.h>

lh_math_rect_t
machine_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* One call the backend got: 'b' begin, 'f' fill_rect, 'e' end. All of one size, so that two
   calls are equal when their bytes are. */
struct call
{
    lh_s32_t what;
    lh_s32_t x;
    lh_s32_t y;
    lh_s32_t w;
    lh_s32_t h;
    lh_u32_t color;
};

typedef struct call call_t;

/* One call in braces of a list. */
#define call_of(what, x, y, w, h, color) {what, x, y, w, h, color}
#define begin_of(x, y, w, h) call_of('b', x, y, w, h, 0U)
#define fill_of(x, y, w, h, color) call_of('f', x, y, w, h, color)
#define end_of() call_of('e', 0, 0, 0, 0, 0U)

/* The test backend: every call, in order. */
struct recorder
{
    struct call calls[16];
    lh_usize_t count;
    lh_draw_backend_t backend;
};

typedef struct recorder recorder_t;

lh_void
recorder_add(lh_ptr context, char what, const lh_math_rect_t *r, lh_u32_t color)
{
    struct recorder *self = (struct recorder *)context;
    struct call *c = &self->calls[self->count++];

    c->what = what;
    c->x = lh_math_rect_get_x(r);
    c->y = lh_math_rect_get_y(r);
    c->w = lh_math_rect_get_width(r);
    c->h = lh_math_rect_get_height(r);
    c->color = color;
}

lh_void
machine_recorder_begin(lh_ptr context, const lh_math_rect_t *damage)
{
    recorder_add(context, 'b', damage, 0U);
}

lh_void
machine_recorder_fill_rect(lh_ptr context, const lh_math_rect_t *r, lh_u32_t color)
{
    recorder_add(context, 'f', r, color);
}

lh_void
machine_recorder_end(lh_ptr context)
{
    const lh_math_rect_t none = machine_rect(0, 0, 0, 0);

    recorder_add(context, 'e', &none, 0U);
}

lh_void
machine_recorder_start(struct recorder *self)
{
    self->count = 0U;
    lh_draw_backend_init(&self->backend);
    lh_draw_backend_set_begin(&self->backend, machine_recorder_begin);
    lh_draw_backend_set_fill_rect(&self->backend, machine_recorder_fill_rect);
    lh_draw_backend_set_end(&self->backend, machine_recorder_end);
}

/*
 * A card at (10, 20): a chunk that only moves and clips to 8x8, a chunk of
 * its own background, a chunk of a child dot, a chunk that undoes the move
 * and the clip; then a separate square at (50, 50).
 */
lh_test_block_t
machine_record_scene(lh_void)
{
    lh_array_t target;
    lh_array_init(&target, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t area = machine_rect(0, 0, 8, 8);
    const lh_math_rect_t dot = machine_rect(1, 1, 2, 2);
    const lh_math_rect_t square = machine_rect(50, 50, 4, 4);
    const lh_math_rect_t spill = machine_rect(6, 6, 10, 10); /* runs out of the card */

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_CLIPS_CHILDREN);
    lh_draw_canvas_translate(&canvas, 10, 20);
    lh_draw_canvas_clip(&canvas, &area);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&canvas, &area, 0xFFFFFFFFU);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &dot, 0x000000FFU);
    lh_draw_canvas_fill_rect(&canvas, &spill, 0x00FF00FFU);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_unclip(&canvas);
    lh_draw_canvas_translate(&canvas, -10, -20);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&canvas, &square, 0xFF0000FFU);
    lh_draw_canvas_end_chunk(&canvas);

    const lh_byte_t *data = (const lh_byte_t *)lh_array_get_begin(&target);
    lh_test_block_t out = lh_test_block_from(data, lh_array_get_size(&target));
    lh_array_deinit(&target);
    return out;
}

lh_void
draw_machine_a_full_frame_hands_every_primitive_placed_and_clipped(lh_test_t *test)
{
    const lh_test_block_t list = machine_record_scene();
    struct recorder r;
    machine_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = machine_rect(0, 0, 100, 100);

    lh_test_require(test, lh_draw_machine_try_play(&machine, list.data, list.size, &screen));
    lh_test_check_items_eq(test, r.calls, r.count, struct call, begin_of(0, 0, 100, 100),
                           fill_of(10, 20, 8, 8, 0xFFFFFFFFU), fill_of(11, 21, 2, 2, 0x000000FFU),
                           fill_of(16, 26, 2, 2, 0x00FF00FFU), fill_of(50, 50, 4, 4, 0xFF0000FFU),
                           end_of());
}

lh_void
draw_machine_a_damaged_square_redraws_only_what_meets_it(lh_test_t *test)
{
    const lh_test_block_t list = machine_record_scene();
    struct recorder r;
    machine_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t damage = machine_rect(51, 51, 10, 10);

    /* The card's chunks are skipped; its move and clip are still undone. */
    lh_test_require(test, lh_draw_machine_try_play(&machine, list.data, list.size, &damage));
    lh_test_check_items_eq(test, r.calls, r.count, struct call, begin_of(51, 51, 10, 10),
                           fill_of(51, 51, 3, 3, 0xFF0000FFU), end_of());
}

lh_void
draw_machine_a_skipped_parent_still_moves_its_children(lh_test_t *test)
{
    const lh_test_block_t list = machine_record_scene();
    struct recorder r;
    machine_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t damage = machine_rect(11, 21, 1, 1); /* inside the dot only */

    /* The first chunk draws nothing, so its ink misses: it is skipped, but its
       translate and clip are applied, and the dot lands at (11, 21). */
    lh_test_require(test, lh_draw_machine_try_play(&machine, list.data, list.size, &damage));
    lh_test_check_items_eq(test, r.calls, r.count, struct call, begin_of(11, 21, 1, 1),
                           fill_of(11, 21, 1, 1, 0xFFFFFFFFU), fill_of(11, 21, 1, 1, 0x000000FFU),
                           end_of());
}

lh_void
draw_machine_a_broken_list_stops_but_still_ends_the_frame(lh_test_t *test)
{
    const lh_test_block_t list = machine_record_scene();
    struct recorder r;
    machine_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = machine_rect(0, 0, 100, 100);

    lh_test_check(test, !lh_draw_machine_try_play(&machine, list.data, list.size - 1U, &screen));
    lh_test_require_eq(test, r.count, 5U); /* begin, the three card fills, end: no square */
    lh_test_check_items_eq(test, &r.calls[0], 1U, struct call, begin_of(0, 0, 100, 100));
    lh_test_check_items_eq(test, &r.calls[4], 1U, struct call, end_of());

    lh_test_block_t bad_kind = list;
    bad_kind.data[LH_DRAW_CHUNK_HEADER_PACKED_SIZE] = 0U;
    r.count = 0U;
    lh_test_check(test, !lh_draw_machine_try_play(&machine, bad_kind.data, bad_kind.size, &screen));
    lh_test_check_items_eq(test, r.calls, r.count, struct call, begin_of(0, 0, 100, 100), end_of());
}

lh_void
draw_machine_an_empty_list_is_an_empty_frame(lh_test_t *test)
{
    struct recorder r;
    machine_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = machine_rect(0, 0, 10, 10);

    lh_test_check(test, lh_draw_machine_try_play(&machine, lh_null, 0U, &screen));
    lh_test_check_items_eq(test, r.calls, r.count, struct call, begin_of(0, 0, 10, 10), end_of());
}

lh_void
draw_machine_begin_and_end_are_optional_fill_rect_is_not(lh_test_t *test)
{
    const lh_test_block_t list = machine_record_scene();
    struct recorder r;
    machine_recorder_start(&r);
    lh_draw_backend_set_begin(&r.backend, lh_null);
    lh_draw_backend_set_end(&r.backend, lh_null);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = machine_rect(0, 0, 100, 100);

    lh_test_require(test, lh_draw_machine_try_play(&machine, list.data, list.size, &screen));
    lh_test_check_eq(test, r.count, 4u);

    lh_draw_backend_set_fill_rect(&r.backend, lh_null);
    r.count = 0U;
    lh_test_check(test, !lh_draw_machine_try_play(&machine, list.data, list.size, &screen));
    lh_test_check_eq(test, r.count, 0U);
    lh_test_check_death(test, lh_draw_machine_play(&machine, list.data, list.size, &screen));
}

lh_void
draw_machine_every_frame_starts_with_no_translate_and_no_clip(lh_test_t *test)
{
    lh_array_t target;
    lh_array_init(&target, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t area = machine_rect(0, 0, 2, 2);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_translate(&canvas, 5, 5);
    lh_draw_canvas_clip(&canvas, &area); /* left open on purpose */
    lh_draw_canvas_fill_rect(&canvas, &area, 1U);
    lh_draw_canvas_end_chunk(&canvas);
    const lh_byte_t *data = (const lh_byte_t *)lh_array_get_begin(&target);
    const lh_test_block_t list = lh_test_block_from(data, lh_array_get_size(&target));
    lh_array_deinit(&target);

    struct recorder r;

    machine_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = machine_rect(0, 0, 100, 100);
    lh_test_require(test, lh_draw_machine_try_play(&machine, list.data, list.size, &screen));
    r.count = 0U;
    lh_test_require(test, lh_draw_machine_try_play(&machine, list.data, list.size, &screen));
    lh_test_check_items_eq(test, r.calls, r.count, struct call, begin_of(0, 0, 100, 100),
                           fill_of(5, 5, 2, 2, 1U), end_of());
}

lh_void
draw_machine_setting_damage_updates_the_stored_rectangle(lh_test_t *test)
{
    struct recorder r;
    machine_recorder_start(&r);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t damage = machine_rect(4, 8, 32, 16);

    lh_draw_machine_set_damage(&machine, &damage);
    lh_test_check(test, lh_math_rect_eq(lh_draw_machine_get_damage(&machine), &damage));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_machine, a_full_frame_hands_every_primitive_placed_and_clipped),
    lh_test_entry_of(draw_machine, a_damaged_square_redraws_only_what_meets_it),
    lh_test_entry_of(draw_machine, a_skipped_parent_still_moves_its_children),
    lh_test_entry_of(draw_machine, a_broken_list_stops_but_still_ends_the_frame),
    lh_test_entry_of(draw_machine, an_empty_list_is_an_empty_frame),
    lh_test_entry_of(draw_machine, begin_and_end_are_optional_fill_rect_is_not),
    lh_test_entry_of(draw_machine, every_frame_starts_with_no_translate_and_no_clip),
    lh_test_entry_of(draw_machine, setting_damage_updates_the_stored_rectangle),
};

const lh_test_list_t lh_core_draw_machine_tests = lh_test_list_initializer(entries);
