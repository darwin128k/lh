#include <benchmark/benchmark.h>

#include <lh/core/draw/color.h>
#include <lh/core/draw/damage.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/input/event.h>
#include <lh/core/memory/arena.h>
#include <lh/core/memory/heap.h>
#include <lh/ui/button.h>
#include <lh/ui/checkbox.h>
#include <lh/ui/frame.h>
#include <lh/ui/group.h>
#include <lh/ui/panel.h>
#include <lh/ui/progress.h>
#include <lh/ui/slider.h>
#include <lh/ui/toggle.h>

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

struct showcase_scene
{
    static constexpr lh_u32_t kWidth = 480U;
    static constexpr lh_u32_t kHeight = 320U;

    lh_byte_t heap_buf[32768];
    lh_memory_heap_t heap;
    lh_memory_allocator_t heap_alloc;
    lh_memory_arena_t arena;
    lh_ptr arena_mem;

    lh_draw_damage_t damage;
    lh_math_rect_t dmg_rects[8];

    std::vector<lh_byte_t> pixels;
    lh_draw_target_t target;
    lh_draw_backend_t backend;

    lh_ui_panel_t root_panel;
    lh_ui_group_t column;
    lh_ui_widget_t children[6];
    lh_ui_panel_t header;
    lh_ui_button_t btn;
    lh_ui_toggle_t toggle;
    lh_ui_checkbox_t checkbox;
    lh_ui_progress_t progress;
    lh_ui_slider_t slider;
    lh_ui_widget_t col_w;
    lh_ui_widget_t root;
    lh_ui_frame_t frame;

    showcase_scene() : pixels(static_cast<lh_usize_t>(kWidth) * kHeight * 4U, 0U)
    {
        lh_memory_heap_init(&heap, heap_buf, sizeof(heap_buf));
        lh_memory_heap_init_allocator(&heap, &heap_alloc);
        arena_mem = lh_memory_allocator_alloc(&heap_alloc, 8192U);
        lh_memory_arena_init(&arena, arena_mem, 8192U);

        const lh_math_rect_t bounds = rect(0, 0, static_cast<lh_math_scalar_t>(kWidth),
                                           static_cast<lh_math_scalar_t>(kHeight));
        lh_draw_damage_init(&damage, dmg_rects, 8U, &bounds);
        lh_draw_target_init(&target, pixels.data(), kWidth, kHeight, kWidth * 4U);
        lh_draw_target_backend_init(&backend);

        const lh_math_rect_t r_hdr = rect(16, 16, 448, 36);
        const lh_math_rect_t r_btn = rect(16, 64, 140, 36);
        const lh_math_rect_t r_tog = rect(16, 112, 64, 32);
        const lh_math_rect_t r_chk = rect(16, 156, 24, 24);
        const lh_math_rect_t r_prg = rect(16, 196, 448, 24);
        const lh_math_rect_t r_sld = rect(16, 236, 448, 28);

        lh_ui_panel_init(&header, &r_hdr, 0x203448FFU);
        lh_ui_button_init(&btn, &r_btn, 0x3A6EA5FFU, 0x4A7EB5FFU, 0x2E5F8AFFU);
        lh_ui_toggle_init(&toggle, &r_tog, lh_bool_false);
        lh_ui_toggle_set_colors(&toggle, 0x1A222CFFU, 0x22AA44FFU, 0xFFFFFFFFU, 0x334455FFU);
        lh_ui_checkbox_init(&checkbox, &r_chk, lh_bool_true, nullptr, lh_str_view_lit(""));
        lh_ui_progress_init(&progress, &r_prg, 0, 100, 65);
        lh_ui_slider_init(&slider, &r_sld, 0, 100, 40);

        lh_ui_widget_init(&children[0], lh_ui_panel_get_widget_api(), &header);
        lh_ui_widget_init(&children[1], lh_ui_button_get_widget_api(), &btn);
        lh_ui_widget_init(&children[2], lh_ui_toggle_get_widget_api(), &toggle);
        lh_ui_widget_init(&children[3], lh_ui_checkbox_get_widget_api(), &checkbox);
        lh_ui_widget_init(&children[4], lh_ui_progress_get_widget_api(), &progress);
        lh_ui_widget_init(&children[5], lh_ui_slider_get_widget_api(), &slider);

        lh_ui_group_init(&column, children, 6U);
        lh_ui_layout_t layout;
        lh_ui_layout_init(&layout, lh_ui_layout_axis_vertical, 16, 12, lh_bool_false);
        lh_ui_group_set_layout(&column, &layout);

        lh_ui_widget_init(&col_w, lh_ui_group_get_widget_api(), &column);

        lh_ui_panel_init(&root_panel, &bounds, 0x101820FFU);
        lh_ui_panel_set_child(&root_panel, &col_w);
        lh_ui_widget_init(&root, lh_ui_panel_get_widget_api(), &root_panel);

        lh_ui_frame_init(&frame, &root, &arena, &damage, &backend, &target);
        lh_ui_frame_set_clear_color(&frame, 0x080C10FFU);
        lh_ui_frame_arrange(&frame, &bounds);
    }
};
} // namespace

static void
BM_ui_showcase_full_480x320(benchmark::State &state)
{
    showcase_scene s;

    for (auto _ : state)
    {
        lh_ui_frame_invalidate_all(&s.frame);
        const lh_bool_t ok = lh_ui_frame_try_render(&s.frame);
        benchmark::DoNotOptimize(ok);
        benchmark::DoNotOptimize(s.pixels.data());
    }

    state.counters["list_bytes"] = static_cast<double>(lh_ui_frame_get_last_list_bytes(&s.frame));
    state.counters["heap_used_bytes"] = static_cast<double>(lh_memory_heap_get_used_size(&s.heap));
}

static void
BM_ui_showcase_damage_toggle_480x320(benchmark::State &state)
{
    showcase_scene s;
    lh_ui_frame_try_render(&s.frame);

    const lh_math_rect_t *tog_rect = lh_ui_widget_get_rect(&s.children[2]);
    const lh_math_scalar_t cx = lh_math_rect_get_x(tog_rect) + 8;
    const lh_math_scalar_t cy = lh_math_rect_get_y(tog_rect) + 8;

    lh_input_event_t click;
    lh_input_event_init_pointer(&click, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(cx),
                                lh_input_coord_from_int(cy), 0U);

    for (auto _ : state)
    {
        lh_ui_frame_try_handle(&s.frame, &click);
        const lh_bool_t ok = lh_ui_frame_try_render(&s.frame);
        benchmark::DoNotOptimize(ok);
        benchmark::DoNotOptimize(s.pixels.data());
    }

    state.counters["heap_used_bytes"] = static_cast<double>(lh_memory_heap_get_used_size(&s.heap));
}

BENCHMARK(BM_ui_showcase_full_480x320);
BENCHMARK(BM_ui_showcase_damage_toggle_480x320);
