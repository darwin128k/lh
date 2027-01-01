/**
 * @file frame.c
 * @brief Tests for the zero-allocation UI frame runner.
 */

#include <lh/core/draw/color.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/input/event.h>
#include <lh/core/math/rect.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/ui/frame.h>
#include <lh/ui/panel.h>
#include <lh/ui/toggle.h>

lh_math_rect_t
frame_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

lh_u32_t
frame_pixel_at(lh_byte_t *pixels, lh_u32_t x, lh_u32_t y)
{
    return lh_draw_color_unpack(pixels + (y * 24U + x) * LH_DRAW_COLOR_PACKED_SIZE);
}

lh_void
ui_frame_renders_zero_alloc_on_first_frame_and_skips_when_clean(lh_test_t *test)
{
    const lh_math_rect_t bounds = frame_rect(0, 0, 24, 16);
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

    lh_byte_t pixels[24U * 16U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 24U, 16U, 24U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);

    lh_ui_frame_t frame;
    lh_ui_frame_init(&frame, &root, &arena, &damage, &backend, &target);
    lh_ui_frame_arrange(&frame, &bounds);

    lh_test_check(test, lh_ui_frame_try_render(&frame));
    lh_test_check_gt(test, lh_ui_frame_get_last_list_bytes(&frame), 0U);
    lh_test_check(test, lh_draw_damage_is_empty(&damage));
    /* Second render with no new damage is a no-op. */
    lh_test_check(test, !lh_ui_frame_try_render(&frame));

    /* Panel padding at (0,0), toggle track at (18,8) is off_color. */
    lh_test_check_eq(test, frame_pixel_at(pixels, 0U, 0U), 0x334455FFU);
    lh_test_check_eq(test, frame_pixel_at(pixels, 18U, 8U), 0x111111FFU);

    /* Click inside toggle -> marks damage and rerenders with on_color on left. */
    lh_input_event_t click;
    lh_input_event_init_pointer(&click, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(10),
                                lh_input_coord_from_int(8), 0U);
    lh_test_check(test, lh_ui_frame_try_handle(&frame, &click));
    lh_test_check(test, !lh_draw_damage_is_empty(&damage));
    lh_test_check(test, lh_ui_frame_try_render(&frame));
    lh_test_check_eq(test, frame_pixel_at(pixels, 4U, 8U), 0x228822FFU);
}

lh_void
ui_frame_fails_cleanly_when_arena_is_too_small(lh_test_t *test)
{
    const lh_math_rect_t bounds = frame_rect(0, 0, 16, 16);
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

    lh_byte_t pixels[16U * 16U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 16U, 16U, 16U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);

    lh_ui_frame_t frame;
    lh_ui_frame_init(&frame, &root, &arena, &damage, &backend, &target);
    lh_ui_frame_arrange(&frame, &bounds);

    lh_test_check(test, !lh_ui_frame_try_render(&frame));
}

struct fill_counter
{
    int calls;
};

typedef struct fill_counter fill_counter_t;

lh_void
count_begin(lh_ptr unused, const lh_math_rect_t *unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
}

lh_void
count_fill_rect(lh_ptr context, const lh_math_rect_t *unused, lh_u32_t unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
    fill_counter_t *c = (fill_counter_t *)context;
    ++c->calls;
}

lh_void
ui_frame_occlusion_culls_hidden_clear_and_panels_when_arena_allows(lh_test_t *test)
{
    const lh_math_rect_t bounds = frame_rect(0, 0, 64, 64);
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

    lh_draw_backend_t backend = {0};
    backend.begin = count_begin;
    backend.fill_rect = count_fill_rect;
    fill_counter_t counter = {0};

    lh_ui_frame_t frame;
    lh_ui_frame_init(&frame, &root, &arena, &damage, &backend, &counter);
    lh_ui_frame_set_clear_color(&frame, 0xFFFFFFFFU);
    lh_ui_frame_arrange(&frame, &bounds);

    /* clear + outer + inner all cover 0..64x64: only the topmost opaque fill (inner) survives. */
    lh_test_check(test, lh_ui_frame_try_render(&frame));
    lh_test_check_eq(test, counter.calls, 1);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_frame, renders_zero_alloc_on_first_frame_and_skips_when_clean),
    lh_test_entry_of(ui_frame, fails_cleanly_when_arena_is_too_small),
    lh_test_entry_of(ui_frame, occlusion_culls_hidden_clear_and_panels_when_arena_allows),
};

const lh_test_list_t lh_ui_frame_tests = lh_test_list_initializer(entries);
