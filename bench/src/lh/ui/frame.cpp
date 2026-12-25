/**
 * @file frame.cpp
 * @brief A retained UI frame: buttons, rows, clip and translation.
 */

#include <benchmark/benchmark.h>

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/image.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/input/event.h>
#include <lh/core/memory/allocator.h>
#include <lh/core/memory/arena.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/self.h>
#include <lh/core/str/ptr.h>
#include <lh/ui/button.h>
#include <lh/ui/frame.h>
#include <lh/ui/group.h>
#include <lh/ui/list.h>
#include <lh/ui/panel.h>
#include <lh/ui/progress.h>
#include <lh/ui/slider.h>
#include <lh/ui/textbox.h>
#include <lh/ui/toggle.h>

#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <vector>

namespace
{

const lh_u32_t color_background = 0x101820FFU;
const lh_u32_t color_panel = 0x203040FFU;
const lh_u32_t color_button_idle = 0x3A6EA5FFU;
const lh_u32_t color_button_hover = 0x4A7EB5FFU;
const lh_u32_t color_button_pressed = 0x2E5F8AFFU;
const lh_u32_t color_row = 0x2A3A4AFFU;
const lh_u32_t color_row_selected = 0x3A5A7AFFU;
const lh_u32_t color_clip = 0xFF0000FFU;
const lh_u32_t color_chip = 0x00A000FFU;

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t width, lh_math_scalar_t height)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, width, height);
    return result;
}

struct scene
{
    int count;
    lh_math_scalar_t width;
    lh_math_scalar_t height;
    lh_math_rect_t bounds;
    lh_math_rect_t panel;
    std::vector<lh_ui_button_t> buttons;
    lh_input_event_t event;

    scene(int button_count, lh_math_scalar_t target_width, lh_math_scalar_t target_height)
        : count(button_count), width(target_width), height(target_height),
          bounds(rect(0, 0, target_width, target_height)),
          panel(rect(target_width / 20, target_height / 20, target_width * 9 / 10,
                     target_height * 9 / 10)),
          buttons(static_cast<std::size_t>(button_count))
    {
        const int columns = button_count <= 10 ? 5 : 10;
        const int rows = (button_count + columns - 1) / columns;
        const lh_math_scalar_t gap = target_width / 100;
        const lh_math_scalar_t left = target_width / 10;
        const lh_math_scalar_t top = target_height / 10;
        const lh_math_scalar_t grid_width = target_width * 8 / 10;
        const lh_math_scalar_t grid_height = target_height * 6 / 10;
        const lh_math_scalar_t button_width = (grid_width - (columns - 1) * gap) / columns;
        const lh_math_scalar_t button_height = (grid_height - (rows - 1) * gap) / rows;
        for (int i = 0; i < button_count; ++i)
        {
            const int column = i % columns;
            const int row = i / columns;
            const lh_math_rect_t button_rect =
                rect(left + column * (button_width + gap), top + row * (button_height + gap),
                     button_width, button_height);
            lh_ui_button_init(&buttons[static_cast<std::size_t>(i)], &button_rect,
                              color_button_idle, color_button_hover, color_button_pressed);
        }
        const lh_ui_button_t &hit_button = buttons.back();
        const lh_math_rect_t *hit_rect = lh_ui_button_get_rect(&hit_button);
        const lh_input_coord_t hit_x = static_cast<lh_input_coord_t>(
            (lh_math_rect_get_x(hit_rect) + lh_math_rect_get_width(hit_rect) / 2) * 256);
        const lh_input_coord_t hit_y = static_cast<lh_input_coord_t>(
            (lh_math_rect_get_y(hit_rect) + lh_math_rect_get_height(hit_rect) / 2) * 256);
        lh_input_event_init_pointer(&event, lh_input_kind_pointer_move, lh_input_device_kind_mouse,
                                    0U, lh_input_button_none, hit_x, hit_y, 0U);
    }
};

void
record(lh_array_t *list, const scene &s)
{
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &s.bounds, color_background);
    lh_draw_canvas_fill_rect(&canvas, &s.panel, color_panel);
    for (const lh_ui_button_t &button : s.buttons)
    {
        lh_ui_button_paint(&button, &canvas);
    }
    const lh_math_scalar_t row_height = s.height / 20;
    const lh_math_scalar_t row_gap = s.height / 100;
    const lh_math_scalar_t row_x = s.width / 10;
    const lh_math_scalar_t row_width = s.width * 8 / 10;
    const lh_math_scalar_t row_y = s.height * 7 / 10;
    for (int i = 0; i < 5; ++i)
    {
        const lh_math_rect_t row =
            rect(row_x, row_y + i * (row_height + row_gap), row_width, row_height);
        lh_draw_canvas_fill_rect(&canvas, &row, i == 2 ? color_row_selected : color_row);
    }
    const lh_math_rect_t clip_area =
        rect(s.width * 7 / 10, s.height * 8 / 10, s.width / 5, s.height / 10);
    const lh_math_rect_t clipped =
        rect(s.width * 13 / 20, s.height * 3 / 4, s.width / 3, s.height / 4);
    lh_draw_canvas_clip(&canvas, &clip_area);
    lh_draw_canvas_fill_rect(&canvas, &clipped, color_clip);
    lh_draw_canvas_unclip(&canvas);
    const lh_math_rect_t chip = rect(s.width * 3 / 4, s.height / 20, s.width / 20, s.height / 20);
    lh_draw_canvas_translate(&canvas, s.width / 100, s.height / 100);
    lh_draw_canvas_fill_rect(&canvas, &chip, color_chip);
    lh_draw_canvas_translate(&canvas, -s.width / 100, -s.height / 100);
    lh_draw_canvas_end_chunk(&canvas);
}

void
fill_nothing(lh_ptr, const lh_math_rect_t *, lh_u32_t)
{
}

struct target_counter
{
    lh_draw_target_t *target;
    std::int64_t calls;
};

void
fill_counting(lh_ptr context, const lh_math_rect_t *fill, lh_u32_t color)
{
    target_counter *counter = static_cast<target_counter *>(context);
    ++counter->calls;
    lh_draw_target_backend_fill_rect(counter->target, fill, color);
}

struct blit_scene
{
    lh_array_t list;
    std::vector<lh_byte_t> image_pixels;
    std::vector<lh_byte_t> target_pixels;
    lh_draw_image_t image;
    lh_draw_target_t target;
    lh_draw_backend_t backend;
    lh_draw_machine_t machine;
    lh_math_rect_t damage;

    blit_scene(int count, lh_math_scalar_t target_width, lh_math_scalar_t target_height)
        : image_pixels(16U * 16U * LH_DRAW_COLOR_PACKED_SIZE),
          target_pixels(
              static_cast<std::size_t>(target_width * target_height * LH_DRAW_COLOR_PACKED_SIZE)),
          damage(rect(0, 0, target_width, target_height))
    {
        for (std::size_t i = 0; i < image_pixels.size(); i += LH_DRAW_COLOR_PACKED_SIZE)
        {
            image_pixels[i] = 0xFFU;
            image_pixels[i + 1U] = 0x80U;
            image_pixels[i + 2U] = 0x20U;
            image_pixels[i + 3U] = i < image_pixels.size() / 2U ? 0xFFU : 0x80U;
        }
        lh_draw_image_init(&image, image_pixels.data(), 16U, 16U, 16U * LH_DRAW_COLOR_PACKED_SIZE);
        lh_array_init(&list, 1U);
        lh_draw_canvas_t canvas;
        lh_draw_canvas_init(&canvas, &list);
        lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
        const int columns = static_cast<int>(target_width) / 16;
        for (int i = 0; i < count; ++i)
        {
            const lh_math_rect_t destination = rect((i % columns) * 16, (i / columns) * 16, 16, 16);
            lh_draw_canvas_blit(&canvas, &destination, 0U);
        }
        lh_draw_canvas_end_chunk(&canvas);
        lh_draw_target_init(&target, target_pixels.data(), target_width, target_height,
                            static_cast<lh_usize_t>(target_width) * LH_DRAW_COLOR_PACKED_SIZE);
        lh_draw_backend_init(&backend);
        lh_draw_backend_set_fill_rect(&backend, lh_draw_target_backend_fill_rect);
        lh_draw_backend_set_blit(&backend, lh_draw_target_backend_blit);
        lh_draw_machine_init(&machine, &backend, &target);
    }

    ~blit_scene()
    {
        lh_array_deinit(&list);
    }

    void
    play()
    {
        lh_draw_machine_try_play_with_images(
            &machine, static_cast<const lh_byte_t *>(lh_array_get_begin(&list)),
            lh_array_get_size(&list), &damage, &image, 1U);
    }
};

struct play_scene
{
    lh_array_t list;
    std::vector<lh_byte_t> pixels;
    lh_draw_target_t target;
    lh_draw_backend_t backend;
    lh_draw_machine_t machine;
    lh_math_rect_t damage;

    play_scene(const scene &source, lh_math_scalar_t target_width, lh_math_scalar_t target_height,
               lh_draw_backend_fill_rect_fn *fill)
        : pixels(
              static_cast<std::size_t>(target_width * target_height * LH_DRAW_COLOR_PACKED_SIZE)),
          damage(rect(0, 0, target_width, target_height))
    {
        lh_array_init(&list, 1U);
        record(&list, source);
        lh_draw_target_init(&target, pixels.data(), target_width, target_height,
                            static_cast<lh_usize_t>(target_width) * LH_DRAW_COLOR_PACKED_SIZE);
        lh_draw_backend_init(&backend);
        lh_draw_backend_set_fill_rect(&backend, fill);
        lh_draw_machine_init(&machine, &backend, fill == fill_nothing ? lh_null : &target);
    }

    ~play_scene()
    {
        lh_array_deinit(&list);
    }

    void
    play()
    {
        lh_draw_machine_play(&machine, static_cast<const lh_byte_t *>(lh_array_get_begin(&list)),
                             lh_array_get_size(&list), &damage);
    }
};

struct counting_allocator
{
    lh_memory_allocator_t saved;
    int count;

    counting_allocator() : count(0)
    {
        lh_memory_allocator_assign(&saved, lh_runtime_allocator_get());
        lh_memory_allocator_set(lh_runtime_allocator_get_mut(), alloc, dealloc);
        current = this;
    }

    ~counting_allocator()
    {
        current = lh_null;
        lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &saved);
    }

    static counting_allocator *current;

    static lh_ptr
    alloc(lh_self_ptr self, lh_usize_t size)
    {
        (void)self;
        ++current->count;
        return std::malloc(static_cast<std::size_t>(size));
    }

    static lh_void
    dealloc(lh_self_ptr self, lh_ptr ptr)
    {
        (void)self;
        std::free(ptr);
    }
};

counting_allocator *counting_allocator::current = lh_null;

void
register_n(benchmark::internal::Benchmark *benchmark, int n)
{
    benchmark->Args({n});
}

void
register_sizes(benchmark::internal::Benchmark *benchmark, int n)
{
    benchmark->Args({n, 320, 240});
    benchmark->Args({n, 1280, 720});
}

} // namespace

static void
BM_ui_frame_record(benchmark::State &state)
{
    const scene s(static_cast<int>(state.range(0)), 1280, 720);
    lh_array_t list;
    lh_array_init(&list, 1U);
    for (auto _ : state)
    {
        lh_array_clear(&list);
        record(&list, s);
        benchmark::DoNotOptimize(lh_array_get_begin(&list));
    }
    state.counters["display_list_bytes"] = static_cast<double>(lh_array_get_size(&list));
    lh_array_deinit(&list);
}

BENCHMARK(BM_ui_frame_record)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_n(b, 10);
            register_n(b, 100);
        });

static void
BM_ui_frame_play_machine(benchmark::State &state)
{
    const scene source(static_cast<int>(state.range(0)), state.range(1), state.range(2));
    play_scene s(source, state.range(1), state.range(2), fill_nothing);
    for (auto _ : state)
    {
        s.play();
        benchmark::ClobberMemory();
    }
}

BENCHMARK(BM_ui_frame_play_machine)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_sizes(b, 10);
            register_sizes(b, 100);
        });

static void
BM_ui_frame_play_target(benchmark::State &state)
{
    const lh_math_scalar_t width = state.range(1);
    const lh_math_scalar_t height = state.range(2);
    const scene source(static_cast<int>(state.range(0)), width, height);
    play_scene s(source, width, height, lh_draw_target_backend_fill_rect);
    for (auto _ : state)
    {
        s.play();
        benchmark::DoNotOptimize(s.pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * width * height * LH_DRAW_COLOR_PACKED_SIZE);
}

BENCHMARK(BM_ui_frame_play_target)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_sizes(b, 10);
            register_sizes(b, 100);
        });

static void
BM_ui_frame_blit_target(benchmark::State &state)
{
    const int count = static_cast<int>(state.range(0));
    const lh_math_scalar_t width = state.range(1);
    const lh_math_scalar_t height = state.range(2);
    blit_scene s(count, width, height);
    for (auto _ : state)
    {
        s.play();
        benchmark::DoNotOptimize(s.target_pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * count * 16 * 16 * LH_DRAW_COLOR_PACKED_SIZE);
}

BENCHMARK(BM_ui_frame_blit_target)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_sizes(b, 10);
            register_sizes(b, 100);
        });

static void
BM_ui_frame_backend_calls(benchmark::State &state)
{
    const lh_math_scalar_t width = state.range(1);
    const lh_math_scalar_t height = state.range(2);
    const scene source(static_cast<int>(state.range(0)), width, height);
    play_scene s(source, width, height, fill_counting);
    target_counter counter{&s.target, 0};
    lh_draw_machine_init(&s.machine, &s.backend, &counter);
    for (auto _ : state)
    {
        counter.calls = 0;
        s.play();
        benchmark::DoNotOptimize(counter.calls);
    }
    state.counters["backend_calls"] = static_cast<double>(counter.calls);
}

BENCHMARK(BM_ui_frame_backend_calls)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_sizes(b, 10);
            register_sizes(b, 100);
        });

static void
BM_ui_frame_display_list_bytes(benchmark::State &state)
{
    const scene source(static_cast<int>(state.range(0)), 1280, 720);
    lh_array_t list;
    lh_array_init(&list, 1U);
    record(&list, source);
    const double bytes = static_cast<double>(lh_array_get_size(&list));
    for (auto _ : state)
    {
        benchmark::DoNotOptimize(bytes);
    }
    state.counters["display_list_bytes"] = bytes;
    lh_array_deinit(&list);
}

BENCHMARK(BM_ui_frame_display_list_bytes)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_n(b, 10);
            register_n(b, 100);
        });

static void
BM_ui_frame_record_allocations(benchmark::State &state)
{
    const scene source(static_cast<int>(state.range(0)), 1280, 720);
    counting_allocator allocator;
    for (auto _ : state)
    {
        allocator.count = 0;
        lh_array_t list;
        lh_array_init(&list, 1U);
        record(&list, source);
        benchmark::DoNotOptimize(lh_array_get_begin(&list));
        benchmark::DoNotOptimize(allocator.count);
        lh_array_deinit(&list);
    }
    state.counters["allocations"] = static_cast<double>(allocator.count);
}

BENCHMARK(BM_ui_frame_record_allocations)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_n(b, 10);
            register_n(b, 100);
        });

static void
BM_ui_frame_play_allocations(benchmark::State &state)
{
    const scene source(static_cast<int>(state.range(0)), 1280, 720);
    play_scene s(source, 1280, 720, fill_nothing);
    counting_allocator allocator;
    for (auto _ : state)
    {
        allocator.count = 0;
        s.play();
        benchmark::DoNotOptimize(allocator.count);
    }
    state.counters["allocations"] = static_cast<double>(allocator.count);
}

BENCHMARK(BM_ui_frame_play_allocations)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_n(b, 10);
            register_n(b, 100);
        });

static void
BM_ui_frame_hit_test(benchmark::State &state)
{
    scene s(static_cast<int>(state.range(0)), 1280, 720);
    for (auto _ : state)
    {
        for (int i = s.count - 1; i >= 0; --i)
        {
            if (lh_ui_button_try_handle(&s.buttons[static_cast<std::size_t>(i)], &s.event))
            {
                break;
            }
        }
        benchmark::ClobberMemory();
    }
}

BENCHMARK(BM_ui_frame_hit_test)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_n(b, 10);
            register_n(b, 100);
        });

static void
BM_ui_frame_label_target(benchmark::State &state)
{
    const lh_u32_t glyph_count = static_cast<lh_u32_t>(state.range(0));
    std::vector<lh_byte_t> mask_px(8U * 12U, 128U);
    lh_draw_mask_t mask;
    lh_draw_mask_init(&mask, mask_px.data(), 8U, 12U, 8U);

    lh_font_glyph_t glyph;
    lh_font_glyph_init(&glyph, 0, -10, 9U);

    lh_font_range_t range;
    lh_font_range_init(&range, 'A', 1U, 0U);

    lh_font_t font;
    lh_font_init(&font, &range, 1U, &glyph, &mask, 1U, 10, 14, 8);

    std::vector<char> chars(glyph_count, 'A');
    lh_str_view_t text;
    lh_str_view_init_by_size(&text, chars.data(), glyph_count);

    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 10, 10, 600, 20);
    lh_ui_label_t label;
    lh_ui_label_init(&label, &rect, &font, text, 0xFFFFFFFFU);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_label_paint(&label, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    std::vector<lh_byte_t> pixels(640U * 40U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 640U, 40U, 640U * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    lh_math_rect_t damage;
    lh_math_rect_init(&damage, 0, 0, 640, 40);

    for (auto _ : state)
    {
        lh_draw_machine_try_play_with_masks(
            &machine, static_cast<const lh_byte_t *>(lh_array_get_begin(&list)),
            lh_array_get_size(&list), &damage, lh_font_get_masks(&font),
            lh_font_get_glyph_count(&font));
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) *
                            static_cast<int64_t>(glyph_count) * 8 * 12);
    lh_array_deinit(&list);
}

BENCHMARK(BM_ui_frame_label_target)->Arg(10)->Arg(50);

static void
BM_ui_frame_list_target(benchmark::State &state)
{
    const lh_usize_t count = static_cast<lh_usize_t>(state.range(0));
    std::vector<lh_byte_t> mask_px(8U * 12U, 200U);
    lh_draw_mask_t mask;
    lh_draw_mask_init(&mask, mask_px.data(), 8U, 12U, 8U);
    lh_font_glyph_t glyph;
    lh_font_glyph_init(&glyph, 0, -10, 9U);
    lh_font_range_t range;
    lh_font_range_init(&range, 'A', 1U, 0U);
    lh_font_t font;
    lh_font_init(&font, &range, 1U, &glyph, &mask, 1U, 10, 14, 8);

    const char *raw = "AAAAAAAAAA";
    lh_str_view_t item;
    lh_str_view_init_by_size(&item, raw, lh_str_ptr_len(raw));
    std::vector<lh_str_view_t> items(count, item);

    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, 320, 240);
    lh_ui_list_t ui_list;
    lh_ui_list_init(&ui_list, &rect, items.data(), count, 20);
    lh_ui_list_set_font(&ui_list, &font);
    lh_ui_list_set_selected(&ui_list, 1);

    lh_array_t commands;
    lh_draw_canvas_t canvas;
    lh_array_init(&commands, 1U);
    lh_draw_canvas_init(&canvas, &commands);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_list_paint(&ui_list, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    std::vector<lh_byte_t> pixels(320U * 240U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 320U, 240U, 320U * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    for (auto _ : state)
    {
        lh_draw_machine_try_play_with_masks(
            &machine, static_cast<const lh_byte_t *>(lh_array_get_begin(&commands)),
            lh_array_get_size(&commands), &rect, lh_font_get_masks(&font),
            lh_font_get_glyph_count(&font));
        benchmark::ClobberMemory();
    }
    lh_array_deinit(&commands);
}

BENCHMARK(BM_ui_frame_list_target)->Arg(5)->Arg(100);

static void
BM_ui_frame_record_arena(benchmark::State &state)
{
    const scene source(static_cast<int>(state.range(0)), 1280, 720);
    alignas(8) lh_byte_t buffer[4096];
    lh_memory_arena_t arena;
    lh_memory_allocator_t alloc;
    lh_memory_arena_init(&arena, buffer, sizeof(buffer));
    lh_memory_arena_init_allocator(&arena, &alloc);

    lh_usize_t peak = 0U;
    for (auto _ : state)
    {
        lh_memory_arena_reset(&arena);
        lh_array_t list;
        lh_array_init_by(&list, 1U, &alloc);
        record(&list, source);
        peak = lh_memory_arena_get_offset(&arena);
        benchmark::DoNotOptimize(lh_array_get_begin(&list));
    }
    state.counters["arena_bytes"] = static_cast<double>(peak);
}

BENCHMARK(BM_ui_frame_record_arena)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_n(b, 10);
            register_n(b, 100);
        });

static void
BM_ui_frame_round_target(benchmark::State &state)
{
    const int count = static_cast<int>(state.range(0));
    const lh_math_scalar_t width = state.range(1);
    const lh_math_scalar_t height = state.range(2);
    scene source(count, width, height);
    for (lh_ui_button_t &btn : source.buttons)
    {
        lh_ui_button_set_corner_radius(&btn, 8U);
    }
    play_scene s(source, width, height, lh_draw_target_backend_fill_rect);
    for (auto _ : state)
    {
        s.play();
        benchmark::DoNotOptimize(s.pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * width * height * LH_DRAW_COLOR_PACKED_SIZE);
}

BENCHMARK(BM_ui_frame_round_target)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_sizes(b, 10);
            register_sizes(b, 100);
        });

static void
BM_ui_frame_border_target(benchmark::State &state)
{
    const int count = static_cast<int>(state.range(0));
    const lh_math_scalar_t width = state.range(1);
    const lh_math_scalar_t height = state.range(2);
    const scene source(count, width, height);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    for (const lh_ui_button_t &btn : source.buttons)
    {
        lh_draw_canvas_border(&canvas, lh_ui_button_get_rect(&btn), 2U, 0xFFFFFFFFU);
    }
    lh_draw_canvas_end_chunk(&canvas);

    std::vector<lh_byte_t> pixels(static_cast<std::size_t>(width) *
                                      static_cast<std::size_t>(height) * LH_DRAW_COLOR_PACKED_SIZE,
                                  0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), static_cast<lh_u32_t>(width),
                        static_cast<lh_u32_t>(height),
                        static_cast<lh_usize_t>(width) * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    for (auto _ : state)
    {
        lh_draw_machine_try_play(&machine,
                                 static_cast<const lh_byte_t *>(lh_array_get_begin(&list)),
                                 lh_array_get_size(&list), &source.bounds);
        benchmark::DoNotOptimize(pixels.data());
        benchmark::ClobberMemory();
    }
    lh_array_deinit(&list);
}

BENCHMARK(BM_ui_frame_border_target)
    ->Apply(
        [](benchmark::internal::Benchmark *b)
        {
            register_sizes(b, 10);
            register_sizes(b, 100);
        });

static void
BM_ui_frame_coordinator_target(benchmark::State &state)
{
    const lh_math_rect_t bounds = rect(0, 0, 320, 240);
    const lh_math_rect_t btn_r = rect(16, 16, 90, 28);
    const lh_math_rect_t tog_r = rect(120, 18, 44, 22);
    const lh_math_rect_t sld_r = rect(16, 56, 140, 18);
    const lh_math_rect_t prg_r = rect(168, 58, 136, 14);
    const lh_math_rect_t txt_r = rect(16, 86, 288, 24);

    lh_ui_button_t button;
    lh_ui_button_init(&button, &btn_r, color_button_idle, color_button_hover, color_button_pressed);
    lh_ui_button_set_corner_radius(&button, 6U);

    lh_ui_toggle_t toggle;
    lh_ui_toggle_init(&toggle, &tog_r, lh_bool_true);
    lh_ui_toggle_set_corner_radius(&toggle, 10U);

    lh_ui_slider_t slider;
    lh_ui_slider_init(&slider, &sld_r, 0, 100, 60);

    lh_ui_progress_t progress;
    lh_ui_progress_init(&progress, &prg_r, 0, 100, 60);
    lh_ui_progress_set_corner_radius(&progress, 4U);

    lh_char_t text_buf[16] = {'L', 'H'};
    lh_ui_textbox_t textbox;
    lh_ui_textbox_init(&textbox, &txt_r, text_buf, sizeof(text_buf), 2U, lh_null);

    lh_ui_widget_t items[5];
    lh_ui_widget_init(&items[0], lh_ui_button_get_widget_api(), &button);
    lh_ui_widget_init(&items[1], lh_ui_toggle_get_widget_api(), &toggle);
    lh_ui_widget_init(&items[2], lh_ui_slider_get_widget_api(), &slider);
    lh_ui_widget_init(&items[3], lh_ui_progress_get_widget_api(), &progress);
    lh_ui_widget_init(&items[4], lh_ui_textbox_get_widget_api(), &textbox);

    lh_ui_group_t group;
    lh_ui_group_init(&group, items, 5U);
    lh_ui_widget_t group_w;
    lh_ui_widget_init(&group_w, lh_ui_group_get_widget_api(), &group);

    lh_ui_panel_t panel;
    lh_ui_panel_init(&panel, &bounds, color_panel);
    lh_ui_panel_set_border(&panel, 2U, 0x4A5B6DFFU);
    lh_ui_panel_set_child(&panel, &group_w);
    lh_ui_widget_t root;
    lh_ui_widget_init(&root, lh_ui_panel_get_widget_api(), &panel);

    alignas(8) lh_byte_t arena_buf[2048];
    lh_memory_arena_t arena;
    lh_memory_arena_init(&arena, arena_buf, sizeof(arena_buf));

    lh_math_rect_t dmg_rects[4];
    lh_draw_damage_t damage;
    lh_draw_damage_init(&damage, dmg_rects, 4U, &bounds);

    std::vector<lh_byte_t> pixels(320U * 240U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 320U, 240U, 320U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);

    lh_ui_frame_t frame;
    lh_ui_frame_init(&frame, &root, &arena, &damage, &backend, &target);
    lh_ui_frame_set_clear_color(&frame, color_background);

    for (auto _ : state)
    {
        lh_ui_frame_invalidate_all(&frame);
        lh_ui_frame_try_render(&frame);
        benchmark::DoNotOptimize(pixels.data());
        benchmark::ClobberMemory();
    }
    state.counters["list_bytes"] = static_cast<double>(lh_ui_frame_get_last_list_bytes(&frame));
}

BENCHMARK(BM_ui_frame_coordinator_target);
