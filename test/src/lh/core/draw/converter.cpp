/**
 * @file converter.cpp
 * @brief A colour converter between the machine and a backend.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/converter.h>

namespace
{

/* Adds the context's number to the colour; drops colour 0. */
lh_bool_t
add(lh_ptr context, lh_u32_t color, lh_u32_t *out)
{
    if (color == 0U)
    {
        return lh_bool_false;
    }
    *out = color + *static_cast<lh_u32_t *>(context);
    return lh_bool_true;
}

lh_void
fill(lh_ptr, const lh_math_rect_t *, lh_u32_t)
{
}

} // namespace

TEST(draw_converter, holds_its_call_and_the_next_backend)
{
    lh_draw_backend_t next;
    lh_draw_backend_init(&next);
    lh_draw_backend_set_fill_rect(&next, &fill);
    lh_u32_t step = 10U;
    int next_context = 0;
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, &add, &step, &next, &next_context);

    EXPECT_EQ(lh_draw_converter_get_convert(&converter), &add);
    EXPECT_EQ(lh_draw_converter_get_context(&converter), &step);
    EXPECT_EQ(lh_draw_converter_get_next(&converter), &next);
    EXPECT_EQ(lh_draw_converter_get_next_context(&converter), &next_context);
}

TEST(draw_converter, converts_through_its_call)
{
    lh_draw_backend_t next;
    lh_draw_backend_init(&next);
    lh_draw_backend_set_fill_rect(&next, &fill);
    lh_u32_t step = 10U;
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, &add, &step, &next, nullptr);
    lh_u32_t out = 0U;

    EXPECT_TRUE(lh_draw_converter_try_convert(&converter, 5U, &out));
    EXPECT_EQ(out, 15u);
    EXPECT_FALSE(lh_draw_converter_try_convert(&converter, 0U, &out));
    EXPECT_EQ(out, 15u);
}
