/**
 * @file frame.cpp
 * @brief Tests for the zero-allocation UI frame runner.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/color.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/input/event.h>
#include <lh/core/math/rect.h>
#include <lh/ui/frame.h>
#include <lh/ui/panel.h>
#include <lh/ui/toggle.h>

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

TEST(ui_frame, renders_zero_alloc_on_first_frame_and_skips_when_clean)
{
    const lh_math_rect_t bounds = rect(0, 0, 24, 16);
    lh_ui_toggle_t toggle;
    lh_ui_toggle_init(&toggle, &bounds, lh_bool_false);
    lh_ui_toggle_set_colors(&toggle, 0x111111FFU, 0x228822FFU, 0xFFFFFFFFU, 0x111111FFU);

    lh_ui_widget_t toggle_w;
    lh_ui_widget_init(&toggle_w, lh_ui_toggle_get_widget_api(), &toggle);

    lh_ui_panel_t panel;
    lh_ui_panel_init(&panel, &bounds, 0x334455FFU);
    lh_ui_panel_set_padding(&panel, 2);
    lh_ui_panel_set_child(&panel, &toggle_w);

    lh_ui_widget_t root;
    lh_ui_widget_init(&root, lh_ui_panel_get_widget_api(), &panel);

    lh_byte_t arena_buf[512];
    lh_memory_arena_t arena;
    lh_memory_arena_init(&arena, arena_buf, sizeof(arena_buf));

    lh_math_rect_t dmg_rects[4];
    lh_draw_damage_t damage;
    lh_draw_damage_init(&damage, dmg_rects, 4U, &bounds);

    std::vector<lh_byte_t> pixels(24U * 16U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 24U, 16U, 24U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);

    lh_ui_frame_t frame;
    lh_ui_frame_init(&frame, &root, &arena, &damage, &backend, &target);
    lh_ui_frame_arrange(&frame, &bounds);

    EXPECT_TRUE(lh_ui_frame_try_render(&frame));
    EXPECT_GT(lh_ui_frame_get_last_list_bytes(&frame), 0U);
    EXPECT_TRUE(lh_draw_damage_is_empty(&damage));
    /* Second render with no new damage is a no-op. */
    EXPECT_FALSE(lh_ui_frame_try_render(&frame));

    const auto pixel_at = [&](lh_u32_t x, lh_u32_t y)
    { return lh_draw_color_unpack(pixels.data() + (y * 24U + x) * LH_DRAW_COLOR_PACKED_SIZE); };

    /* Panel padding at (0,0), toggle track at (18,8) is off_color. */
    EXPECT_EQ(pixel_at(0U, 0U), 0x334455FFU);
    EXPECT_EQ(pixel_at(18U, 8U), 0x111111FFU);

    /* Click inside toggle -> marks damage and rerenders with on_color on left. */
    lh_input_event_t click;
    lh_input_event_init_pointer(&click, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(10),
                                lh_input_coord_from_int(8), 0U);
    EXPECT_TRUE(lh_ui_frame_try_handle(&frame, &click));
    EXPECT_FALSE(lh_draw_damage_is_empty(&damage));
    EXPECT_TRUE(lh_ui_frame_try_render(&frame));
    EXPECT_EQ(pixel_at(4U, 8U), 0x228822FFU);
}

TEST(ui_frame, fails_cleanly_when_arena_is_too_small)
{
    const lh_math_rect_t bounds = rect(0, 0, 16, 16);
    lh_ui_panel_t panel;
    lh_ui_panel_init(&panel, &bounds, 0x112233FFU);
    lh_ui_widget_t root;
    lh_ui_widget_init(&root, lh_ui_panel_get_widget_api(), &panel);

    lh_byte_t tiny_buf[8];
    lh_memory_arena_t arena;
    lh_memory_arena_init(&arena, tiny_buf, sizeof(tiny_buf));

    lh_math_rect_t dmg_rects[2];
    lh_draw_damage_t damage;
    lh_draw_damage_init(&damage, dmg_rects, 2U, &bounds);

    std::vector<lh_byte_t> pixels(16U * 16U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 16U, 16U, 16U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);

    lh_ui_frame_t frame;
    lh_ui_frame_init(&frame, &root, &arena, &damage, &backend, &target);
    lh_ui_frame_arrange(&frame, &bounds);

    EXPECT_FALSE(lh_ui_frame_try_render(&frame));
}

namespace
{
struct fill_counter
{
    int calls;
};

void
count_begin(lh_ptr, const lh_math_rect_t *)
{
}

void
count_fill_rect(lh_ptr context, const lh_math_rect_t *, lh_u32_t)
{
    auto *c = static_cast<fill_counter *>(context);
    ++c->calls;
}
} // namespace

TEST(ui_frame, occlusion_culls_hidden_clear_and_panels_when_arena_allows)
{
    const lh_math_rect_t bounds = rect(0, 0, 64, 64);
    lh_ui_panel_t inner;
    lh_ui_panel_init(&inner, &bounds, 0x224466FFU);
    lh_ui_widget_t inner_w;
    lh_ui_widget_init(&inner_w, lh_ui_panel_get_widget_api(), &inner);

    lh_ui_panel_t outer;
    lh_ui_panel_init(&outer, &bounds, 0x112233FFU);
    lh_ui_panel_set_child(&outer, &inner_w);
    lh_ui_widget_t root;
    lh_ui_widget_init(&root, lh_ui_panel_get_widget_api(), &outer);

    lh_byte_t arena_buf[4096];
    lh_memory_arena_t arena;
    lh_memory_arena_init(&arena, arena_buf, sizeof(arena_buf));

    lh_math_rect_t dmg_rects[4];
    lh_draw_damage_t damage;
    lh_draw_damage_init(&damage, dmg_rects, 4U, &bounds);

    lh_draw_backend_t backend{};
    backend.begin = count_begin;
    backend.fill_rect = count_fill_rect;
    fill_counter counter{};

    lh_ui_frame_t frame;
    lh_ui_frame_init(&frame, &root, &arena, &damage, &backend, &counter);
    lh_ui_frame_set_clear_color(&frame, 0xFFFFFFFFU);
    lh_ui_frame_arrange(&frame, &bounds);

    /* clear + outer + inner all cover 0..64x64: only the topmost opaque fill (inner) survives. */
    EXPECT_TRUE(lh_ui_frame_try_render(&frame));
    EXPECT_EQ(counter.calls, 1);
}
