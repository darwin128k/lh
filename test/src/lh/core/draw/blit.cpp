#include <gtest/gtest.h>

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/image.h>

#include <vector>

namespace
{
using bytes = std::vector<lh_byte_t>;

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t width, lh_math_scalar_t height)
{
    lh_math_rect_t value;
    lh_math_rect_init(&value, x, y, width, height);
    return value;
}
} // namespace

TEST(draw_blit, image_keeps_its_members)
{
    const lh_byte_t pixels[] = {1U, 2U, 3U, 4U};
    lh_draw_image_t image;
    lh_draw_image_init(&image, pixels, 1U, 1U, 4U);
    EXPECT_EQ(lh_draw_image_get_pixels(&image), pixels);
    EXPECT_EQ(lh_draw_image_get_width(&image), 1U);
    EXPECT_EQ(lh_draw_image_get_height(&image), 1U);
    EXPECT_EQ(lh_draw_image_get_stride(&image), 4U);
}

TEST(draw_blit, canvas_records_one_blit)
{
    lh_array_t target;
    lh_draw_canvas_t canvas;
    lh_array_init(&target, 1U);
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t area = rect(0, 0, 3, 4);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_blit(&canvas, &area, 7U);
    lh_draw_canvas_end_chunk(&canvas);
    EXPECT_EQ(lh_array_get_size(&target), LH_DRAW_CHUNK_HEADER_PACKED_SIZE + 11U);
    lh_array_deinit(&target);
}

TEST(draw_blit, command_rect_starts_little_endian)
{
    const lh_math_rect_t area = rect(0x0102, 0, 1, 1);
    lh_draw_command_t command;
    lh_draw_command_init_blit(&command, &area, 0x1234U);
    bytes stored(lh_draw_command_get_packed_size(&command));
    lh_draw_command_pack(&command, stored.data());
    ASSERT_GE(stored.size(), 3U);
    EXPECT_EQ(stored[1], 0x02U);
    EXPECT_EQ(stored[2], 0x01U);
}
