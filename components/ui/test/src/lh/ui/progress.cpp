/**
 * @file progress.cpp
 * @brief Tests for the OS-free horizontal integer progress bar.
 */

#include <gtest/gtest.h>

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/math/rect.h>
#include <lh/ui/progress.h>
#include <lh/ui/widget.h>

#include <vector>

namespace
{

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

} // namespace

TEST(ui_progress, clamps_value_and_paints_fill_proportionally)
{
    const lh_math_rect_t bounds = rect(0, 0, 20, 6);
    lh_ui_progress_t bar;
    lh_ui_progress_init(&bar, &bounds, 0, 100, 150);
    EXPECT_EQ(lh_ui_progress_get_value(&bar), 100);

    lh_ui_progress_set_value(&bar, 50);
    EXPECT_EQ(lh_ui_progress_get_value(&bar), 50);
    lh_ui_progress_set_colors(&bar, 0x222222FFU, 0x00FF00FFU, 0x00000000U);

    std::vector<lh_byte_t> pixels(20U * 6U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 20U, 6U, 20U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    lh_ui_widget_t w;
    lh_ui_widget_init(&w, lh_ui_progress_get_widget_api(), &bar);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_widget_paint(&w, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    ASSERT_TRUE(lh_draw_machine_try_play(&machine,
                                         static_cast<const lh_byte_t *>(lh_array_get_data(&list)),
                                         lh_array_get_size(&list), &bounds));
    lh_array_deinit(&list);

    const auto pixel_at = [&](lh_u32_t x, lh_u32_t y)
    { return lh_draw_color_unpack(pixels.data() + (y * 20U + x) * LH_DRAW_COLOR_PACKED_SIZE); };

    EXPECT_EQ(pixel_at(0U, 3U), 0x00FF00FFU);
    EXPECT_EQ(pixel_at(9U, 3U), 0x00FF00FFU);
    EXPECT_EQ(pixel_at(10U, 3U), 0x222222FFU);
    EXPECT_EQ(pixel_at(19U, 3U), 0x222222FFU);
}
