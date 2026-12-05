/**
 * @file occlusion.cpp
 * @brief Drawing a frame's fills without the pixels later fills cover: the
 *        parts of one fill, and a frame drawn both ways, pixel for pixel.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/occlusion.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/expect/death.h>

#include <string>
#include <vector>

namespace
{

using bytes = std::vector<lh_byte_t>;
using fills = std::vector<lh_draw_fill_t>;

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

lh_draw_fill_t
fill(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h, lh_u32_t color)
{
    const lh_math_rect_t r = rect(x, y, w, h);
    lh_draw_fill_t f;
    lh_draw_fill_init(&f, &r, color);
    return f;
}

std::string
text(char what, const lh_math_rect_t *r)
{
    return std::string(1, what) + std::to_string(lh_math_rect_get_x(r)) + "," +
           std::to_string(lh_math_rect_get_y(r)) + "," + std::to_string(lh_math_rect_get_width(r)) +
           "," + std::to_string(lh_math_rect_get_height(r));
}

lh_usize_t
area(const lh_math_rect_t *r)
{
    return static_cast<lh_usize_t>(lh_math_rect_get_width(r) * lh_math_rect_get_height(r));
}

lh_usize_t
area(const fills &frame)
{
    lh_usize_t total = 0U;
    for (const lh_draw_fill_t &f : frame)
    {
        total += area(lh_draw_fill_get_rect(&f));
    }
    return total;
}

lh_usize_t
area(const lh_math_rect_t *parts, lh_usize_t count)
{
    lh_usize_t total = 0U;
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        total += area(&parts[i]);
    }
    return total;
}

/* Every call as text: "b<damage>", "f<rect>", "e"; the area the fills cover. */
struct recorder
{
    std::vector<std::string> calls;
    lh_usize_t covered = 0U;
    lh_draw_backend_t backend{};

    static lh_void
    begin(lh_ptr context, const lh_math_rect_t *damage)
    {
        static_cast<recorder *>(context)->calls.push_back(text('b', damage));
    }

    static lh_void
    fill_rect(lh_ptr context, const lh_math_rect_t *r, lh_u32_t)
    {
        recorder *self = static_cast<recorder *>(context);
        self->calls.push_back(text('f', r));
        self->covered += area(r);
    }

    static lh_void
    end(lh_ptr context)
    {
        static_cast<recorder *>(context)->calls.push_back("e");
    }

    recorder()
    {
        lh_draw_backend_init(&backend);
        lh_draw_backend_set_begin(&backend, &recorder::begin);
        lh_draw_backend_set_fill_rect(&backend, &recorder::fill_rect);
        lh_draw_backend_set_end(&backend, &recorder::end);
    }
};

/* The wall of cards the benches play: a background, then a shadow, a body, a
   title and an icon for each of twelve cards. */
fills
cards()
{
    fills frame = {fill(0, 0, 480, 320, 0x202840FFU)};
    for (lh_math_scalar_t row = 0; row < 3; ++row)
    {
        for (lh_math_scalar_t column = 0; column < 4; ++column)
        {
            const lh_math_scalar_t x = 8 + column * 118;
            const lh_math_scalar_t y = 8 + row * 104;
            frame.push_back(fill(x + 2, y + 2, 110, 96, 0x000000FFU));
            frame.push_back(fill(x, y, 110, 96, 0xE0E0E0FFU));
            frame.push_back(fill(x, y, 110, 12, 0x2060C0FFU));
            frame.push_back(fill(x + 6, y + 18, 16, 16, 0xE0C020FFU));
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
fills
random_frame(lh_usize_t count)
{
    fills frame;
    lh_u32_t state = 20261204U;
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        const lh_math_scalar_t x = static_cast<lh_math_scalar_t>(next(&state) % 72U) - 4;
        const lh_math_scalar_t y = static_cast<lh_math_scalar_t>(next(&state) % 56U) - 4;
        const lh_math_scalar_t w = static_cast<lh_math_scalar_t>(next(&state) % 40U) + 1;
        const lh_math_scalar_t h = static_cast<lh_math_scalar_t>(next(&state) % 30U) + 1;
        const lh_u32_t color = lh_draw_color_from_channels(
            static_cast<lh_u8_t>(next(&state)), static_cast<lh_u8_t>(next(&state)),
            static_cast<lh_u8_t>(next(&state)), (i % 3U == 0U) ? 0x80U : 0xFFU);
        frame.push_back(fill(x, y, w, h, color));
    }
    return frame;
}

/* The frame drawn fill by fill on one target and through the occlusion on
   another: the same bytes. */
void
expect_same_picture(const fills &frame, lh_usize_t capacity)
{
    const lh_math_scalar_t width = 64;
    const lh_math_scalar_t height = 48;
    const lh_usize_t stride = static_cast<lh_usize_t>(width) * LH_DRAW_COLOR_PACKED_SIZE;
    bytes plain(stride * static_cast<lh_usize_t>(height), 0x11U);
    bytes cut(plain);
    lh_draw_target_t plain_target;
    lh_draw_target_init(&plain_target, plain.data(), width, height, stride);
    lh_draw_target_t cut_target;
    lh_draw_target_init(&cut_target, cut.data(), width, height, stride);
    for (const lh_draw_fill_t &f : frame)
    {
        lh_draw_target_fill_rect(&plain_target, lh_draw_fill_get_rect(&f),
                                 lh_draw_fill_get_color(&f));
    }
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    std::vector<lh_math_rect_t> parts(capacity);

    ASSERT_TRUE(lh_draw_occlusion_try_play(&backend, &cut_target, frame.data(), frame.size(),
                                           parts.data(), capacity));
    EXPECT_EQ(cut, plain);
}

} // namespace

TEST(draw_occlusion, a_fill_nothing_covers_is_left_whole)
{
    const fills frame = {fill(0, 0, 32, 24, 0xFFFFFFFFU)};
    lh_math_rect_t out[4];

    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 0U, out, 4U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f0,0,32,24");
}

TEST(draw_occlusion, cut_by_subtracts_a_cover_from_an_array_of_parts)
{
    lh_math_rect_t parts[4];
    parts[0] = rect(0, 0, 10, 10);
    parts[1] = rect(20, 0, 10, 10);
    const lh_math_rect_t cover = rect(4, 0, 6, 10);

    const lh_usize_t kept = lh_draw_occlusion_cut_by(parts, 2U, 4U, &cover);
    ASSERT_EQ(kept, 2U);
    EXPECT_EQ(text('f', &parts[0]), "f0,0,4,10");
    EXPECT_EQ(text('f', &parts[1]), "f20,0,10,10");
}

TEST(draw_occlusion, a_fill_under_an_opaque_one_keeps_the_strips_the_cover_misses)
{
    /* A card's shadow lies two pixels right and below the card. */
    const fills frame = {fill(12, 12, 110, 96, 0x000000FFU), fill(10, 10, 110, 96, 0xE0E0E0FFU)};
    lh_math_rect_t out[4];

    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 0U, out, 4U), 2U);
    EXPECT_EQ(text('f', &out[0]), "f120,12,2,96");
    EXPECT_EQ(text('f', &out[1]), "f12,106,108,2");
    /* The card itself is drawn last: nothing covers it. */
    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 1U, out, 4U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f10,10,110,96");
}

TEST(draw_occlusion, only_an_opaque_fill_after_it_hides_a_fill)
{
    const fills frame = {fill(0, 0, 32, 24, 0xFFFFFFFFU), /* 0: the background */
                         fill(0, 0, 32, 24, 0x00000080U), /* 1: a translucent wash over it */
                         fill(8, 0, 24, 24, 0x000000FFU), /* 2: an opaque panel */
                         fill(0, 0, 8, 8, 0x000000FFU)};  /* 3: an opaque square */
    lh_math_rect_t out[4];

    /* The background loses what the panel covers; the square takes too little
       of it to be worth a cut, and is painted over it instead. */
    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 0U, out, 4U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f0,0,8,24");
    /* The wash hides nothing, so nothing before it is cut by it — and it is
       itself cut by the panel, which covers three quarters of it. */
    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 1U, out, 4U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f0,0,8,24");
    /* The panel and the square do not meet. */
    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 2U, out, 4U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f8,0,24,24");
    /* The square is drawn last: no fill before it cuts it. */
    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 3U, out, 4U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f0,0,8,8");
}

TEST(draw_occlusion, a_fill_hidden_whole_leaves_nothing)
{
    /* A square under the background, and the same square drawn again on top. */
    const fills frame = {fill(4, 4, 8, 8, 0xFFFFFFFFU), fill(0, 0, 32, 24, 0xFFFFFFFFU),
                         fill(4, 4, 8, 8, 0xFFFFFFFFU)};
    lh_math_rect_t out[4];

    EXPECT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 0U, out, 4U), 0U);
    EXPECT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 2U, out, 4U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f4,4,8,8");
    /* The square on top takes an eighth of the background: the cut is not
       worth the rows it costs, so the background is drawn whole. */
    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 1U, out, 4U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f0,0,32,24");
}

TEST(draw_occlusion, a_fill_under_a_cover_keeps_four_strips)
{
    /* The cover takes 64 of 100 pixels: left, right, above and below it. */
    const fills frame = {fill(0, 0, 10, 10, 0xFFFFFFFFU), fill(1, 1, 8, 8, 0xFFFFFFFFU)};
    lh_math_rect_t out[8];

    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 0U, out, 8U), 4U);
    EXPECT_EQ(text('f', &out[0]), "f0,0,1,10");
    EXPECT_EQ(text('f', &out[1]), "f9,0,1,10");
    EXPECT_EQ(text('f', &out[2]), "f1,0,8,1");
    EXPECT_EQ(text('f', &out[3]), "f1,9,8,1");
    EXPECT_EQ(area(out, 4U), 36U);
}

TEST(draw_occlusion, a_fill_under_several_covers_is_cut_piece_by_piece)
{
    /* Two covers, each taking more than half of the fill: the first leaves the
       four strips around it, the second hides the top of two of them and all
       of the third. */
    const fills frame = {fill(0, 0, 10, 10, 0xFFFFFFFFU), fill(1, 1, 8, 8, 0xFFFFFFFFU),
                         fill(0, 0, 10, 6, 0xFFFFFFFFU)};
    lh_math_rect_t out[8];

    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 0U, out, 8U), 3U);
    EXPECT_EQ(text('f', &out[0]), "f0,6,1,4");
    EXPECT_EQ(text('f', &out[1]), "f9,6,1,4");
    EXPECT_EQ(text('f', &out[2]), "f1,9,8,1");
    EXPECT_EQ(area(out, 3U), 16U);
}

TEST(draw_occlusion, a_cover_that_takes_half_or_less_is_not_applied)
{
    lh_math_rect_t out[4];

    /* An icon over a panel: the cut would cost more rows than pixels. */
    const fills small = {fill(0, 0, 32, 24, 0xFFFFFFFFU), fill(4, 4, 8, 8, 0xFFFFFFFFU)};
    ASSERT_EQ(lh_draw_occlusion_get_visible(small.data(), small.size(), 0U, out, 4U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f0,0,32,24");

    /* Exactly half is not more than half. */
    const fills half = {fill(0, 0, 10, 10, 0xFFFFFFFFU), fill(0, 0, 10, 5, 0xFFFFFFFFU)};
    ASSERT_EQ(lh_draw_occlusion_get_visible(half.data(), half.size(), 0U, out, 4U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f0,0,10,10");

    /* A row more, and the cut pays. */
    const fills more = {fill(0, 0, 10, 10, 0xFFFFFFFFU), fill(0, 0, 10, 6, 0xFFFFFFFFU)};
    ASSERT_EQ(lh_draw_occlusion_get_visible(more.data(), more.size(), 0U, out, 4U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f0,6,10,4");
}

TEST(draw_occlusion, a_part_that_does_not_fit_the_room_stays_whole)
{
    /* Two covers, each taking more than half of the fill: the first leaves one
       strip, the second would leave two pieces of it. */
    const fills frame = {fill(0, 0, 32, 24, 0xFFFFFFFFU), fill(0, 0, 18, 24, 0xFFFFFFFFU),
                         fill(6, 4, 26, 16, 0xFFFFFFFFU)};
    lh_math_rect_t out[2];

    /* Two rectangles of room: both cuts fit. */
    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 0U, out, 2U), 2U);
    EXPECT_EQ(text('f', &out[0]), "f18,0,14,4");
    EXPECT_EQ(text('f', &out[1]), "f18,20,14,4");
    /* One rectangle of room: the second cut does not fit, so the strip the
       first left stays whole. */
    ASSERT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 0U, out, 1U), 1U);
    EXPECT_EQ(text('f', &out[0]), "f18,0,14,24");
}

TEST(draw_occlusion, nothing_is_left_of_an_empty_fill_or_past_the_end)
{
    const fills frame = {fill(0, 0, 0, 24, 0xFFFFFFFFU), fill(0, 0, 32, 24, 0xFFFFFFFFU)};
    lh_math_rect_t out[4];

    EXPECT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 0U, out, 4U), 0U);
    EXPECT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 2U, out, 4U), 0U);
    EXPECT_EQ(lh_draw_occlusion_get_visible(frame.data(), frame.size(), 1U, out, 0U), 0U);
}

TEST(draw_occlusion, more_than_half_is_tested_on_areas)
{
    const lh_math_rect_t whole = rect(0, 0, 10, 10);
    const lh_math_rect_t half = rect(0, 0, 10, 5);
    const lh_math_rect_t more = rect(0, 0, 10, 6);
    const lh_math_rect_t empty = rect(0, 0, 0, 10);

    EXPECT_FALSE(lh_draw_occlusion_is_more_than_half_of(&half, &whole));
    EXPECT_TRUE(lh_draw_occlusion_is_more_than_half_of(&more, &whole));
    EXPECT_TRUE(lh_draw_occlusion_is_more_than_half_of(&whole, &whole));
    EXPECT_FALSE(lh_draw_occlusion_is_more_than_half_of(&empty, &whole));
    EXPECT_FALSE(lh_draw_occlusion_is_more_than_half_of(&more, &empty));
}

TEST(draw_occlusion, the_play_draws_each_fill_as_its_parts_in_the_order_of_the_frame)
{
    const fills frame = {fill(12, 12, 110, 96, 0x000000FFU), fill(10, 10, 110, 96, 0xE0E0E0FFU)};
    recorder r;
    lh_math_rect_t parts[4];

    ASSERT_TRUE(lh_draw_occlusion_try_play(&r.backend, &r, frame.data(), frame.size(), parts, 4U));
    EXPECT_EQ(r.calls,
              (std::vector<std::string>{"f120,12,2,96", "f12,106,108,2", "f10,10,110,96"}));
}

TEST(draw_occlusion, the_play_covers_far_less_than_the_frame_holds)
{
    const fills frame = cards();
    recorder r;
    lh_math_rect_t parts[32];

    ASSERT_TRUE(lh_draw_occlusion_try_play(&r.backend, &r, frame.data(), frame.size(), parts, 32U));
    /* The frame holds 2.77 screens; what is left of it is about two. */
    EXPECT_LT(r.covered, static_cast<lh_usize_t>(480 * 320) * 2U);
    EXPECT_LT(r.covered, area(frame));
}

TEST(draw_occlusion, the_play_needs_a_complete_backend_and_room_for_a_part)
{
    lh_draw_backend_t empty;
    lh_draw_backend_init(&empty);
    const fills frame = {fill(0, 0, 32, 24, 0xFFFFFFFFU)};
    lh_math_rect_t parts[4];

    EXPECT_FALSE(
        lh_draw_occlusion_try_play(&empty, nullptr, frame.data(), frame.size(), parts, 4U));

    recorder r;
    EXPECT_FALSE(lh_draw_occlusion_try_play(&r.backend, &r, frame.data(), frame.size(), parts, 0U));
    EXPECT_TRUE(r.calls.empty());
    EXPECT_TRUE(lh_draw_occlusion_try_play(&r.backend, &r, nullptr, 0U, nullptr, 0U));
    LH_EXPECT_CHECK_DEATH(
        lh_draw_occlusion_play(&empty, nullptr, frame.data(), frame.size(), parts, 4U));
}

TEST(draw_occlusion, the_frame_drawn_through_the_occlusion_is_the_same_picture)
{
    const fills frame = random_frame(64U);

    expect_same_picture(frame, 32U);
    expect_same_picture(frame, 8U);
    expect_same_picture(frame, 2U);
    expect_same_picture(frame, 1U);
}
