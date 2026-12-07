/**
 * @file frame.cpp
 * @brief The bench scenes of docs/design/drawing.md section 9 on the host: a
 *        wall of cards, one changed label, a list scrolled by 8 pixels.
 *
 * The chain is the one every backend gets — canvas, display list, machine,
 * backend contract, reference rasterizer into a memory target — at the size
 * the budget names (480 x 320). The scene is the one the Mega Drive benches
 * play (bench/megadrive/compare.c): the background, then one chunk per card, a
 * card being a shadow, a body, a title bar and an icon.
 *
 * The layers are measured apart: recording the list (the canvas), the machine
 * alone (a backend that draws nothing) and the machine with the rasterizer.
 */

#include <benchmark/benchmark.h>

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/fill/backend.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/occlusion.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace
{

const lh_math_scalar_t screen_width = 480;
const lh_math_scalar_t screen_height = 320;
const lh_math_scalar_t card_columns = 4;
const lh_math_scalar_t card_rows = 3;
const lh_math_scalar_t card_gap = 8;
const lh_math_scalar_t card_width = (screen_width - (card_columns + 1) * card_gap) / card_columns;
const lh_math_scalar_t card_height = (screen_height - (card_rows + 1) * card_gap) / card_rows;
const lh_math_scalar_t title_height = 12;
const lh_math_scalar_t icon_size = 16;

const lh_u32_t color_background = 0x202840FFU;
const lh_u32_t color_shadow = 0x000000FFU;
const lh_u32_t color_shadow_soft = 0x00000080U;
const lh_u32_t color_card = 0xE0E0E0FFU;
const lh_u32_t color_titles[3] = {0x2060C0FFU, 0xC04020FFU, 0x20A040FFU};
const lh_u32_t color_icons[2] = {0xE0C020FFU, 0x8040C0FFU};

/* What a full frame writes: the screen once for the background, then every
   card's shadow, body, title and icon — 2.77 screens in all. */
const std::int64_t frame_pixels =
    static_cast<std::int64_t>(screen_width * screen_height) +
    static_cast<std::int64_t>(card_columns * card_rows) *
        (2 * static_cast<std::int64_t>(card_width * card_height) +
         static_cast<std::int64_t>(card_width * title_height + icon_size * icon_size));
const std::int64_t frame_bytes = frame_pixels * LH_DRAW_COLOR_PACKED_SIZE;

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

lh_math_rect_t
card_rect(int index)
{
    const lh_math_scalar_t column = static_cast<lh_math_scalar_t>(index % 4);
    const lh_math_scalar_t row = static_cast<lh_math_scalar_t>(index / 4);
    return rect(card_gap + column * (card_width + card_gap),
                card_gap + row * (card_height + card_gap), card_width, card_height);
}

lh_math_rect_t
title_rect(int index)
{
    const lh_math_rect_t card = card_rect(index);
    return rect(lh_math_rect_get_x(&card), lh_math_rect_get_y(&card), card_width, title_height);
}

/* The list: the background, then one chunk per card. Card @p changed gets the
   next title colour: the label that changes. @p shift moves every card down
   by that many pixels the way a scrolled list does it — a translate before the
   cards and one back after them, the cards' own chunks unchanged. */
lh_void
record(lh_array_t *list, int changed, lh_u32_t shadow, lh_math_scalar_t shift)
{
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, list);
    const lh_math_rect_t screen = rect(0, 0, screen_width, screen_height);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &screen, color_background);
    lh_draw_canvas_end_chunk(&canvas);
    if (shift != 0)
    {
        lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
        lh_draw_canvas_translate(&canvas, 0, shift);
        lh_draw_canvas_end_chunk(&canvas);
    }
    for (int i = 0; i < 12; ++i)
    {
        const lh_math_rect_t card = card_rect(i);
        const lh_math_scalar_t x = lh_math_rect_get_x(&card);
        const lh_math_scalar_t y = lh_math_rect_get_y(&card);
        const lh_math_rect_t body = rect(x + 2, y + 2, card_width, card_height);
        const lh_math_rect_t title = title_rect(i);
        const lh_math_rect_t icon = rect(x + 6, y + title_height + 6, icon_size, icon_size);
        const int shade = (i + (i == changed ? 1 : 0)) % 3;
        lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
        lh_draw_canvas_fill_rect(&canvas, &body, shadow);
        lh_draw_canvas_fill_rect(&canvas, &card, color_card);
        lh_draw_canvas_fill_rect(&canvas, &title, color_titles[shade]);
        lh_draw_canvas_fill_rect(&canvas, &icon, color_icons[i % 2]);
        lh_draw_canvas_end_chunk(&canvas);
    }
    if (shift != 0)
    {
        lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
        lh_draw_canvas_translate(&canvas, 0, -shift);
        lh_draw_canvas_end_chunk(&canvas);
    }
}

/* A fill that draws nothing: the machine's own share of a frame. */
lh_void
fill_nothing(lh_ptr, const lh_math_rect_t *, lh_u32_t)
{
}

/* One recorded scene on one machine: the list, the pixels, the backend. */
struct scene
{
    lh_array_t list;
    std::vector<lh_byte_t> pixels;
    lh_draw_target_t target;
    lh_draw_backend_t backend;
    lh_draw_machine_t machine;

    explicit scene(lh_draw_backend_fill_rect_fn *fill)
        : pixels(static_cast<std::size_t>(screen_width * screen_height * LH_DRAW_COLOR_PACKED_SIZE))
    {
        lh_array_init(&list, 1U);
        lh_draw_target_init(&target, pixels.data(), screen_width, screen_height,
                            static_cast<lh_usize_t>(screen_width) * LH_DRAW_COLOR_PACKED_SIZE);
        lh_draw_backend_init(&backend);
        lh_draw_backend_set_fill_rect(&backend, fill);
        lh_draw_machine_init(&machine, &backend, &target);
    }

    ~scene()
    {
        lh_array_deinit(&list);
    }

    lh_void
    play(const lh_math_rect_t *damage)
    {
        lh_draw_machine_play(&machine, static_cast<const lh_byte_t *>(lh_array_get_begin(&list)),
                             lh_array_get_size(&list), damage);
    }
};

/* A frame played once into an array of fills, then drawn from the array: the
   chain a host uses to draw pieces, to reuse a frame, or to cut what later
   fills cover (lh/core/draw/occlusion.h). */
struct fills_scene
{
    lh_array_t list;
    lh_array_t fills;
    std::vector<lh_byte_t> pixels;
    std::vector<lh_math_rect_t> parts;
    lh_draw_target_t target;
    lh_draw_backend_t fill_backend;
    lh_draw_backend_t target_backend;
    lh_draw_machine_t machine;

    explicit fills_scene(lh_usize_t capacity)
        : pixels(
              static_cast<std::size_t>(screen_width * screen_height * LH_DRAW_COLOR_PACKED_SIZE)),
          parts(static_cast<std::size_t>(capacity))
    {
        lh_array_init(&list, 1U);
        lh_array_init(&fills, sizeof(lh_draw_fill_t));
        lh_draw_target_init(&target, pixels.data(), screen_width, screen_height,
                            static_cast<lh_usize_t>(screen_width) * LH_DRAW_COLOR_PACKED_SIZE);
        lh_draw_fill_backend_init(&fill_backend);
        lh_draw_target_backend_init(&target_backend);
        lh_draw_machine_init(&machine, &fill_backend, &fills);
    }

    ~fills_scene()
    {
        lh_array_deinit(&list);
        lh_array_deinit(&fills);
    }

    lh_void
    collect(const lh_math_rect_t *damage)
    {
        lh_draw_machine_play(&machine, static_cast<const lh_byte_t *>(lh_array_get_begin(&list)),
                             lh_array_get_size(&list), damage);
    }

    const lh_draw_fill_t *
    begin() const
    {
        return static_cast<const lh_draw_fill_t *>(lh_array_get_begin(&fills));
    }

    lh_usize_t
    count() const
    {
        return lh_array_get_size(&fills);
    }

    lh_bool_t
    draw(lh_usize_t capacity)
    {
        return lh_draw_occlusion_try_play(&target_backend, &target, begin(), count(), parts.data(),
                                          capacity);
    }
};

/* The pixels a frame's fills cover as they are. */
lh_usize_t
area(const lh_draw_fill_t *frame, lh_usize_t count)
{
    lh_usize_t total = 0U;
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        const lh_math_rect_t *r = lh_draw_fill_get_rect(&frame[i]);
        total += static_cast<lh_usize_t>(lh_math_rect_get_width(r) * lh_math_rect_get_height(r));
    }
    return total;
}

/* A backend that only adds up what it is asked to cover. */
lh_void
fill_count(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t)
{
    *static_cast<lh_usize_t *>(context) +=
        static_cast<lh_usize_t>(lh_math_rect_get_width(rect) * lh_math_rect_get_height(rect));
}

/* The pixels one play through the occlusion covers: what a frame really writes. */
lh_usize_t
covered_pixels(fills_scene &s, lh_usize_t capacity)
{
    lh_usize_t pixels = 0U;
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, fill_count);
    lh_draw_occlusion_play(&backend, &pixels, s.begin(), s.count(), s.parts.data(), capacity);
    return pixels;
}

} // namespace

/* The wall of cards: what a painter records for one frame. */
static void
BM_draw_record(benchmark::State &state)
{
    lh_array_t list;
    lh_array_init(&list, 1U);
    for (auto _ : state)
    {
        lh_array_clear(&list);
        record(&list, -1, color_shadow, 0);
        benchmark::DoNotOptimize(lh_array_get_begin(&list));
    }
    lh_array_deinit(&list);
}

BENCHMARK(BM_draw_record);

/* The first full frame, the machine alone: reading, placing, cutting. */
static void
BM_draw_machine_full(benchmark::State &state)
{
    scene s(fill_nothing);
    record(&s.list, -1, color_shadow, 0);
    const lh_math_rect_t damage = rect(0, 0, screen_width, screen_height);
    for (auto _ : state)
    {
        s.play(&damage);
        benchmark::ClobberMemory();
    }
}

BENCHMARK(BM_draw_machine_full);

/* The first full frame, machine and rasterizer. */
static void
BM_draw_frame_full(benchmark::State &state)
{
    scene s(lh_draw_target_backend_fill_rect);
    record(&s.list, -1, color_shadow, 0);
    const lh_math_rect_t damage = rect(0, 0, screen_width, screen_height);
    for (auto _ : state)
    {
        s.play(&damage);
        benchmark::DoNotOptimize(s.pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * frame_bytes);
}

BENCHMARK(BM_draw_frame_full);

/* The same frame with a shadow that blends: the transparent path. */
static void
BM_draw_frame_full_soft_shadow(benchmark::State &state)
{
    scene s(lh_draw_target_backend_fill_rect);
    record(&s.list, -1, color_shadow_soft, 0);
    const lh_math_rect_t damage = rect(0, 0, screen_width, screen_height);
    for (auto _ : state)
    {
        s.play(&damage);
        benchmark::DoNotOptimize(s.pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * frame_bytes);
}

BENCHMARK(BM_draw_frame_full_soft_shadow);

/* One label changed: the small repaint, the machine alone. */
static void
BM_draw_machine_label(benchmark::State &state)
{
    scene s(fill_nothing);
    record(&s.list, 5, color_shadow, 0);
    const lh_math_rect_t damage = title_rect(5);
    for (auto _ : state)
    {
        s.play(&damage);
        benchmark::ClobberMemory();
    }
}

BENCHMARK(BM_draw_machine_label);

/* One label changed, machine and rasterizer. */
static void
BM_draw_frame_label(benchmark::State &state)
{
    scene s(lh_draw_target_backend_fill_rect);
    record(&s.list, 5, color_shadow, 0);
    const lh_math_rect_t damage = title_rect(5);
    for (auto _ : state)
    {
        s.play(&damage);
        benchmark::DoNotOptimize(s.pixels.data());
        benchmark::ClobberMemory();
    }
}

BENCHMARK(BM_draw_frame_label);

/* The list scrolled by 8 pixels: every card moved, the whole screen redrawn. */
static void
BM_draw_frame_scroll(benchmark::State &state)
{
    scene s(lh_draw_target_backend_fill_rect);
    record(&s.list, -1, color_shadow, 8);
    const lh_math_rect_t damage = rect(0, 0, screen_width, screen_height);
    for (auto _ : state)
    {
        s.play(&damage);
        benchmark::DoNotOptimize(s.pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * frame_bytes);
}

BENCHMARK(BM_draw_frame_scroll);

/* The first full frame played into an array of fills and no further: what
   collecting a frame costs. */
static void
BM_draw_fills_full(benchmark::State &state)
{
    fills_scene s(32U);
    record(&s.list, -1, color_shadow, 0);
    const lh_math_rect_t damage = rect(0, 0, screen_width, screen_height);
    for (auto _ : state)
    {
        s.collect(&damage);
        benchmark::DoNotOptimize(lh_array_get_begin(&s.fills));
        benchmark::ClobberMemory();
    }
}

BENCHMARK(BM_draw_fills_full);

/* The occlusion pass alone: what it costs to find what is left of a frame. */
static void
BM_draw_occlusion_pass_full(benchmark::State &state)
{
    const lh_usize_t capacity = 32U;
    fills_scene s(capacity);
    record(&s.list, -1, color_shadow, 0);
    const lh_math_rect_t damage = rect(0, 0, screen_width, screen_height);
    lh_usize_t pixels = 0U;
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, fill_count);
    for (auto _ : state)
    {
        s.collect(&damage);
        pixels = 0U;
        lh_draw_occlusion_try_play(&backend, &pixels, s.begin(), s.count(), s.parts.data(),
                                   capacity);
        benchmark::DoNotOptimize(pixels);
    }
}

BENCHMARK(BM_draw_occlusion_pass_full);

/* The first full frame through the occlusion: collected, then drawn without
   the pixels later fills cover. */
static void
BM_draw_occlusion_full(benchmark::State &state)
{
    const lh_usize_t capacity = 32U;
    fills_scene s(capacity);
    record(&s.list, -1, color_shadow, 0);
    const lh_math_rect_t damage = rect(0, 0, screen_width, screen_height);
    s.collect(&damage);
    const std::int64_t bytes =
        static_cast<std::int64_t>(covered_pixels(s, capacity)) * LH_DRAW_COLOR_PACKED_SIZE;
    for (auto _ : state)
    {
        s.collect(&damage);
        s.draw(capacity);
        benchmark::DoNotOptimize(s.pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * bytes);
}

BENCHMARK(BM_draw_occlusion_full);

/* The same frame with a shadow that blends: a translucent fill hides nothing,
   so the occlusion has less to take out. */
static void
BM_draw_occlusion_full_soft_shadow(benchmark::State &state)
{
    const lh_usize_t capacity = 32U;
    fills_scene s(capacity);
    record(&s.list, -1, color_shadow_soft, 0);
    const lh_math_rect_t damage = rect(0, 0, screen_width, screen_height);
    s.collect(&damage);
    const std::int64_t bytes =
        static_cast<std::int64_t>(covered_pixels(s, capacity)) * LH_DRAW_COLOR_PACKED_SIZE;
    for (auto _ : state)
    {
        s.collect(&damage);
        s.draw(capacity);
        benchmark::DoNotOptimize(s.pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * bytes);
}

BENCHMARK(BM_draw_occlusion_full_soft_shadow);

/* One label changed, through the occlusion. */
static void
BM_draw_occlusion_label(benchmark::State &state)
{
    const lh_usize_t capacity = 32U;
    fills_scene s(capacity);
    record(&s.list, 5, color_shadow, 0);
    const lh_math_rect_t damage = title_rect(5);
    for (auto _ : state)
    {
        s.collect(&damage);
        s.draw(capacity);
        benchmark::DoNotOptimize(s.pixels.data());
        benchmark::ClobberMemory();
    }
}

BENCHMARK(BM_draw_occlusion_label);

/* The fills of a frame drawn as they are: no occlusion, no machine. */
static void
BM_draw_fills_draw_full(benchmark::State &state)
{
    fills_scene s(32U);
    record(&s.list, -1, color_shadow, 0);
    const lh_math_rect_t damage = rect(0, 0, screen_width, screen_height);
    s.collect(&damage);
    const std::int64_t bytes =
        static_cast<std::int64_t>(area(s.begin(), s.count())) * LH_DRAW_COLOR_PACKED_SIZE;
    for (auto _ : state)
    {
        for (lh_usize_t i = 0U; i < s.count(); ++i)
        {
            lh_draw_target_fill_rect(&s.target, lh_draw_fill_get_rect(&s.begin()[i]),
                                     lh_draw_fill_get_color(&s.begin()[i]));
        }
        benchmark::DoNotOptimize(s.pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * bytes);
}

BENCHMARK(BM_draw_fills_draw_full);

/* The same fills drawn through the occlusion: no machine, no collecting. */
static void
BM_draw_occlusion_draw_full(benchmark::State &state)
{
    const lh_usize_t capacity = 32U;
    fills_scene s(capacity);
    record(&s.list, -1, color_shadow, 0);
    const lh_math_rect_t damage = rect(0, 0, screen_width, screen_height);
    s.collect(&damage);
    const std::int64_t bytes =
        static_cast<std::int64_t>(covered_pixels(s, capacity)) * LH_DRAW_COLOR_PACKED_SIZE;
    for (auto _ : state)
    {
        s.draw(capacity);
        benchmark::DoNotOptimize(s.pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * bytes);
}

BENCHMARK(BM_draw_occlusion_draw_full);