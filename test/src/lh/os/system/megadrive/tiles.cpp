/**
 * @file tiles.cpp
 * @brief A buffer of 4-bit tiles in the Mega Drive's layout.
 */

#include <gtest/gtest.h>

#include <lh/os/system/megadrive/tiles.h>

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

/* Two tiles side by side (16 x 8) at (8, 16) of the list. Words, so the
   bytes are aligned as the long writes need. */
struct strip
{
    std::vector<lh_u32_t> words = std::vector<lh_u32_t>(2U * 8U, 0U);
    lh_byte_t *bytes = reinterpret_cast<lh_byte_t *>(words.data());
    lh_os_system_megadrive_tiles_t tiles{};

    strip()
    {
        const lh_math_rect_t area = rect(8, 16, 16, 8);
        lh_os_system_megadrive_tiles_init(&tiles, bytes, &area);
    }
};

/* The index of every pixel of a row, read back one by one. */
std::vector<int>
row_of(const strip &s, lh_math_scalar_t y)
{
    std::vector<int> out;
    for (lh_math_scalar_t x = 8; x < 24; ++x)
    {
        out.push_back(lh_os_system_megadrive_tiles_get_index(&s.tiles, x, y));
    }
    return out;
}

} // namespace

TEST(megadrive_tiles, a_pixel_lives_where_the_vdp_reads_it)
{
    strip s;

    EXPECT_EQ(lh_os_system_megadrive_tiles_get_columns(&s.tiles), 2u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_rows(&s.tiles), 1u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_row_size_of_bytes(&s.tiles), 64u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_size_of_bytes(&s.tiles), 64u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&s.tiles, 8, 16), 0u);   /* pair 0 */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&s.tiles, 11, 16), 1u);  /* pair 1 */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&s.tiles, 8, 17), 4u);   /* row 1 */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&s.tiles, 16, 16), 32u); /* tile 1 */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_tile(&s.tiles, 23, 23), s.bytes + 32);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_row(&s.tiles, 0U), s.bytes);

    lh_os_system_megadrive_tiles_set_index(&s.tiles, 8, 16, 0xAU);
    lh_os_system_megadrive_tiles_set_index(&s.tiles, 9, 16, 0x5U);
    lh_os_system_megadrive_tiles_set_index(&s.tiles, 23, 23, 0xFU);
    EXPECT_EQ(s.bytes[0], 0xA5u);
    EXPECT_EQ(s.bytes[63], 0x0Fu);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_index(&s.tiles, 8, 16), 0xAu);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_index(&s.tiles, 9, 16), 0x5u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_pair(0x3U), 0x33u);
}

TEST(megadrive_tiles, a_line_is_found_by_addition)
{
    strip s;

    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_offset(0U), 0u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_offset(3U), 1u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_offset(7U), 3u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_offset(8U), 32u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_offset(13U), 34u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_mut(&s.tiles, 16), s.bytes);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_mut(&s.tiles, 19), s.bytes + 12);
}

TEST(megadrive_tiles, a_line_writes_whole_tile_rows_bytes_and_nibbles)
{
    /* Every start and end over the two tiles, against pixel-by-pixel writes. */
    for (lh_usize_t begin = 0U; begin <= 16U; ++begin)
    {
        for (lh_usize_t end = begin; end <= 16U; ++end)
        {
            strip fast;
            strip slow;
            lh_os_system_megadrive_tiles_clear(&fast.tiles, 0x1U);
            lh_os_system_megadrive_tiles_clear(&slow.tiles, 0x1U);
            lh_os_system_megadrive_tiles_fill_line(
                lh_os_system_megadrive_tiles_get_line_mut(&fast.tiles, 18), begin, end, 0x2U);
            for (lh_usize_t x = begin; x < end; ++x)
            {
                lh_os_system_megadrive_tiles_set_index(
                    &slow.tiles, static_cast<lh_math_scalar_t>(8U + x), 18, 0x2U);
            }
            EXPECT_EQ(fast.words, slow.words) << begin << ".." << end;
        }
    }
}

TEST(megadrive_tiles, a_span_and_a_rect_are_cut_to_the_area)
{
    strip s;
    const lh_math_rect_t everything = rect(0, 0, 100, 100);
    const lh_math_rect_t corner = rect(19, 22, 50, 50);

    lh_os_system_megadrive_tiles_fill_rect(&s.tiles, &everything, 0x1U);
    for (lh_usize_t i = 0; i < 64U; ++i)
    {
        EXPECT_EQ(s.bytes[i], 0x11u) << i;
    }
    lh_os_system_megadrive_tiles_fill_rect(&s.tiles, &corner, 0x2U);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_index(&s.tiles, 19, 22), 2u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_index(&s.tiles, 23, 23), 2u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_index(&s.tiles, 18, 22), 1u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_index(&s.tiles, 19, 21), 1u);

    lh_os_system_megadrive_tiles_fill_span(&s.tiles, 9, 16, 9, 0x3U); /* x 9..17 */
    const std::vector<int> expected = {1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 1, 1};
    EXPECT_EQ(row_of(s, 16), expected);
}

TEST(megadrive_tiles, a_rect_steps_across_rows_of_tiles)
{
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_step(64U, 3U), 4u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_step(64U, 8U), 36u);

    /* 3 x 3 tiles at (0, 8); every rectangle against pixel-by-pixel writes. */
    const lh_math_rect_t area = rect(0, 8, 24, 24);
    for (lh_math_scalar_t top = 4; top < 34; top += 3)
    {
        for (lh_math_scalar_t height = 0; height < 26; height += 5)
        {
            std::vector<lh_u32_t> fast_words(3U * 3U * 8U, 0U);
            std::vector<lh_u32_t> slow_words(3U * 3U * 8U, 0U);
            lh_os_system_megadrive_tiles_t fast{};
            lh_os_system_megadrive_tiles_t slow{};
            lh_os_system_megadrive_tiles_init(
                &fast, reinterpret_cast<lh_byte_t *>(fast_words.data()), &area);
            lh_os_system_megadrive_tiles_init(
                &slow, reinterpret_cast<lh_byte_t *>(slow_words.data()), &area);
            const lh_math_rect_t r = rect(3, top, 17, height);
            lh_os_system_megadrive_tiles_fill_rect(&fast, &r, 0x7U);
            for (lh_math_scalar_t y = top; y < top + height; ++y)
            {
                for (lh_math_scalar_t x = 3; x < 20; ++x)
                {
                    if (y >= 8 && y < 32)
                    {
                        lh_os_system_megadrive_tiles_set_index(&slow, x, y, 0x7U);
                    }
                }
            }
            EXPECT_EQ(fast_words, slow_words) << top << " " << height;
        }
    }
}
