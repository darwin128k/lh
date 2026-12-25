#include <benchmark/benchmark.h>

#include <lh/ui/button.h>
#include <lh/ui/group.h>
#include <lh/ui/layout.h>

#include <vector>

static void
BM_ui_layout_arrange_fixed(benchmark::State &state)
{
    const lh_usize_t n = static_cast<lh_usize_t>(state.range(0));
    std::vector<lh_ui_button_t> buttons(n);
    std::vector<lh_ui_widget_t> widgets(n);
    lh_math_rect_t r;
    lh_math_rect_init(&r, 0, 0, 100, 24);
    for (lh_usize_t i = 0U; i < n; ++i)
    {
        lh_ui_button_init(&buttons[i], &r, 0x111111FFU, 0x222222FFU, 0x333333FFU);
        lh_ui_widget_init(&widgets[i], lh_ui_button_get_widget_api(), &buttons[i]);
    }
    lh_ui_layout_t layout;
    lh_ui_layout_init(&layout, lh_ui_layout_axis_vertical, 12, 6, lh_bool_true);

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 800, 600);
    for (auto _ : state)
    {
        lh_ui_layout_arrange(&layout, widgets.data(), n, &bounds);
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(static_cast<int64_t>(state.iterations()) * static_cast<int64_t>(n));
}

static void
BM_ui_layout_arrange_flex_nested(benchmark::State &state)
{
    const lh_usize_t n = static_cast<lh_usize_t>(state.range(0));
    std::vector<lh_ui_button_t> buttons(n);
    std::vector<lh_ui_widget_t> widgets(n);
    lh_math_rect_t r;
    lh_math_rect_init(&r, 0, 0, 100, 24);
    for (lh_usize_t i = 0U; i < n; ++i)
    {
        lh_ui_button_init(&buttons[i], &r, 0x111111FFU, 0x222222FFU, 0x333333FFU);
        lh_ui_widget_init(&widgets[i], lh_ui_button_get_widget_api(), &buttons[i]);
        if ((i & 3U) == 0U)
        {
            lh_ui_widget_set_flex(&widgets[i], 1U);
        }
    }
    lh_ui_layout_t layout;
    lh_ui_layout_init(&layout, lh_ui_layout_axis_vertical, 12, 6, lh_bool_true);
    lh_ui_group_t group;
    lh_ui_group_init(&group, widgets.data(), n);
    lh_ui_group_set_layout(&group, &layout);
    lh_ui_widget_t root;
    lh_ui_widget_init(&root, lh_ui_group_get_widget_api(), &group);

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 800, 600);
    for (auto _ : state)
    {
        lh_ui_widget_arrange(&root, &bounds);
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(static_cast<int64_t>(state.iterations()) * static_cast<int64_t>(n));
}

BENCHMARK(BM_ui_layout_arrange_fixed)->Arg(16)->Arg(64)->Arg(256);
BENCHMARK(BM_ui_layout_arrange_flex_nested)->Arg(16)->Arg(64)->Arg(256);
