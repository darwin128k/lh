/**
 * @file tiles.cpp
 * @brief A buffer of 4-bit tiles in the Mega Drive's layout.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/machine.h>
#include <lh/core/draw/tiles/backend.h>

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

/* Two tiles side by side (16 x 8) at (8, 16) of the list, palette black/white/red. */
struct strip
{
    std::vector<lh_byte_t> bytes = std::vector<lh_byte_t>(2U * LH_DRAW_TILES_TILE_PACKED_SIZE, 0U);
    lh_draw_palette_t palette{};
    lh_draw_tiles_t tiles{};

    strip()
    {
        lh_draw_palette_init(&palette);
        lh_draw_palette_add(&palette, 0x000000FFU);
        lh_draw_palette_add(&palette, 0xFFFFFFFFU);
        lh_draw_palette_add(&palette, 0xFF0000FFU);
        const lh_math_rect_t area = rect(8, 16, 16, 8);
        lh_draw_tiles_init(&tiles, bytes.data(), &area, &palette);
    }
};

} // namespace

TEST(draw_tiles, round_out_grows_to_whole_tiles)
{
    const lh_math_rect_t inside = rect(3, 9, 2, 2);
    const lh_math_rect_t across = rect(7, 0, 2, 17);
    const lh_math_rect_t empty = rect(5, 5, 0, 3);
    lh_math_rect_t out;

    lh_draw_tiles_round_out(&inside, &out);
    const lh_math_rect_t one = rect(0, 8, 8, 8);
    EXPECT_TRUE(lh_math_rect_eq(&out, &one));
    lh_draw_tiles_round_out(&across, &out);
    const lh_math_rect_t many = rect(0, 0, 16, 24);
    EXPECT_TRUE(lh_math_rect_eq(&out, &many));
    lh_draw_tiles_round_out(&empty, &out);
    EXPECT_TRUE(lh_math_rect_is_empty(&out));
}

TEST(draw_tiles, a_pixel_lives_where_the_vdp_reads_it)
{
    strip s;

    EXPECT_EQ(lh_draw_tiles_get_columns(&s.tiles), 2u);
    EXPECT_EQ(lh_draw_tiles_get_size_of_bytes(&s.tiles), 64u);
    EXPECT_EQ(lh_draw_tiles_get_offset(&s.tiles, 8, 16), 0u);   /* tile 0, row 0, pair 0 */
    EXPECT_EQ(lh_draw_tiles_get_offset(&s.tiles, 11, 16), 1u);  /* pair 1 */
    EXPECT_EQ(lh_draw_tiles_get_offset(&s.tiles, 8, 17), 4u);   /* row 1 */
    EXPECT_EQ(lh_draw_tiles_get_offset(&s.tiles, 16, 16), 32u); /* tile 1 */
    EXPECT_EQ(lh_draw_tiles_get_tile(&s.tiles, 23, 23), s.bytes.data() + 32);

    lh_draw_tiles_set_index(&s.tiles, 8, 16, 0xAU);
    lh_draw_tiles_set_index(&s.tiles, 9, 16, 0x5U);
    lh_draw_tiles_set_index(&s.tiles, 23, 23, 0xFU);
    EXPECT_EQ(s.bytes[0], 0xA5u);
    EXPECT_EQ(s.bytes[63], 0x0Fu);
    EXPECT_EQ(lh_draw_tiles_get_index(&s.tiles, 8, 16), 0xAu);
    EXPECT_EQ(lh_draw_tiles_get_index(&s.tiles, 9, 16), 0x5u);
    EXPECT_EQ(lh_draw_tiles_get_pair(0x3U), 0x33u);
}

TEST(draw_tiles, a_span_writes_whole_bytes_and_keeps_the_other_nibble)
{
    strip s;
    lh_draw_tiles_clear(&s.tiles, 0x1U);
    lh_draw_tiles_fill_span(&s.tiles, 9, 16, 9, 0x2U); /* x 9..17: odd start, crosses a tile */

    EXPECT_EQ(s.bytes[0], 0x12u);
    EXPECT_EQ(s.bytes[1], 0x22u);
    EXPECT_EQ(s.bytes[3], 0x22u);
    EXPECT_EQ(s.bytes[32], 0x22u);
    EXPECT_EQ(s.bytes[33], 0x11u);
    EXPECT_EQ(s.bytes[4], 0x11u); /* the next row untouched */
}

TEST(draw_tiles, a_fill_is_cut_to_the_area_and_colours_map_to_the_palette)
{
    strip s;
    const lh_math_rect_t everything = rect(0, 0, 100, 100);
    const lh_math_rect_t corner = rect(20, 20, 50, 50);

    lh_draw_tiles_fill_rect(&s.tiles, &everything, 0x1U);
    for (lh_usize_t i = 0; i < s.bytes.size(); ++i)
    {
        EXPECT_EQ(s.bytes[i], 0x11u) << i;
    }
    lh_draw_tiles_fill_rect_color(&s.tiles, &corner, 0xF01000FFU); /* nearest: red, index 2 */
    EXPECT_EQ(lh_draw_tiles_get_index(&s.tiles, 20, 20), 2u);
    EXPECT_EQ(lh_draw_tiles_get_index(&s.tiles, 19, 20), 1u);
    lh_draw_tiles_fill_rect_color(&s.tiles, &corner, 0x0000007FU); /* alpha below the threshold */
    EXPECT_EQ(lh_draw_tiles_get_index(&s.tiles, 20, 20), 2u);
}

TEST(draw_tiles, the_machine_draws_into_tiles_through_the_backend)
{
    lh_draw_backend_t backend;
    lh_draw_tiles_backend_init(&backend);
    EXPECT_TRUE(lh_draw_backend_is_complete(&backend));
    strip s;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &s.tiles);

    /* One chunk: fill (10, 18, 2, 1) white, stored by hand. */
    const std::vector<lh_byte_t> list = {13, 0, 10, 0, 18, 0, 2, 0, 1,    0,    0,    0,   1,
                                         10, 0, 18, 0, 2,  0, 1, 0, 0xFF, 0xFF, 0xFF, 0xFF};
    const lh_math_rect_t screen = rect(0, 0, 320, 224);
    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &screen));
    EXPECT_EQ(s.bytes[2U * 4U + 1U], 0x11u); /* row 2 of tile 0, pixels 2 and 3 */
    EXPECT_EQ(s.bytes[2U * 4U], 0x00u);
}
