/**
 * @file bands.cpp
 * @brief Drawing a damaged region into tiles one band at a time.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/tiles/backend.h>
#include <lh/core/draw/tiles/bands.h>

#include <string>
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

constexpr lh_math_scalar_t width = 24;  /* 3 tiles */
constexpr lh_math_scalar_t height = 16; /* 2 tiles */

/* A "screen" in RAM: every band handed over is copied into it, as VRAM would. */
struct screen
{
    std::vector<lh_u8_t> pixels = std::vector<lh_u8_t>(width * height, 0xEU);
    int bands = 0;

    static lh_void
    take(lh_ptr context, const lh_draw_tiles_t *tiles)
    {
        auto *self = static_cast<screen *>(context);
        const lh_math_rect_t *area = lh_draw_tiles_get_area(tiles);
        for (lh_math_scalar_t y = lh_math_rect_get_y(area);
             y < lh_math_rect_get_y(area) + lh_math_rect_get_height(area); ++y)
        {
            for (lh_math_scalar_t x = lh_math_rect_get_x(area);
                 x < lh_math_rect_get_x(area) + lh_math_rect_get_width(area); ++x)
            {
                self->pixels[y * width + x] = lh_draw_tiles_get_index(tiles, x, y);
            }
        }
        ++self->bands;
    }

    /* '.' index 0, 'W' 1, 'R' 2, '~' never drawn. */
    std::string
    picture() const
    {
        std::string out;
        for (lh_math_scalar_t y = 0; y < height; ++y)
        {
            for (lh_math_scalar_t x = 0; x < width; ++x)
            {
                out +=
                    ".WR?????????????~"[pixels[y * width + x] == 0xE ? 16 : pixels[y * width + x]];
            }
            out += '\n';
        }
        return out;
    }
};

/* A white card (2, 2, 12, 10) with a red bar (4, 9, 16, 2) that runs out of it. */
std::vector<lh_byte_t>
record()
{
    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    const lh_math_rect_t card = rect(2, 2, 12, 10);
    const lh_math_rect_t bar = rect(4, 9, 16, 2);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&canvas, &card, 0xFFFFFFFFU);
    lh_draw_canvas_end_chunk(&canvas);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &bar, 0xFF0000FFU);
    lh_draw_canvas_end_chunk(&canvas);
    const auto *data = static_cast<const lh_byte_t *>(lh_array_get_begin(&list));
    std::vector<lh_byte_t> out(data, data + lh_array_get_size(&list));
    lh_array_deinit(&list);
    return out;
}

/* Everything one bands play needs. */
struct player
{
    std::vector<lh_byte_t> band =
        std::vector<lh_byte_t>(lh_draw_tiles_bands_get_size_of_bytes(width));
    lh_draw_palette_t palette{};
    lh_draw_tiles_t tiles{};
    lh_draw_backend_t backend{};
    lh_draw_machine_t machine{};

    player()
    {
        lh_draw_palette_init(&palette);
        lh_draw_palette_add(&palette, 0x000000FFU);
        lh_draw_palette_add(&palette, 0xFFFFFFFFU);
        lh_draw_palette_add(&palette, 0xFF0000FFU);
        const lh_math_rect_t none = rect(0, 0, 0, 0);
        lh_draw_tiles_init(&tiles, band.data(), &none, &palette);
        lh_draw_tiles_backend_init(&backend);
        lh_draw_machine_init(&machine, &backend, &tiles);
    }
};

} // namespace

TEST(draw_tiles_bands, a_band_buffer_is_one_row_of_tiles)
{
    EXPECT_EQ(lh_draw_tiles_bands_get_size_of_bytes(320), 40u * 32u);
    EXPECT_EQ(lh_draw_tiles_bands_get_size_of_bytes(321), 41u * 32u);
}

TEST(draw_tiles_bands, a_full_frame_is_drawn_band_by_band)
{
    const std::vector<lh_byte_t> list = record();
    const lh_math_rect_t all = rect(0, 0, width, height);

    player p;
    screen s;
    ASSERT_TRUE(lh_draw_tiles_bands_try_play(&p.tiles, &p.machine, list.data(), list.size(), &all,
                                             &all, &screen::take, &s));
    EXPECT_EQ(s.bands, 2);
    EXPECT_EQ(s.picture(), "........................\n"
                           "........................\n"
                           "..WWWWWWWWWWWW..........\n"
                           "..WWWWWWWWWWWW..........\n"
                           "..WWWWWWWWWWWW..........\n"
                           "..WWWWWWWWWWWW..........\n"
                           "..WWWWWWWWWWWW..........\n"
                           "..WWWWWWWWWWWW..........\n"
                           "..WWWWWWWWWWWW..........\n"
                           "..WWRRRRRRRRRRRRRRRR....\n"
                           "..WWRRRRRRRRRRRRRRRR....\n"
                           "..WWWWWWWWWWWW..........\n"
                           "........................\n"
                           "........................\n"
                           "........................\n"
                           "........................\n");
}

TEST(draw_tiles_bands, only_the_tiles_under_the_damage_are_handed_over)
{
    const std::vector<lh_byte_t> list = record();
    const lh_math_rect_t all = rect(0, 0, width, height);
    const lh_math_rect_t damage = rect(17, 10, 2, 1); /* inside tile column 2, tile row 1 */

    player p;
    screen s;
    ASSERT_TRUE(lh_draw_tiles_bands_try_play(&p.tiles, &p.machine, list.data(), list.size(), &all,
                                             &damage, &screen::take, &s));
    EXPECT_EQ(s.bands, 1);
    EXPECT_EQ(s.picture(), "~~~~~~~~~~~~~~~~~~~~~~~~\n"
                           "~~~~~~~~~~~~~~~~~~~~~~~~\n"
                           "~~~~~~~~~~~~~~~~~~~~~~~~\n"
                           "~~~~~~~~~~~~~~~~~~~~~~~~\n"
                           "~~~~~~~~~~~~~~~~~~~~~~~~\n"
                           "~~~~~~~~~~~~~~~~~~~~~~~~\n"
                           "~~~~~~~~~~~~~~~~~~~~~~~~\n"
                           "~~~~~~~~~~~~~~~~~~~~~~~~\n"
                           "~~~~~~~~~~~~~~~~........\n"
                           "~~~~~~~~~~~~~~~~RRRR....\n"
                           "~~~~~~~~~~~~~~~~RRRR....\n"
                           "~~~~~~~~~~~~~~~~........\n"
                           "~~~~~~~~~~~~~~~~........\n"
                           "~~~~~~~~~~~~~~~~........\n"
                           "~~~~~~~~~~~~~~~~........\n"
                           "~~~~~~~~~~~~~~~~........\n");
}

TEST(draw_tiles_bands, damage_off_the_screen_draws_nothing)
{
    const std::vector<lh_byte_t> list = record();
    const lh_math_rect_t all = rect(0, 0, width, height);
    const lh_math_rect_t away = rect(100, 100, 5, 5);

    player p;
    screen s;
    EXPECT_TRUE(lh_draw_tiles_bands_try_play(&p.tiles, &p.machine, list.data(), list.size(), &all,
                                             &away, &screen::take, &s));
    EXPECT_EQ(s.bands, 0);
}
