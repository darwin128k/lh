#include <lh/ui/image.h>

#include <gtest/gtest.h>

TEST(lh_ui_image, keeps_borrowed_dimensions_and_pixels)
{
    const lh_u32_t pixels[] = {0x12345678u, 0x90ABCDEFu};
    lh_ui_image_t image;
    lh_ui_image_init(&image, 2, 1, pixels);
    EXPECT_EQ(lh_ui_image_get_width(&image), 2);
    EXPECT_EQ(lh_ui_image_get_height(&image), 1);
    EXPECT_EQ(lh_ui_image_get_pixels(&image), pixels);
}

TEST(lh_ui_image, init_stores_without_looking_and_takes_no_image_for_opaque)
{
    const lh_u32_t opaque[] = {0x112233FFu, 0x445566FFu, 0x778899FFu};
    lh_ui_image_t image;

    lh_ui_image_init(&image, 3, 1, opaque);
    EXPECT_FALSE(lh_ui_image_is_opaque(&image));
    lh_ui_image_set_opaque(&image, lh_bool_true);
    EXPECT_TRUE(lh_ui_image_is_opaque(&image));
    lh_ui_image_init(&image, 3, 1, opaque);
    EXPECT_FALSE(lh_ui_image_is_opaque(&image));
}

TEST(lh_ui_image, detect_opaque_looks_at_every_bound_pixel)
{
    const lh_u32_t opaque[] = {0x112233FFu, 0x445566FFu, 0x778899FFu};
    const lh_u32_t one_translucent[] = {0x112233FFu, 0x445566FEu, 0x778899FFu};
    lh_ui_image_t image;

    lh_ui_image_init(&image, 3, 1, opaque);
    lh_ui_image_detect_opaque(&image);
    EXPECT_TRUE(lh_ui_image_is_opaque(&image));
    lh_ui_image_init(&image, 3, 1, one_translucent);
    lh_ui_image_detect_opaque(&image);
    EXPECT_FALSE(lh_ui_image_is_opaque(&image));
    /* Only width * height pixels are looked at. */
    lh_ui_image_init(&image, 1, 1, one_translucent);
    lh_ui_image_detect_opaque(&image);
    EXPECT_TRUE(lh_ui_image_is_opaque(&image));
    lh_ui_image_init(&image, 3, 1, nullptr);
    lh_ui_image_detect_opaque(&image);
    EXPECT_FALSE(lh_ui_image_is_opaque(&image));
}
