/**
 * @file layer.c
 * @brief Tests for the pixels of a translucent window as Windows takes them.
 *
 * No window is needed: what is checked is that the copied part of a surface comes out
 * B, G, R, A and premultiplied, and that the rest stays as it was.
 */

#include <lh/os/window/surface.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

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
typedef struct lh_os_system_win_layer lh_os_system_win_layer_t;

lh_bool_t
lh_os_system_win_layer_try_resize(lh_os_system_win_layer_t *self, int width, int height);
lh_void
lh_os_system_win_layer_copy(lh_os_system_win_layer_t *self, const lh_os_window_surface_t *surface,
                            int x0, int y0, int x1, int y1);
lh_void
lh_os_system_win_layer_deinit(lh_os_system_win_layer_t *self);

lh_void
os_system_win_layer_a_copied_part_is_premultiplied_and_the_rest_is_kept(lh_test_t *test)
{
    /* clang-format off */
    const lh_byte_t pixels[2 * 2 * 4] = {
        0xFF, 0x00, 0x00, 0x80, 0x10, 0x20, 0x30, 0xFF,
        0x10, 0x20, 0x30, 0x00, 0x00, 0x00, 0xFF, 0xFF,
    };
    /* clang-format on */
    lh_os_window_surface_t surface;
    lh_os_system_win_layer_t layer = {0};

    lh_os_window_surface_init(lh_addr_of(surface), pixels, 2U, 2U, 8U);
    lh_test_require_eq(test, lh_os_system_win_layer_try_resize(lh_addr_of(layer), 2, 2),
                       lh_bool_true);
    lh_os_system_win_layer_copy(lh_addr_of(layer), lh_addr_of(surface), 0, 0, 1, 2);
    lh_test_check_eq(test, layer.pixels[0], 0x00U);
    /* Red is third, and half of itself. */
    lh_test_check_eq(test, layer.pixels[2], 0x80U);
    lh_test_check_eq(test, layer.pixels[3], 0x80U);
    /* The second column was not asked for. */
    lh_test_check_eq(test, layer.pixels[7], 0x00U);
    /* A transparent pixel has no colour. */
    lh_test_check_eq(test, layer.pixels[8], 0x00U);

    const lh_byte_t *before = layer.pixels;

    lh_test_require_eq(test, lh_os_system_win_layer_try_resize(lh_addr_of(layer), 2, 2),
                       lh_bool_true);
    /* The same size keeps the pixels. */
    lh_test_check_eq(test, layer.pixels, before);
    lh_test_check_eq(test, layer.pixels[2], 0x80U);
    lh_test_require_eq(test, lh_os_system_win_layer_try_resize(lh_addr_of(layer), 3, 1),
                       lh_bool_true);
    /* A new size starts transparent. */
    lh_test_check_eq(test, layer.pixels[2], 0x00U);
    lh_os_system_win_layer_deinit(lh_addr_of(layer));
    lh_test_check_eq(test, layer.bitmap, lh_null);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_system_win_layer, a_copied_part_is_premultiplied_and_the_rest_is_kept),
};

const lh_test_list_t lh_os_system_win_layer_tests = lh_test_list_initializer(entries);
