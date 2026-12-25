/**
 * @file target.cpp
 * @brief The reference rasterizer's kernels on the host: an opaque fill, a
 *        blended fill, one row, one pixel's blend — and beside them the fill
 *        kernel the tree already has (::lh_memory_set_u32) on the same bytes.
 */

#include <benchmark/benchmark.h>

#include <lh/core/draw/color.h>
#include <lh/core/draw/span.h>
#include <lh/core/draw/target.h>
#include <lh/core/memory.h>

#include <cstdint>
#include <vector>

namespace
{

const lh_math_scalar_t screen_width = 480;
const lh_math_scalar_t screen_height = 320;

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* One rectangle at (8, 8) of range(0) x range(1) pixels, filled @p color
   into a 480 x 320 target. */
lh_void
fill_rect(benchmark::State &state, lh_u32_t color)
{
    std::vector<lh_byte_t> pixels(
        static_cast<std::size_t>(screen_width * screen_height * LH_DRAW_COLOR_PACKED_SIZE), 0xFFU);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), screen_width, screen_height,
                        static_cast<lh_usize_t>(screen_width) * LH_DRAW_COLOR_PACKED_SIZE);
    const lh_math_rect_t r = rect(8, 8, static_cast<lh_math_scalar_t>(state.range(0)),
                                  static_cast<lh_math_scalar_t>(state.range(1)));
    for (auto _ : state)
    {
        lh_draw_target_fill_rect(&target, &r, color);
        benchmark::DoNotOptimize(pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * state.range(0) * state.range(1) *
                            LH_DRAW_COLOR_PACKED_SIZE);
}

} // namespace

/* A card (110 x 96), the whole screen, a title bar (110 x 12), an icon (16 x 16). */
static void
BM_draw_target_fill_opaque(benchmark::State &state)
{
    fill_rect(state, 0xE0E0E0FFU);
}

BENCHMARK(BM_draw_target_fill_opaque)
    ->Args({110, 96})
    ->Args({480, 320})
    ->Args({110, 12})
    ->Args({16, 16});

static void
BM_draw_target_fill_blend(benchmark::State &state)
{
    fill_rect(state, 0x00000080U);
}

BENCHMARK(BM_draw_target_fill_blend)
    ->Args({110, 96})
    ->Args({480, 320})
    ->Args({110, 12})
    ->Args({16, 16});

/* The span kernel alone: one row of range(0) pixels blended with a translucent
   colour, the way a fill walks the target. */
static void
BM_draw_span_blend(benchmark::State &state)
{
    std::vector<lh_byte_t> pixels(
        static_cast<std::size_t>(screen_width * screen_height * LH_DRAW_COLOR_PACKED_SIZE), 0xFFU);
    const lh_usize_t count = static_cast<lh_usize_t>(state.range(0));
    for (auto _ : state)
    {
        lh_draw_span_blend(pixels.data(), count, 0x00000080U);
        benchmark::DoNotOptimize(pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * state.range(0) * LH_DRAW_COLOR_PACKED_SIZE);
}

BENCHMARK(BM_draw_span_blend)->Arg(1)->Arg(2)->Arg(3)->Arg(4)->Arg(16)->Arg(110)->Arg(480);

/* The same kernel when the host guarantees an opaque destination. */
static void
BM_draw_span_blend_opaque_destination(benchmark::State &state)
{
    const lh_usize_t count = static_cast<lh_usize_t>(state.range(0));
    std::vector<lh_byte_t> pixels(count * LH_DRAW_COLOR_PACKED_SIZE, 0xFFU);
    for (auto _ : state)
    {
        lh_draw_span_blend_with_opaque_destination(pixels.data(), count, 0x00000080U, lh_bool_true);
        benchmark::DoNotOptimize(pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * count * LH_DRAW_COLOR_PACKED_SIZE);
}

BENCHMARK(BM_draw_span_blend_opaque_destination)->Arg(1)->Arg(4)->Arg(16)->Arg(110)->Arg(480);

/* One row of range(0) pixels, the way a fill walks the target. */
static void
BM_draw_target_fill_span(benchmark::State &state)
{
    std::vector<lh_byte_t> pixels(
        static_cast<std::size_t>(screen_width * screen_height * LH_DRAW_COLOR_PACKED_SIZE));
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), screen_width, screen_height,
                        static_cast<lh_usize_t>(screen_width) * LH_DRAW_COLOR_PACKED_SIZE);
    const lh_math_scalar_t width = static_cast<lh_math_scalar_t>(state.range(0));
    for (auto _ : state)
    {
        lh_draw_target_fill_span(&target, 0, 8, width, 0xE0E0E0FFU);
        benchmark::DoNotOptimize(pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * state.range(0) * LH_DRAW_COLOR_PACKED_SIZE);
}

BENCHMARK(BM_draw_target_fill_span)
    ->Arg(1)
    ->Arg(2)
    ->Arg(3)
    ->Arg(4)
    ->Arg(6)
    ->Arg(8)
    ->Arg(16)
    ->Arg(110)
    ->Arg(480);

/* The same row through the kernel the tree already has for words: what a
   pixel fill costs when it goes down to its root. */
static void
BM_memory_set_u32_row(benchmark::State &state)
{
    std::vector<lh_u32_t> words(static_cast<std::size_t>(screen_width));
    const lh_usize_t count = static_cast<lh_usize_t>(state.range(0));
    for (auto _ : state)
    {
        lh_memory_set_u32(words.data(), count, 0xE0E0E0FFU);
        benchmark::DoNotOptimize(words.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * state.range(0) * sizeof(lh_u32_t));
}

BENCHMARK(BM_memory_set_u32_row)->Arg(16)->Arg(110)->Arg(480);

/* The same rows a card's fill walks: 96 rows of range(0) pixels, one
   fill_span each, at the addresses the fill goes through. */
static void
BM_draw_target_fill_rows(benchmark::State &state)
{
    std::vector<lh_byte_t> pixels(
        static_cast<std::size_t>(screen_width * screen_height * LH_DRAW_COLOR_PACKED_SIZE));
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), screen_width, screen_height,
                        static_cast<lh_usize_t>(screen_width) * LH_DRAW_COLOR_PACKED_SIZE);
    const lh_math_scalar_t width = static_cast<lh_math_scalar_t>(state.range(0));
    for (auto _ : state)
    {
        for (lh_math_scalar_t y = 8; y < 8 + 96; ++y)
        {
            lh_draw_target_fill_span(&target, 8, y, width, 0xE0E0E0FFU);
        }
        benchmark::DoNotOptimize(pixels.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * 96 * state.range(0) * LH_DRAW_COLOR_PACKED_SIZE);
}

BENCHMARK(BM_draw_target_fill_rows)->Arg(16)->Arg(110);

/* The same 96 rows through the kernel the tree already has for words: what a
   pixel fill costs when it goes down to its root. */
static void
BM_memory_set_u32_rows(benchmark::State &state)
{
    std::vector<lh_u32_t> words(static_cast<std::size_t>(screen_width * screen_height));
    const lh_usize_t count = static_cast<lh_usize_t>(state.range(0));
    for (auto _ : state)
    {
        for (lh_usize_t y = 8; y < 8 + 96; ++y)
        {
            lh_memory_set_u32(words.data() + y * static_cast<lh_usize_t>(screen_width) + 8U, count,
                              0xE0E0E0FFU);
        }
        benchmark::DoNotOptimize(words.data());
        benchmark::ClobberMemory();
    }
    state.SetBytesProcessed(state.iterations() * 96 * state.range(0) * sizeof(lh_u32_t));
}

BENCHMARK(BM_memory_set_u32_rows)->Arg(16)->Arg(110);

/* One pixel blended: the per-pixel price of a transparent fill. */
static void
BM_draw_color_blend_over(benchmark::State &state)
{
    lh_u32_t dst = 0x202840FFU;
    for (auto _ : state)
    {
        dst = lh_draw_color_blend_over(dst, 0x00000080U);
        benchmark::DoNotOptimize(dst);
    }
}

BENCHMARK(BM_draw_color_blend_over);
