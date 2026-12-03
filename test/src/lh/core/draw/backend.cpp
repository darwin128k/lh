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
