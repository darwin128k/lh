#include <gtest/gtest.h>

#include <lh/core/draw/backend.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/image.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/draw/target.h>

#include <vector>

#include <algorithm>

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

bool
rects_equal(lh_math_rect_t a, lh_math_rect_t b)
{
    return lh_math_rect_eq(&a, &b);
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

namespace
{
struct blit_record
{
    int calls;
    lh_math_rect_t src;
    lh_math_rect_t dst;
};

lh_void
record_blit(lh_ptr context, const lh_draw_image_t *image, const lh_math_rect_t *src,
            const lh_math_rect_t *dst)
{
    (void)image;
    auto *record = static_cast<blit_record *>(context);
    ++record->calls;
    record->src = *src;
    record->dst = *dst;
}

lh_void
ignore_fill(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color)
{
    (void)context;
    (void)rect;
    (void)color;
}

/* A list with one blit of `where` from image 0, in a chunk of its own. */
bytes
one_blit(const lh_math_rect_t &where, lh_u16_t index = 0U)
{
    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_blit(&canvas, &where, index);
    lh_draw_canvas_end_chunk(&canvas);
    const auto *begin = static_cast<const lh_byte_t *>(lh_array_get_begin(&list));
    bytes out(begin, begin + lh_array_get_size(&list));
    lh_array_deinit(&list);
    return out;
}

lh_draw_backend_t
recording_backend(blit_record *record)
{
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, ignore_fill);
    lh_draw_backend_set_blit(&backend, record_blit);
    (void)record;
    return backend;
}

const lh_byte_t image_pixels[4 * 2 * 4] = {0};
} // namespace

TEST(draw_blit, target_composites_and_clips_rgba_images)
{
    const lh_byte_t image_pixels[] = {0xFFU, 0x00U, 0x00U, 0xFFU, 0x00U, 0x00U, 0x00U, 0x00U,
                                      0x00U, 0x00U, 0xFFU, 0x80U, 0x00U, 0xFFU, 0x00U, 0xFFU};
    lh_draw_image_t image;
    lh_draw_image_init(&image, image_pixels, 2U, 2U, 8U);
    std::vector<lh_byte_t> pixels(100U, 0xFFU);
    for (lh_math_scalar_t y = 0; y < 4; ++y)
    {
        for (lh_math_scalar_t x = 0; x < 4; ++x)
        {
            lh_draw_color_pack(0x000000FFU, pixels.data() + (y * 4 + x) * 4);
        }
    }
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 4, 4, 16U);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    const lh_math_rect_t whole = rect(0, 0, 2, 2);
    const lh_math_rect_t placed = rect(1, 1, 2, 2);
    lh_draw_backend_blit(&backend, &target, &image, &whole, &placed);
    EXPECT_EQ(lh_draw_target_get_color(&target, 1, 1), 0xFF0000FFU);
    EXPECT_EQ(lh_draw_target_get_color(&target, 2, 1), 0x000000FFU);
    EXPECT_EQ(lh_draw_target_get_color(&target, 1, 2),
              lh_draw_color_blend_over(0x000000FFU, 0x0000FF80U));
    EXPECT_EQ(lh_draw_target_get_color(&target, 2, 2), 0x00FF00FFU);

    const lh_math_rect_t damage_src = rect(1, 0, 1, 2);
    const lh_math_rect_t damage_dst = rect(2, 1, 1, 2);
    lh_draw_backend_blit(&backend, &target, &image, &damage_src, &damage_dst);
    EXPECT_EQ(lh_draw_target_get_color(&target, 2, 1), 0x000000FFU);
    EXPECT_EQ(lh_draw_target_get_color(&target, 2, 2), 0x00FF00FFU);

    std::fill(pixels.begin(), pixels.end(), 0xA5U);
    lh_draw_target_init(&target, pixels.data() + 4U + 4U * 4U, 4, 4, 16U);
    const lh_math_rect_t clipped_src = rect(0, 0, 2, 2);
    const lh_math_rect_t clipped_dst = rect(-1, -1, 2, 2);
    lh_draw_backend_blit(&backend, &target, &image, &clipped_src, &clipped_dst);
    /* Only the last pixel of the image lands on the target; nothing around it changes. */
    EXPECT_EQ(lh_draw_target_get_color(&target, 0, 0), 0x00FF00FFU);
    EXPECT_EQ(lh_draw_target_get_color(&target, 1, 0), 0xA5A5A5A5U);
    EXPECT_EQ(lh_draw_target_get_color(&target, 0, 1), 0xA5A5A5A5U);
    EXPECT_EQ(lh_draw_target_get_color(&target, 1, 1), 0xA5A5A5A5U);
    EXPECT_TRUE(std::all_of(pixels.begin(), pixels.begin() + 20,
                            [](lh_byte_t byte) { return byte == 0xA5U; }));
}

TEST(draw_blit, machine_calls_the_blit_slot_with_the_placed_rect)
{
    const lh_math_rect_t where = rect(2, 3, 4, 2);
    const bytes list = one_blit(where);
    lh_draw_image_t image;
    lh_draw_image_init(&image, image_pixels, 4, 2, 4 * 4);
    blit_record record{0, rect(0, 0, 0, 0), rect(0, 0, 0, 0)};
    lh_draw_backend_t backend = recording_backend(&record);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &record);

    const lh_math_rect_t screen = rect(0, 0, 32, 32);
    ASSERT_TRUE(lh_draw_machine_try_play_with_images(&machine, list.data(), list.size(), &screen,
                                                     &image, 1U));
    EXPECT_EQ(record.calls, 1);
    EXPECT_TRUE(rects_equal(record.dst, where));
    EXPECT_TRUE(rects_equal(record.src, rect(0, 0, 4, 2)));
}

TEST(draw_blit, machine_refuses_a_blit_without_its_image)
{
    const bytes list = one_blit(rect(2, 3, 4, 2));
    blit_record record{0, rect(0, 0, 0, 0), rect(0, 0, 0, 0)};
    lh_draw_backend_t backend = recording_backend(&record);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &record);

    const lh_math_rect_t screen = rect(0, 0, 32, 32);
    EXPECT_FALSE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &screen));
    EXPECT_EQ(record.calls, 0);
}

TEST(draw_blit, a_null_blit_slot_plays_and_does_nothing)
{
    const bytes list = one_blit(rect(2, 3, 4, 2));
    lh_draw_image_t image;
    lh_draw_image_init(&image, image_pixels, 4, 2, 4 * 4);
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, ignore_fill);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, lh_null);

    const lh_math_rect_t screen = rect(0, 0, 32, 32);
    EXPECT_TRUE(lh_draw_machine_try_play_with_images(&machine, list.data(), list.size(), &screen,
                                                     &image, 1U));
}

TEST(draw_blit, damage_cuts_the_destination_and_the_matching_source)
{
    const lh_math_rect_t where = rect(2, 3, 4, 2);
    const bytes list = one_blit(where);
    lh_draw_image_t image;
    lh_draw_image_init(&image, image_pixels, 4, 2, 4 * 4);
    blit_record record{0, rect(0, 0, 0, 0), rect(0, 0, 0, 0)};
    lh_draw_backend_t backend = recording_backend(&record);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &record);

    /* Right half of the destination: x 4..5 of the blit (its last two columns). */
    const lh_math_rect_t damage = rect(4, 0, 32, 32);
    ASSERT_TRUE(lh_draw_machine_try_play_with_images(&machine, list.data(), list.size(), &damage,
                                                     &image, 1U));
    EXPECT_EQ(record.calls, 1);
    EXPECT_TRUE(rects_equal(record.dst, rect(4, 3, 2, 2)));
    EXPECT_TRUE(rects_equal(record.src, rect(2, 0, 2, 2)));
}

TEST(draw_blit, a_translate_moves_the_destination)
{
    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_translate(&canvas, 10, 5);
    lh_draw_canvas_end_chunk(&canvas);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    const lh_math_rect_t where = rect(2, 3, 4, 2);
    lh_draw_canvas_blit(&canvas, &where, 0U);
    lh_draw_canvas_end_chunk(&canvas);
    const auto *begin = static_cast<const lh_byte_t *>(lh_array_get_begin(&list));
    const bytes played(begin, begin + lh_array_get_size(&list));
    lh_array_deinit(&list);

    lh_draw_image_t image;
    lh_draw_image_init(&image, image_pixels, 4, 2, 4 * 4);
    blit_record record{0, rect(0, 0, 0, 0), rect(0, 0, 0, 0)};
    lh_draw_backend_t backend = recording_backend(&record);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &record);

    const lh_math_rect_t screen = rect(0, 0, 32, 32);
    ASSERT_TRUE(lh_draw_machine_try_play_with_images(&machine, played.data(), played.size(),
                                                     &screen, &image, 1U));
    EXPECT_EQ(record.calls, 1);
    EXPECT_TRUE(rects_equal(record.dst, rect(12, 8, 4, 2)));
}

TEST(draw_blit, straight_alpha_image_over_transparent_target)
{
    const lh_byte_t source[] = {255U, 0U, 0U, 128U};
    lh_draw_image_t image;
    lh_draw_image_init(&image, source, 1U, 1U, 4U);
    lh_byte_t pixels[4] = {0U, 0U, 255U, 0U};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 1U, 1U, 4U);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    const lh_math_rect_t one = rect(0, 0, 1, 1);
    lh_draw_backend_blit(&backend, &target, &image, &one, &one);
    EXPECT_EQ(lh_draw_target_get_color(&target, 0, 0), 0xFF000080U);
}
