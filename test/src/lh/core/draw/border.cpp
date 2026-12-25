#include <gtest/gtest.h>

#include <lh/core/array.h>
#include <lh/core/draw/backend.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>

#include <vector>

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

TEST(draw_border, packs_and_unpacks_little_endian)
{
    const lh_math_rect_t area = rect(1, 2, 20, 10);
    lh_draw_command_t cmd;
    lh_draw_command_init_border(&cmd, &area, 3U, 0x11223344U);
    EXPECT_EQ(lh_draw_command_get_packed_size(&cmd), 15U);

    lh_byte_t wire[LH_DRAW_COMMAND_MAX_PACKED_SIZE] = {};
    lh_draw_command_pack(&cmd, wire);
    EXPECT_EQ(wire[0], static_cast<lh_byte_t>(lh_draw_command_kind_border));
    EXPECT_EQ(wire[13], 3U);
    EXPECT_EQ(wire[14], 0U);

    lh_draw_command_t unpacked;
    ASSERT_TRUE(lh_draw_command_try_unpack(&unpacked, wire, sizeof(wire)));
    EXPECT_EQ(lh_draw_command_get_kind(&unpacked), lh_draw_command_kind_border);
    EXPECT_EQ(lh_draw_command_get_radius(&unpacked), 3U);
    EXPECT_EQ(lh_draw_command_get_color(&unpacked), 0x11223344U);
}

TEST(draw_border, target_draws_border_only_leaving_interior_untouched)
{
    std::vector<lh_byte_t> pixels(8U * 8U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 8U, 8U, 8U * LH_DRAW_COLOR_PACKED_SIZE);
    const lh_math_rect_t full = rect(0, 0, 8, 8);
    lh_draw_target_fill_rect(&target, &full, 0x000000FFU);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    const lh_math_rect_t box = rect(1, 1, 6, 6);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_border(&canvas, &box, 2U, 0xFF0000FFU);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    ASSERT_TRUE(lh_draw_machine_try_play(&machine,
                                         static_cast<const lh_byte_t *>(lh_array_get_data(&list)),
                                         lh_array_get_size(&list), &full));

    const auto pixel_at = [&](lh_u32_t x, lh_u32_t y)
    { return lh_draw_color_unpack(pixels.data() + (y * 8U + x) * LH_DRAW_COLOR_PACKED_SIZE); };

    /* Outside box stays black. */
    EXPECT_EQ(pixel_at(0U, 0U), 0x000000FFU);
    EXPECT_EQ(pixel_at(7U, 7U), 0x000000FFU);
    /* 2px border is red. */
    EXPECT_EQ(pixel_at(1U, 1U), 0xFF0000FFU);
    EXPECT_EQ(pixel_at(2U, 2U), 0xFF0000FFU);
    EXPECT_EQ(pixel_at(6U, 6U), 0xFF0000FFU);
    EXPECT_EQ(pixel_at(5U, 5U), 0xFF0000FFU);
    /* 2x2 interior (3..4, 3..4) stays black. */
    EXPECT_EQ(pixel_at(3U, 3U), 0x000000FFU);
    EXPECT_EQ(pixel_at(4U, 4U), 0x000000FFU);

    lh_array_deinit(&list);
}

TEST(draw_border, null_slot_falls_back_to_fill_rect_strips)
{
    std::vector<lh_byte_t> pixels(8U * 8U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 8U, 8U, 8U * LH_DRAW_COLOR_PACKED_SIZE);
    const lh_math_rect_t full = rect(0, 0, 8, 8);
    lh_draw_target_fill_rect(&target, &full, 0x000000FFU);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    const lh_math_rect_t box = rect(1, 1, 6, 6);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_border(&canvas, &box, 1U, 0x00FF00FFU);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_backend_set_border(&backend, lh_null);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    ASSERT_TRUE(lh_draw_machine_try_play(&machine,
                                         static_cast<const lh_byte_t *>(lh_array_get_data(&list)),
                                         lh_array_get_size(&list), &full));

    const auto pixel_at = [&](lh_u32_t x, lh_u32_t y)
    { return lh_draw_color_unpack(pixels.data() + (y * 8U + x) * LH_DRAW_COLOR_PACKED_SIZE); };

    EXPECT_EQ(pixel_at(1U, 1U), 0x00FF00FFU);
    EXPECT_EQ(pixel_at(6U, 6U), 0x00FF00FFU);
    EXPECT_EQ(pixel_at(2U, 2U), 0x000000FFU);
    EXPECT_EQ(pixel_at(5U, 5U), 0x000000FFU);

    lh_array_deinit(&list);
}
