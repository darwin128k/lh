extern "C"
{
#include <lh/ui/image.h>
}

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
