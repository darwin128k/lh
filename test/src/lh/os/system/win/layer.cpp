/**
 * @file layer.cpp
 * @brief Tests for the pixels of a translucent window as Windows takes them.
 *
 * No window is needed: what is checked is that the copied part of a surface comes out
 * B, G, R, A and premultiplied, and that the rest stays as it was.
 */

#include <gtest/gtest.h>

#include <lh/os/window/surface.h>

/* Backend-private (src/lh/os/system/win/window/layer.h), so declared here: the test
   includes only the public tree. Handles are pointers. */
struct lh_os_system_win_layer
{
    lh_ptr dc;
    lh_ptr bitmap;
    lh_ptr previous;
    lh_byte_t *pixels;
    int width;
    int height;
};
typedef struct lh_os_system_win_layer lh_os_system_win_layer_t;

extern "C" lh_bool_t
lh_os_system_win_layer_try_resize(lh_os_system_win_layer_t *self, int width, int height);
extern "C" lh_void
lh_os_system_win_layer_copy(lh_os_system_win_layer_t *self, const lh_os_window_surface_t *surface,
                            int x0, int y0, int x1, int y1);
extern "C" lh_void
lh_os_system_win_layer_deinit(lh_os_system_win_layer_t *self);

namespace
{

TEST(os_system_win_layer, a_copied_part_is_premultiplied_and_the_rest_is_kept)
{
    /* clang-format off */
    const lh_byte_t pixels[2 * 2 * 4] = {
        0xFF, 0x00, 0x00, 0x80, 0x10, 0x20, 0x30, 0xFF,
        0x10, 0x20, 0x30, 0x00, 0x00, 0x00, 0xFF, 0xFF,
    };
    /* clang-format on */
    lh_os_window_surface_t surface;
    lh_os_system_win_layer_t layer{};

    lh_os_window_surface_init(lh_addr_of(surface), pixels, 2U, 2U, 8U);
    ASSERT_EQ(lh_os_system_win_layer_try_resize(lh_addr_of(layer), 2, 2), lh_bool_true);
    lh_os_system_win_layer_copy(lh_addr_of(layer), lh_addr_of(surface), 0, 0, 1, 2);
    EXPECT_EQ(layer.pixels[0], 0x00U);
    EXPECT_EQ(layer.pixels[2], 0x80U) << "red is third, and half of itself";
    EXPECT_EQ(layer.pixels[3], 0x80U);
    EXPECT_EQ(layer.pixels[7], 0x00U) << "the second column was not asked for";
    EXPECT_EQ(layer.pixels[8], 0x00U) << "a transparent pixel has no colour";

    const lh_byte_t *before = layer.pixels;

    ASSERT_EQ(lh_os_system_win_layer_try_resize(lh_addr_of(layer), 2, 2), lh_bool_true);
    EXPECT_EQ(layer.pixels, before) << "the same size keeps the pixels";
    EXPECT_EQ(layer.pixels[2], 0x80U);
    ASSERT_EQ(lh_os_system_win_layer_try_resize(lh_addr_of(layer), 3, 1), lh_bool_true);
    EXPECT_EQ(layer.pixels[2], 0x00U) << "a new size starts transparent";
    lh_os_system_win_layer_deinit(lh_addr_of(layer));
    EXPECT_EQ(layer.bitmap, nullptr);
}

} // namespace
