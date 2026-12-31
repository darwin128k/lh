/**
 * @file backend.cpp
 * @brief The contract under the machine.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/backend.h>

namespace
{

lh_void
fill(lh_ptr, const lh_math_rect_t *, lh_u32_t)
{
}

lh_void
begin(lh_ptr, const lh_math_rect_t *)
{
}

lh_void
end(lh_ptr)
{
}

} // namespace

TEST(draw_backend, starts_empty_and_needs_only_fill_rect)
{
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);

    EXPECT_EQ(lh_draw_backend_get_begin(&backend), nullptr);
    EXPECT_EQ(lh_draw_backend_get_fill_rect(&backend), nullptr);
    EXPECT_EQ(lh_draw_backend_get_end(&backend), nullptr);
    EXPECT_FALSE(lh_draw_backend_is_complete(&backend));

    lh_draw_backend_set_begin(&backend, &begin);
    lh_draw_backend_set_end(&backend, &end);
    EXPECT_FALSE(lh_draw_backend_is_complete(&backend));
    lh_draw_backend_set_fill_rect(&backend, &fill);
    EXPECT_TRUE(lh_draw_backend_is_complete(&backend));
    EXPECT_EQ(lh_draw_backend_get_begin(&backend), &begin);
    EXPECT_EQ(lh_draw_backend_get_end(&backend), &end);
}

namespace
{

/* What the calling bricks passed on, to check they reach the slots. */
struct seen
{
    int begins = 0;
    int fills = 0;
    int ends = 0;
    lh_u32_t color = 0U;
};

lh_void
count_begin(lh_ptr context, const lh_math_rect_t *)
{
    ++static_cast<seen *>(context)->begins;
}

lh_void
count_fill(lh_ptr context, const lh_math_rect_t *, lh_u32_t color)
{
    ++static_cast<seen *>(context)->fills;
    static_cast<seen *>(context)->color = color;
}

lh_void
count_end(lh_ptr context)
{
    ++static_cast<seen *>(context)->ends;
}

} // namespace

TEST(draw_backend, calls_its_slots_and_skips_the_empty_optional_ones)
{
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, &count_fill);
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, 1, 1);
    seen s;

    lh_draw_backend_begin(&backend, &s, &rect);
    lh_draw_backend_fill_rect(&backend, &s, &rect, 7U);
    lh_draw_backend_end(&backend, &s);
    EXPECT_EQ(s.begins, 0);
    EXPECT_EQ(s.fills, 1);
    EXPECT_EQ(s.color, 7u);
    EXPECT_EQ(s.ends, 0);

    lh_draw_backend_set_begin(&backend, &count_begin);
    lh_draw_backend_set_end(&backend, &count_end);
    lh_draw_backend_begin(&backend, &s, &rect);
    lh_draw_backend_end(&backend, &s);
    EXPECT_EQ(s.begins, 1);
    EXPECT_EQ(s.ends, 1);
}
