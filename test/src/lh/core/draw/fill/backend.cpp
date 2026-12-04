/**
 * @file backend.cpp
 * @brief A backend that keeps the fills of a frame in an array.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/fill/backend.h>

namespace
{

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

} // namespace

TEST(draw_fill_backend, begin_empties_and_fill_rect_appends_in_order)
{
    lh_array_t fills;
    lh_array_init(&fills, sizeof(lh_draw_fill_t));
    lh_draw_backend_t backend;
    lh_draw_fill_backend_init(&backend);

    EXPECT_TRUE(lh_draw_backend_is_complete(&backend));
    EXPECT_EQ(lh_draw_backend_get_end(&backend), nullptr);

    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_rect_t a = rect(1, 2, 3, 4);
    const lh_math_rect_t b = rect(5, 6, 7, 8);
    lh_draw_backend_begin(&backend, &fills, &screen);
    lh_draw_backend_fill_rect(&backend, &fills, &a, 0xAU);
    lh_draw_backend_fill_rect(&backend, &fills, &b, 0xBU);
    ASSERT_EQ(lh_array_get_size(&fills), 2u);
    const auto *kept = static_cast<const lh_draw_fill_t *>(lh_array_get_begin(&fills));
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_fill_get_rect(&kept[0]), &a));
    EXPECT_EQ(lh_draw_fill_get_color(&kept[0]), 0xAu);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_fill_get_rect(&kept[1]), &b));
    EXPECT_EQ(lh_draw_fill_get_color(&kept[1]), 0xBu);

    lh_draw_backend_begin(&backend, &fills, &screen); /* the next frame */
    EXPECT_EQ(lh_array_get_size(&fills), 0u);
    lh_array_deinit(&fills);
}
