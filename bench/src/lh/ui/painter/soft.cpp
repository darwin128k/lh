#include <benchmark/benchmark.h>

#include <lh/ui/button.h>
#include <lh/ui/label.h>
#include <lh/ui/painter/soft.h>
#include <lh/ui/panel.h>
#include <lh/ui/scene.h>

#include <cstring>
#include <vector>

/*
 * The software painter of lh/ui, timed the way a frame spends it: one primitive
 * at a time on a 480 by 320 and a 1280 by 720 target, then a whole first paint of
 * a scene of a panel, labels and buttons. The font is synthetic -- printable ASCII,
 * each glyph a 7 by 10 mask with anti-aliased edges (8 bits a pixel), advance 8 --
 * so the cost is the painter's, not a particular typeface's.
 */

namespace
{

constexpr int k_glyph_w = 7;
constexpr int k_glyph_h = 10;
constexpr lh_u32_t k_first = 32U;
constexpr lh_u32_t k_count = 95U;

struct bench_font
{
    std::vector<lh_byte_t> bits;
    std::vector<lh_pixel_mask_t> glyphs;
    std::vector<lh_byte_t> advances;
    std::vector<lh_s32_t> tops;
    lh_font_range_t range{};
    lh_font_t font{};
    const lh_font_t *table[1] = {&font};

    bench_font()
        : bits(k_count * k_glyph_w * k_glyph_h), glyphs(k_count), advances(k_count, 8U),
          tops(k_count, -k_glyph_h)
    {
        for (lh_u32_t g = 0U; g < k_count; ++g)
        {
            lh_byte_t *glyph = &bits[g * k_glyph_w * k_glyph_h];

            for (int y = 0; y < k_glyph_h; ++y)
            {
                for (int x = 0; x < k_glyph_w; ++x)
                {
                    const bool edge = x == 0 || y == 0 || x == k_glyph_w - 1 || y == k_glyph_h - 1;
                    glyph[y * k_glyph_w + x] = static_cast<lh_byte_t>(((x + y + g) % 3 == 0) ? 0
                                                                      : edge                 ? 128
                                                                                             : 255);
                }
            }
            lh_pixel_mask_init(&glyphs[g], glyph, k_glyph_w, k_glyph_h, k_glyph_w, 8);
        }
        lh_font_range_init(&range, k_first, k_count, 0U);
        lh_font_init(&font, glyphs.data(), advances.data(), tops.data(), &range, 14, 11, 10, 1U);
    }
};

struct target
{
    std::vector<lh_u32_t> pixels;
    lh_ui_painter_soft_t soft{};
    lh_ui_painter_t painter{};
    bench_font font;

    target(lh_u16_t width, lh_u16_t height)
        : pixels(static_cast<size_t>(width) * height, 0xFF202020U)
    {
        lh_ui_painter_soft_init(&soft, pixels.data(), width, height, width);
        lh_ui_painter_soft_set_fonts(&soft, font.table, 1U);
        lh_ui_painter_soft_bind(&soft, &painter);
    }
};

lh_ui_rect_t
rect(int x, int y, int width, int height)
{
    lh_ui_rect_t out;
    lh_ui_rect_set(&out, static_cast<lh_s16_t>(x), static_cast<lh_s16_t>(y),
                   static_cast<lh_u16_t>(width), static_cast<lh_u16_t>(height));
    return out;
}

const char k_line[] = "The quick brown fox jumps over the lazy dog 0123";

} // namespace

static void
BM_ui_painter_soft_fill_opaque(benchmark::State &state)
{
    target t(static_cast<lh_u16_t>(state.range(0)), static_cast<lh_u16_t>(state.range(1)));
    const lh_ui_rect_t all =
        rect(0, 0, static_cast<int>(state.range(0)), static_cast<int>(state.range(1)));

    for (auto _ : state)
    {
        lh_ui_painter_fill_rect(&t.painter, &all, 0x3060A0FFU);
        benchmark::DoNotOptimize(t.pixels.data());
    }
    state.SetItemsProcessed(state.iterations() * state.range(0) * state.range(1));
}

BENCHMARK(BM_ui_painter_soft_fill_opaque)->Args({480, 320})->Args({1280, 720});

static void
BM_ui_painter_soft_fill_translucent(benchmark::State &state)
{
    target t(static_cast<lh_u16_t>(state.range(0)), static_cast<lh_u16_t>(state.range(1)));
    const lh_ui_rect_t all =
        rect(0, 0, static_cast<int>(state.range(0)), static_cast<int>(state.range(1)));

    for (auto _ : state)
    {
        lh_ui_painter_fill_rect(&t.painter, &all, 0x3060A080U);
        benchmark::DoNotOptimize(t.pixels.data());
    }
    state.SetItemsProcessed(state.iterations() * state.range(0) * state.range(1));
}

BENCHMARK(BM_ui_painter_soft_fill_translucent)->Args({480, 320})->Args({1280, 720});

/* A translucent fill over a background of its own on every pixel -- a dialog's
   shade over a picture: no run of one colour to lay at once. The background is put
   back outside the timing, or the fills would wash it to one colour. */
static void
BM_ui_painter_soft_fill_translucent_varied(benchmark::State &state)
{
    target t(static_cast<lh_u16_t>(state.range(0)), static_cast<lh_u16_t>(state.range(1)));
    const lh_ui_rect_t all =
        rect(0, 0, static_cast<int>(state.range(0)), static_cast<int>(state.range(1)));
    std::vector<lh_u32_t> background(t.pixels.size());

    for (size_t i = 0; i < background.size(); ++i)
    {
        background[i] = 0xFF000000U | (static_cast<lh_u32_t>(i * 2654435761U) & 0x00FFFFFFU);
    }
    for (auto _ : state)
    {
        state.PauseTiming();
        std::memcpy(t.pixels.data(), background.data(), background.size() * sizeof(lh_u32_t));
        state.ResumeTiming();
        lh_ui_painter_fill_rect(&t.painter, &all, 0x3060A080U);
        benchmark::DoNotOptimize(t.pixels.data());
    }
    state.SetItemsProcessed(state.iterations() * state.range(0) * state.range(1));
}

BENCHMARK(BM_ui_painter_soft_fill_translucent_varied)->Args({480, 320})->Args({1280, 720});

static void
BM_ui_painter_soft_text_line(benchmark::State &state)
{
    target t(480U, 320U);
    const lh_ui_rect_t box = rect(10, 10, 460, 20);

    for (auto _ : state)
    {
        lh_ui_painter_draw_text(&t.painter, &box, k_line, sizeof(k_line) - 1U, 0U, 0xFFFFFFFFU,
                                LH_UI_TEXT_ALIGN_LEFT);
        benchmark::DoNotOptimize(t.pixels.data());
    }
    state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(sizeof(k_line) - 1U));
}

BENCHMARK(BM_ui_painter_soft_text_line);

static void
BM_ui_painter_soft_text_line_translucent(benchmark::State &state)
{
    target t(480U, 320U);
    const lh_ui_rect_t box = rect(10, 10, 460, 20);

    for (auto _ : state)
    {
        lh_ui_painter_draw_text(&t.painter, &box, k_line, sizeof(k_line) - 1U, 0U, 0xFFFFFF80U,
                                LH_UI_TEXT_ALIGN_LEFT);
        benchmark::DoNotOptimize(t.pixels.data());
    }
    state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(sizeof(k_line) - 1U));
}

BENCHMARK(BM_ui_painter_soft_text_line_translucent);

static void
BM_ui_painter_soft_text_screen(benchmark::State &state)
{
    /* A 480 by 320 screen full of text: 22 lines of the 48-character line. */
    target t(480U, 320U);
    std::vector<char> text;

    for (int line = 0; line < 22; ++line)
    {
        text.insert(text.end(), k_line, k_line + sizeof(k_line) - 1U);
        text.push_back('\n');
    }
    const lh_ui_rect_t box = rect(0, 0, 480, 320);

    for (auto _ : state)
    {
        lh_ui_painter_draw_text(&t.painter, &box, text.data(), static_cast<lh_u16_t>(text.size()),
                                0U, 0xFFFFFFFFU, LH_UI_TEXT_ALIGN_LEFT);
        benchmark::DoNotOptimize(t.pixels.data());
    }
    state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(text.size()));
}

BENCHMARK(BM_ui_painter_soft_text_screen);

static void
BM_ui_painter_soft_image_scaled(benchmark::State &state)
{
    target t(480U, 320U);
    std::vector<lh_u32_t> source(64U * 64U);
    lh_ui_image_t image;

    for (size_t i = 0; i < source.size(); ++i)
    {
        source[i] =
            (static_cast<lh_u32_t>(i * 2654435761U) & 0xFFFFFF00U) | ((i % 4U) ? 0xFFU : 0x80U);
    }
    lh_ui_image_init(&image, 64U, 64U, source.data());
    lh_ui_painter_soft_set_images(&t.soft, &image, 1U);
    const lh_ui_rect_t box = rect(10, 10, 256, 256);

    for (auto _ : state)
    {
        lh_ui_painter_draw_image(&t.painter, &box, 0U);
        benchmark::DoNotOptimize(t.pixels.data());
    }
    state.SetItemsProcessed(state.iterations() * 256 * 256);
}

BENCHMARK(BM_ui_painter_soft_image_scaled);

/* Every pixel of the image opaque -- a photo, an icon without a soft edge: each one
   only stored. */
static void
BM_ui_painter_soft_image_opaque(benchmark::State &state)
{
    target t(480U, 320U);
    std::vector<lh_u32_t> source(64U * 64U);
    lh_ui_image_t image;

    for (size_t i = 0; i < source.size(); ++i)
    {
        source[i] = (static_cast<lh_u32_t>(i * 2654435761U) & 0xFFFFFF00U) | 0xFFU;
    }
    lh_ui_image_init(&image, 64U, 64U, source.data());
    lh_ui_image_detect_opaque(&image);
    lh_ui_painter_soft_set_images(&t.soft, &image, 1U);
    const lh_ui_rect_t box = rect(10, 10, 256, 256);

    for (auto _ : state)
    {
        lh_ui_painter_draw_image(&t.painter, &box, 0U);
        benchmark::DoNotOptimize(t.pixels.data());
    }
    state.SetItemsProcessed(state.iterations() * 256 * 256);
}

BENCHMARK(BM_ui_painter_soft_image_opaque);

/* Every pixel of the image translucent -- a soft shadow, an icon's glow: each one
   mixed with the pixel under it. */
static void
BM_ui_painter_soft_image_translucent(benchmark::State &state)
{
    target t(480U, 320U);
    std::vector<lh_u32_t> source(64U * 64U);
    lh_ui_image_t image;

    for (size_t i = 0; i < source.size(); ++i)
    {
        source[i] = (static_cast<lh_u32_t>(i * 2654435761U) & 0xFFFFFF00U) |
                    static_cast<lh_u32_t>(16U + i % 224U);
    }
    lh_ui_image_init(&image, 64U, 64U, source.data());
    lh_ui_painter_soft_set_images(&t.soft, &image, 1U);
    const lh_ui_rect_t box = rect(10, 10, 256, 256);

    for (auto _ : state)
    {
        lh_ui_painter_draw_image(&t.painter, &box, 0U);
        benchmark::DoNotOptimize(t.pixels.data());
    }
    state.SetItemsProcessed(state.iterations() * 256 * 256);
}

BENCHMARK(BM_ui_painter_soft_image_translucent);

static void
BM_ui_painter_soft_scene_first_paint(benchmark::State &state)
{
    /* A 480 by 320 screen: a panel, 12 labels down the left, 8 buttons in two
       columns on the right -- every object painted, as on the first frame. */
    target t(480U, 320U);
    lh_ui_style_t panel_style, label_style, button_style;
    lh_ui_panel_t panel;
    lh_ui_label_t labels[12];
    lh_ui_button_t buttons[8];
    lh_ui_scene_t scene;
    lh_ui_rect_t bounds = rect(0, 0, 480, 320);

    lh_ui_style_init(&panel_style);
    lh_ui_style_set_colors(&panel_style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0x202830FFU);
    lh_ui_style_init(&label_style);
    lh_ui_style_set_colors(&label_style, LH_UI_STYLE_STATE_NORMAL, 0xE0E0E0FFU, 0x00000000U);
    lh_ui_style_set_text(&label_style, 0U, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_style_init(&button_style);
    lh_ui_style_set_colors(&button_style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0x3060A0FFU);
    lh_ui_style_set_text(&button_style, 0U, LH_UI_TEXT_ALIGN_CENTER);
    lh_ui_style_set_border(&button_style, 1U, 0x80A0D0FFU);

    static const lh_u32_t panel_face[1] = {0x202830FFU};

    lh_ui_panel_init(&panel, &bounds);
    lh_ui_object_change_style(lh_ui_panel_get_object_mut(&panel), &panel_style);
    lh_ui_panel_set_background(&panel, panel_face, 1U);
    for (int i = 0; i < 12; ++i)
    {
        lh_ui_rect_t at = rect(10, 10 + i * 24, 240, 20);
        lh_ui_label_init(&labels[i], &at, k_line, 28U, &label_style);
        lh_ui_object_try_add_child(lh_ui_panel_get_object_mut(&panel),
                                   lh_ui_label_get_object_mut(&labels[i]));
    }
    for (int i = 0; i < 8; ++i)
    {
        lh_ui_rect_t at = rect(270 + (i % 2) * 104, 10 + (i / 2) * 40, 96, 30);
        lh_ui_button_init(&buttons[i], &at, "Button", 6U, &button_style);
        lh_ui_object_try_add_child(lh_ui_panel_get_object_mut(&panel),
                                   lh_ui_button_get_object_mut(&buttons[i]));
    }
    lh_ui_scene_init(&scene, lh_ui_panel_get_object_mut(&panel));

    for (auto _ : state)
    {
        lh_ui_scene_paint(&scene, &t.painter, &bounds);
        benchmark::DoNotOptimize(t.pixels.data());
    }
}

BENCHMARK(BM_ui_painter_soft_scene_first_paint);
