/**
 * @file shape.c
 * @brief Tests for the shape an X window is given out of its pixels.
 */

#include <lh/os/window/surface.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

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
typedef struct lh_os_system_posix_xrectangle lh_os_system_posix_xrectangle_t;

lh_usize_t
lh_os_system_posix_shape_rows(lh_os_system_posix_xrectangle_t *rows, lh_usize_t capacity,
                              const lh_os_window_surface_t *surface);

/* The rectangles of a picture of 5 by 6 pixels, drawn with '#' for what is seen. */
lh_usize_t
rows_of(const char *picture, lh_os_system_posix_xrectangle_t *rows, lh_usize_t capacity)
{
    lh_byte_t pixels[5 * 6 * 4] = {0};
    lh_os_window_surface_t surface;

    for (int i = 0; i < 5 * 6; ++i)
    {
        pixels[i * 4 + 3] = picture[i] == '#' ? 0x01U : 0x00U;
    }
    lh_os_window_surface_init(lh_addr_of(surface), pixels, 5U, 6U, 5U * 4U);
    return lh_os_system_posix_shape_rows(rows, capacity, lh_addr_of(surface));
}

lh_void
os_system_posix_shape_equal_rows_share_a_rectangle_and_gaps_make_two(lh_test_t *test)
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
    lh_os_system_posix_xrectangle_t rows[8] = {0};

    /* Counted with nowhere to put them. */
    lh_test_require_eq(test, rows_of(picture, lh_null, 0U), 6U);
    lh_test_require_eq(test, rows_of(picture, rows, 8U), 6U);
    for (int i = 0; i < 6; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, rows[i].x, want[i].x);
        lh_test_check_eq(test, rows[i].y, want[i].y);
        lh_test_check_eq(test, rows[i].width, want[i].width);
        lh_test_check_eq(test, rows[i].height, want[i].height);
    }
}

lh_void
os_system_posix_shape_nothing_past_the_capacity_is_written(lh_test_t *test)
{
    const char *picture = " ### "
                          "## ##"
                          "## ##"
                          "#####"
                          "#####"
                          "#####";
    lh_os_system_posix_xrectangle_t rows[3] = {0};

    rows[2].x = 77;
    lh_test_check_eq(test, rows_of(picture, rows, 2U), 6U);
    lh_test_check_eq(test, rows[1].width, 2U);
    lh_test_check_eq(test, rows[1].height, 1U);
    lh_test_check_eq(test, rows[2].x, 77);
}

lh_void
os_system_posix_shape_a_transparent_picture_has_none(lh_test_t *test)
{
    lh_test_check_eq(test, rows_of("                              ", lh_null, 0U), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_system_posix_shape, equal_rows_share_a_rectangle_and_gaps_make_two),
    lh_test_entry_of(os_system_posix_shape, nothing_past_the_capacity_is_written),
    lh_test_entry_of(os_system_posix_shape, a_transparent_picture_has_none),
};

const lh_test_list_t lh_os_system_posix_shape_tests = lh_test_list_initializer(entries);
