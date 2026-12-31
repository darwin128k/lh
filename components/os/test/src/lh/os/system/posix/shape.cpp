/**
 * @file shape.cpp
 * @brief Tests for the shape an X window is given out of its pixels.
 */

#include <gtest/gtest.h>

#include <lh/os/window/surface.h>

/* Backend-private (src/lh/os/system/posix/window/shape.h), so declared here: the test
   includes only the public tree. */
struct lh_os_system_posix_xrectangle
{
    short x;
    short y;
    unsigned short width;
    unsigned short height;
};
typedef struct lh_os_system_posix_xrectangle lh_os_system_posix_xrectangle_t;

extern "C" lh_usize_t
lh_os_system_posix_shape_rows(lh_os_system_posix_xrectangle_t *rows, lh_usize_t capacity,
                              const lh_os_window_surface_t *surface);

namespace
{

/* The rectangles of a picture of 5 by 6 pixels, drawn with '#' for what is seen. */
lh_usize_t
rows_of(const char *picture, lh_os_system_posix_xrectangle_t *rows, lh_usize_t capacity)
{
    lh_byte_t pixels[5 * 6 * 4] = {};
    lh_os_window_surface_t surface;

    for (int i = 0; i < 5 * 6; ++i)
    {
        pixels[i * 4 + 3] = picture[i] == '#' ? 0x01U : 0x00U;
    }
    lh_os_window_surface_init(lh_addr_of(surface), pixels, 5U, 6U, 5U * 4U);
    return lh_os_system_posix_shape_rows(rows, capacity, lh_addr_of(surface));
}

TEST(os_system_posix_shape, equal_rows_share_a_rectangle_and_gaps_make_two)
{
    const char *picture = " ### "
                          " ### "
                          "     "
                          " ### "
                          "## ##"
                          "## ##";
    const lh_os_system_posix_xrectangle_t want[] = {
        {1, 0, 3, 2}, {1, 3, 3, 1}, {0, 4, 2, 1}, {3, 4, 2, 1}, {0, 5, 2, 1}, {3, 5, 2, 1},
    };
    lh_os_system_posix_xrectangle_t rows[8] = {};

    ASSERT_EQ(rows_of(picture, nullptr, 0U), 6U) << "counted with nowhere to put them";
    ASSERT_EQ(rows_of(picture, rows, 8U), 6U);
    for (int i = 0; i < 6; ++i)
    {
        EXPECT_EQ(rows[i].x, want[i].x) << i;
        EXPECT_EQ(rows[i].y, want[i].y) << i;
        EXPECT_EQ(rows[i].width, want[i].width) << i;
        EXPECT_EQ(rows[i].height, want[i].height) << i;
    }
}

TEST(os_system_posix_shape, nothing_past_the_capacity_is_written)
{
    const char *picture = " ### "
                          "## ##"
                          "## ##"
                          "#####"
                          "#####"
                          "#####";
    lh_os_system_posix_xrectangle_t rows[3] = {};

    rows[2].x = 77;
    EXPECT_EQ(rows_of(picture, rows, 2U), 6U);
    EXPECT_EQ(rows[1].width, 2U);
    EXPECT_EQ(rows[1].height, 1U);
    EXPECT_EQ(rows[2].x, 77);
}

TEST(os_system_posix_shape, a_transparent_picture_has_none)
{
    EXPECT_EQ(rows_of("                              ", nullptr, 0U), 0U);
}

} // namespace
