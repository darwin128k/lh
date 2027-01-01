/**
 * @file occlusion.c
 * @brief Drawing a frame's fills without the pixels later fills cover: the
 *        parts of one fill, and a frame drawn both ways, pixel for pixel.
 */

#include <string.h>

#include <lh/core/draw/occlusion.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

enum
{
    fills_max = 64
};

/* A frame: its fills in the order they are drawn. */
struct fills
{
    lh_draw_fill_t items[fills_max];
    lh_usize_t count;
};

typedef struct fills fills_t;

lh_math_rect_t
occlusion_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

lh_draw_fill_t
occlusion_fill(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h,
               lh_u32_t color)
{
    const lh_math_rect_t r = occlusion_rect(x, y, w, h);
    lh_draw_fill_t f;
    lh_draw_fill_init(&f, &r, color);
    return f;
}

/* @p what and the four numbers of @p r. */
lh_test_string_t
occlusion_text_of(char what, const lh_math_rect_t *r)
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

lh_usize_t
area(const lh_math_rect_t *r)
{
    return (lh_usize_t)(lh_math_rect_get_width(r) * lh_math_rect_get_height(r));
}

lh_usize_t
area_of_parts(const lh_math_rect_t *parts, lh_usize_t count)
{
    lh_usize_t total = 0U;
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        total += area(&parts[i]);
    }
    return total;
}

lh_usize_t
area_of_frame(const struct fills *frame)
{
    lh_usize_t total = 0U;
    for (lh_usize_t i = 0U; i < frame->count; ++i)
    {
        total += area(lh_draw_fill_get_rect(&frame->items[i]));
    }
    return total;
}

lh_void
add_fill(struct fills *frame, lh_draw_fill_t f)
{
    frame->items[frame->count++] = f;
}

/* Every call as text, a blank between two. */
lh_void
occlusion_log_call(lh_test_string_t *log, lh_test_string_t call)
{
    if (log->size != 0U)
    {
        lh_test_string_append_char(log, ' ');
    }
    lh_test_string_append_string(log, call);
}

/* The last backend: "b<damage>", "f<rect>", "e", and the area the fills cover. */
struct recorder
{
    lh_test_string_t calls;
    lh_usize_t covered;
    lh_draw_backend_t backend;
};

typedef struct recorder recorder_t;

lh_void
occlusion_recorder_begin(lh_ptr context, const lh_math_rect_t *damage)
{
    struct recorder *self = (struct recorder *)context;
    occlusion_log_call(&self->calls, occlusion_text_of('b', damage));
}

lh_void
occlusion_recorder_fill_rect(lh_ptr context, const lh_math_rect_t *r, lh_u32_t color)
{
    struct recorder *self = (struct recorder *)context;
    (lh_void) color;
    occlusion_log_call(&self->calls, occlusion_text_of('f', r));
    self->covered += area(r);
}

lh_void
occlusion_recorder_end(lh_ptr context)
{
    struct recorder *self = (struct recorder *)context;
    occlusion_log_call(&self->calls, lh_test_string_from("e"));
}

lh_void
occlusion_recorder_start(struct recorder *self)
{
    lh_test_string_clear(&self->calls);
    self->covered = 0U;
    lh_draw_backend_init(&self->backend);
    lh_draw_backend_set_begin(&self->backend, occlusion_recorder_begin);
    lh_draw_backend_set_fill_rect(&self->backend, occlusion_recorder_fill_rect);
    lh_draw_backend_set_end(&self->backend, occlusion_recorder_end);
}

/* The wall of cards the benches play: a background, then a shadow, a body, a
   title and an icon for each of twelve cards. */
struct fills
cards(lh_void)
{
    struct fills frame;
    frame.count = 0U;
    add_fill(&frame, occlusion_fill(0, 0, 480, 320, 0x202840FFU));
    for (lh_math_scalar_t row = 0; row < 3; ++row)
    {
        for (lh_math_scalar_t column = 0; column < 4; ++column)
        {
            const lh_math_scalar_t x = 8 + column * 118;
            const lh_math_scalar_t y = 8 + row * 104;
            add_fill(&frame, occlusion_fill(x + 2, y + 2, 110, 96, 0x000000FFU));
            add_fill(&frame, occlusion_fill(x, y, 110, 96, 0xE0E0E0FFU));
            add_fill(&frame, occlusion_fill(x, y, 110, 12, 0x2060C0FFU));
            add_fill(&frame, occlusion_fill(x + 6, y + 18, 16, 16, 0xE0C020FFU));
        }
    }
    return frame;
}

/* The next number of a fixed sequence: the same frame on every run. */
lh_u32_t
next(lh_u32_t *state)
{
    *state = *state * 1664525U + 1013904223U;
    return *state >> 8U;
}

/* A frame nobody chose: rectangles over a 64 x 48 screen, some reaching
   outside it, every third one translucent. */
struct fills
random_frame(lh_usize_t count)
{
    struct fills frame;
    frame.count = 0U;
    lh_u32_t state = 20261204U;
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        const lh_math_scalar_t x = (lh_math_scalar_t)(next(&state) % 72U) - 4;
        const lh_math_scalar_t y = (lh_math_scalar_t)(next(&state) % 56U) - 4;
        const lh_math_scalar_t w = (lh_math_scalar_t)(next(&state) % 40U) + 1;
        const lh_math_scalar_t h = (lh_math_scalar_t)(next(&state) % 30U) + 1;
        const lh_u32_t color =
            lh_draw_color_from_channels((lh_u8_t)next(&state), (lh_u8_t)next(&state),
                                        (lh_u8_t)next(&state), (i % 3U == 0U) ? 0x80U : 0xFFU);
        add_fill(&frame, occlusion_fill(x, y, w, h, color));
    }
    return frame;
}

/* The frame drawn fill by fill on one target and through the occlusion on
   another: the same bytes. */
lh_void
expect_same_picture(lh_test_t *test, const struct fills *frame, lh_usize_t capacity)
{
    enum
    {
        width = 64,
        height = 48,
        stride = width * LH_DRAW_COLOR_PACKED_SIZE
    };

    lh_byte_t plain[stride * height];
    lh_byte_t cut[stride * height];
    memset(plain, 0x11, sizeof(plain));
    memset(cut, 0x11, sizeof(cut));
    lh_draw_target_t plain_target;
    lh_draw_target_init(&plain_target, plain, width, height, stride);
    lh_draw_target_t cut_target;
    lh_draw_target_init(&cut_target, cut, width, height, stride);
    for (lh_usize_t i = 0U; i < frame->count; ++i)
    {
        const lh_draw_fill_t *f = &frame->items[i];
        lh_draw_target_fill_rect(&plain_target, lh_draw_fill_get_rect(f),
                                 lh_draw_fill_get_color(f));
    }
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_math_rect_t parts[32];

    lh_test_require(test, lh_draw_occlusion_try_play(&backend, &cut_target, frame->items,
                                                     frame->count, parts, capacity));
    lh_test_check_eq(test, memcmp(cut, plain, sizeof(cut)), 0);
}

lh_void
draw_occlusion_a_fill_nothing_covers_is_left_whole(lh_test_t *test)
{
    const lh_draw_fill_t frame[] = {occlusion_fill(0, 0, 32, 24, 0xFFFFFFFFU)};
    lh_math_rect_t out[4];

    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 0U, out, 4U),
        1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f0,0,32,24");
}

lh_void
draw_occlusion_cut_by_subtracts_a_cover_from_an_array_of_parts(lh_test_t *test)
{
    lh_math_rect_t parts[4];
    parts[0] = occlusion_rect(0, 0, 10, 10);
    parts[1] = occlusion_rect(20, 0, 10, 10);
    const lh_math_rect_t cover = occlusion_rect(4, 0, 6, 10);

    const lh_usize_t kept = lh_draw_occlusion_cut_by(parts, 2U, 4U, &cover);
    lh_test_require_eq(test, kept, 2U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &parts[0]), "f0,0,4,10");
    lh_test_check_string_eq(test, occlusion_text_of('f', &parts[1]), "f20,0,10,10");
}

lh_void
draw_occlusion_a_fill_under_an_opaque_one_keeps_the_strips_the_cover_misses(lh_test_t *test)
{
    /* A card's shadow lies two pixels right and below the card. */
    const lh_draw_fill_t frame[] = {occlusion_fill(12, 12, 110, 96, 0x000000FFU),
                                    occlusion_fill(10, 10, 110, 96, 0xE0E0E0FFU)};
    lh_math_rect_t out[4];

    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 0U, out, 4U),
        2U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f120,12,2,96");
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[1]), "f12,106,108,2");
    /* The card itself is drawn last: nothing covers it. */
    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 1U, out, 4U),
        1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f10,10,110,96");
}

lh_void
draw_occlusion_only_an_opaque_fill_after_it_hides_a_fill(lh_test_t *test)
{
    const lh_draw_fill_t frame[] = {
        occlusion_fill(0, 0, 32, 24, 0xFFFFFFFFU), /* 0: the background */
        occlusion_fill(0, 0, 32, 24, 0x00000080U), /* 1: a translucent wash over it */
        occlusion_fill(8, 0, 24, 24, 0x000000FFU), /* 2: an opaque panel */
        occlusion_fill(0, 0, 8, 8, 0x000000FFU)};  /* 3: an opaque square */
    lh_math_rect_t out[4];

    /* The background loses what the panel covers; the square takes too little
       of it to be worth a cut, and is painted over it instead. */
    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 0U, out, 4U),
        1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f0,0,8,24");
    /* The wash hides nothing, so nothing before it is cut by it — and it is
       itself cut by the panel, which covers three quarters of it. */
    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 1U, out, 4U),
        1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f0,0,8,24");
    /* The panel and the square do not meet. */
    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 2U, out, 4U),
        1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f8,0,24,24");
    /* The square is drawn last: no fill before it cuts it. */
    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 3U, out, 4U),
        1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f0,0,8,8");
}

lh_void
draw_occlusion_a_fill_hidden_whole_leaves_nothing(lh_test_t *test)
{
    /* A square under the background, and the same square drawn again on top. */
    const lh_draw_fill_t frame[] = {occlusion_fill(4, 4, 8, 8, 0xFFFFFFFFU),
                                    occlusion_fill(0, 0, 32, 24, 0xFFFFFFFFU),
                                    occlusion_fill(4, 4, 8, 8, 0xFFFFFFFFU)};
    lh_math_rect_t out[4];

    lh_test_check_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 0U, out, 4U),
        0U);
    lh_test_check_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 2U, out, 4U),
        1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f4,4,8,8");
    /* The square on top takes an eighth of the background: the cut is not
       worth the rows it costs, so the background is drawn whole. */
    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 1U, out, 4U),
        1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f0,0,32,24");
}

lh_void
draw_occlusion_a_fill_under_a_cover_keeps_four_strips(lh_test_t *test)
{
    /* The cover takes 64 of 100 pixels: left, right, above and below it. */
    const lh_draw_fill_t frame[] = {occlusion_fill(0, 0, 10, 10, 0xFFFFFFFFU),
                                    occlusion_fill(1, 1, 8, 8, 0xFFFFFFFFU)};
    lh_math_rect_t out[8];

    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 0U, out, 8U),
        4U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f0,0,1,10");
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[1]), "f9,0,1,10");
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[2]), "f1,0,8,1");
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[3]), "f1,9,8,1");
    lh_test_check_eq(test, area_of_parts(out, 4U), 36U);
}

lh_void
draw_occlusion_a_fill_under_several_covers_is_cut_piece_by_piece(lh_test_t *test)
{
    /* Two covers, each taking more than half of the fill: the first leaves the
       four strips around it, the second hides the top of two of them and all
       of the third. */
    const lh_draw_fill_t frame[] = {occlusion_fill(0, 0, 10, 10, 0xFFFFFFFFU),
                                    occlusion_fill(1, 1, 8, 8, 0xFFFFFFFFU),
                                    occlusion_fill(0, 0, 10, 6, 0xFFFFFFFFU)};
    lh_math_rect_t out[8];

    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 0U, out, 8U),
        3U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f0,6,1,4");
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[1]), "f9,6,1,4");
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[2]), "f1,9,8,1");
    lh_test_check_eq(test, area_of_parts(out, 3U), 16U);
}

lh_void
draw_occlusion_a_cover_that_takes_half_or_less_is_not_applied(lh_test_t *test)
{
    lh_math_rect_t out[4];

    /* An icon over a panel: the cut would cost more rows than pixels. */
    const lh_draw_fill_t small[] = {occlusion_fill(0, 0, 32, 24, 0xFFFFFFFFU),
                                    occlusion_fill(4, 4, 8, 8, 0xFFFFFFFFU)};
    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(small, sizeof(small) / sizeof(small[0]), 0U, out, 4U),
        1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f0,0,32,24");

    /* Exactly half is not more than half. */
    const lh_draw_fill_t half[] = {occlusion_fill(0, 0, 10, 10, 0xFFFFFFFFU),
                                   occlusion_fill(0, 0, 10, 5, 0xFFFFFFFFU)};
    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(half, sizeof(half) / sizeof(half[0]), 0U, out, 4U), 1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f0,0,10,10");

    /* A row more, and the cut pays. */
    const lh_draw_fill_t more[] = {occlusion_fill(0, 0, 10, 10, 0xFFFFFFFFU),
                                   occlusion_fill(0, 0, 10, 6, 0xFFFFFFFFU)};
    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(more, sizeof(more) / sizeof(more[0]), 0U, out, 4U), 1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f0,6,10,4");
}

lh_void
draw_occlusion_a_part_that_does_not_fit_the_room_stays_whole(lh_test_t *test)
{
    /* Two covers, each taking more than half of the fill: the first leaves one
       strip, the second would leave two pieces of it. */
    const lh_draw_fill_t frame[] = {occlusion_fill(0, 0, 32, 24, 0xFFFFFFFFU),
                                    occlusion_fill(0, 0, 18, 24, 0xFFFFFFFFU),
                                    occlusion_fill(6, 4, 26, 16, 0xFFFFFFFFU)};
    lh_math_rect_t out[2];

    /* Two rectangles of room: both cuts fit. */
    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 0U, out, 2U),
        2U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f18,0,14,4");
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[1]), "f18,20,14,4");
    /* One rectangle of room: the second cut does not fit, so the strip the
       first left stays whole. */
    lh_test_require_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 0U, out, 1U),
        1U);
    lh_test_check_string_eq(test, occlusion_text_of('f', &out[0]), "f18,0,14,24");
}

lh_void
draw_occlusion_nothing_is_left_of_an_empty_fill_or_past_the_end(lh_test_t *test)
{
    const lh_draw_fill_t frame[] = {occlusion_fill(0, 0, 0, 24, 0xFFFFFFFFU),
                                    occlusion_fill(0, 0, 32, 24, 0xFFFFFFFFU)};
    lh_math_rect_t out[4];

    lh_test_check_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 0U, out, 4U),
        0U);
    lh_test_check_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 2U, out, 4U),
        0U);
    lh_test_check_eq(
        test, lh_draw_occlusion_get_visible(frame, sizeof(frame) / sizeof(frame[0]), 1U, out, 0U),
        0U);
}

lh_void
draw_occlusion_more_than_half_is_tested_on_areas(lh_test_t *test)
{
    const lh_math_rect_t whole = occlusion_rect(0, 0, 10, 10);
    const lh_math_rect_t half = occlusion_rect(0, 0, 10, 5);
    const lh_math_rect_t more = occlusion_rect(0, 0, 10, 6);
    const lh_math_rect_t empty = occlusion_rect(0, 0, 0, 10);

    lh_test_check(test, !lh_draw_occlusion_is_more_than_half_of(&half, &whole));
    lh_test_check(test, lh_draw_occlusion_is_more_than_half_of(&more, &whole));
    lh_test_check(test, lh_draw_occlusion_is_more_than_half_of(&whole, &whole));
    lh_test_check(test, !lh_draw_occlusion_is_more_than_half_of(&empty, &whole));
    lh_test_check(test, !lh_draw_occlusion_is_more_than_half_of(&more, &empty));
}

lh_void
draw_occlusion_the_play_draws_each_fill_as_its_parts_in_the_order_of_the_frame(lh_test_t *test)
{
    const lh_draw_fill_t frame[] = {occlusion_fill(12, 12, 110, 96, 0x000000FFU),
                                    occlusion_fill(10, 10, 110, 96, 0xE0E0E0FFU)};
    struct recorder r;
    occlusion_recorder_start(&r);
    lh_math_rect_t parts[4];

    lh_test_require(test, lh_draw_occlusion_try_play(&r.backend, &r, frame,
                                                     sizeof(frame) / sizeof(frame[0]), parts, 4U));
    lh_test_check_string_eq(test, r.calls, "f120,12,2,96 f12,106,108,2 f10,10,110,96");
}

lh_void
draw_occlusion_the_play_covers_far_less_than_the_frame_holds(lh_test_t *test)
{
    const struct fills frame = cards();
    struct recorder r;
    occlusion_recorder_start(&r);
    lh_math_rect_t parts[32];

    lh_test_require(
        test, lh_draw_occlusion_try_play(&r.backend, &r, frame.items, frame.count, parts, 32U));
    /* The frame holds 2.77 screens; what is left of it is about two. */
    lh_test_check_lt(test, r.covered, (lh_usize_t)(480 * 320) * 2U);
    lh_test_check_lt(test, r.covered, area_of_frame(&frame));
}

lh_void
draw_occlusion_the_play_needs_a_complete_backend_and_room_for_a_part(lh_test_t *test)
{
    lh_draw_backend_t empty;
    lh_draw_backend_init(&empty);
    const lh_draw_fill_t frame[] = {occlusion_fill(0, 0, 32, 24, 0xFFFFFFFFU)};
    lh_math_rect_t parts[4];

    lh_test_check(test, !lh_draw_occlusion_try_play(&empty, lh_null, frame,
                                                    sizeof(frame) / sizeof(frame[0]), parts, 4U));

    struct recorder r;

    occlusion_recorder_start(&r);
    lh_test_check(test, !lh_draw_occlusion_try_play(&r.backend, &r, frame,
                                                    sizeof(frame) / sizeof(frame[0]), parts, 0U));
    lh_test_check_eq(test, r.calls.size, 0U);
    lh_test_check(test, lh_draw_occlusion_try_play(&r.backend, &r, lh_null, 0U, lh_null, 0U));
    lh_test_check_death(test, lh_draw_occlusion_play(&empty, lh_null, frame,
                                                     sizeof(frame) / sizeof(frame[0]), parts, 4U));
}

lh_void
draw_occlusion_the_frame_drawn_through_the_occlusion_is_the_same_picture(lh_test_t *test)
{
    const struct fills frame = random_frame(fills_max);

    expect_same_picture(test, &frame, 32U);
    expect_same_picture(test, &frame, 8U);
    expect_same_picture(test, &frame, 2U);
    expect_same_picture(test, &frame, 1U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_occlusion, a_fill_nothing_covers_is_left_whole),
    lh_test_entry_of(draw_occlusion, cut_by_subtracts_a_cover_from_an_array_of_parts),
    lh_test_entry_of(draw_occlusion, a_fill_under_an_opaque_one_keeps_the_strips_the_cover_misses),
    lh_test_entry_of(draw_occlusion, only_an_opaque_fill_after_it_hides_a_fill),
    lh_test_entry_of(draw_occlusion, a_fill_hidden_whole_leaves_nothing),
    lh_test_entry_of(draw_occlusion, a_fill_under_a_cover_keeps_four_strips),
    lh_test_entry_of(draw_occlusion, a_fill_under_several_covers_is_cut_piece_by_piece),
    lh_test_entry_of(draw_occlusion, a_cover_that_takes_half_or_less_is_not_applied),
    lh_test_entry_of(draw_occlusion, a_part_that_does_not_fit_the_room_stays_whole),
    lh_test_entry_of(draw_occlusion, nothing_is_left_of_an_empty_fill_or_past_the_end),
    lh_test_entry_of(draw_occlusion, more_than_half_is_tested_on_areas),
    lh_test_entry_of(draw_occlusion,
                     the_play_draws_each_fill_as_its_parts_in_the_order_of_the_frame),
    lh_test_entry_of(draw_occlusion, the_play_covers_far_less_than_the_frame_holds),
    lh_test_entry_of(draw_occlusion, the_play_needs_a_complete_backend_and_room_for_a_part),
    lh_test_entry_of(draw_occlusion, the_frame_drawn_through_the_occlusion_is_the_same_picture),
};

const lh_test_list_t lh_core_draw_occlusion_tests = lh_test_list_initializer(entries);
