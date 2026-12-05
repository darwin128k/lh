/**
 * @file tiles.cpp
 * @brief A buffer of 4-bit tiles in the Mega Drive's layout, by columns and by
 *        rows.
 */

#include <gtest/gtest.h>

#include <lh/os/system/megadrive/tiles.h>

#include <cstring>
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

/* Tiles over an area, in words so the bytes are aligned as long writes need. */
struct buffer
{
    std::vector<lh_u32_t> words;
    lh_os_system_megadrive_tiles_t tiles{};

    explicit buffer(const lh_math_rect_t &area, lh_os_system_megadrive_tiles_order_t order =
                                                    lh_os_system_megadrive_tiles_order_columns)
        : words(static_cast<std::size_t>(lh_math_rect_get_width(&area) / 8 *
                                         lh_math_rect_get_height(&area)),
                0U)
    {
        lh_os_system_megadrive_tiles_init(&tiles, bytes(), &area, order);
    }

    lh_byte_t *
    bytes()
    {
        return reinterpret_cast<lh_byte_t *>(words.data());
    }
};

} // namespace

TEST(megadrive_tiles, a_pixel_lives_where_the_vdp_reads_it)
{
    buffer b(rect(8, 16, 16, 16)); /* 2 x 2 tiles */

    EXPECT_EQ(lh_os_system_megadrive_tiles_get_columns(&b.tiles), 2u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_rows(&b.tiles), 2u);
    EXPECT_TRUE(lh_os_system_megadrive_tiles_is_by_columns(&b.tiles));
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_lines(&b.tiles), 2u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_tiles(&b.tiles), 2u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_size_of_bytes(&b.tiles), 64u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_step_across(&b.tiles), 64u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_step_down(&b.tiles), 32u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_size_of_bytes(&b.tiles), 128u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&b.tiles, 8, 16), 0u);   /* pair 0 */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&b.tiles, 11, 16), 1u);  /* pair 1 */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&b.tiles, 8, 17), 4u);   /* row 1 */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&b.tiles, 8, 24), 32u);  /* tile below */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&b.tiles, 16, 16), 64u); /* next column */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line(&b.tiles, 1U), b.bytes() + 64);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_column(&b.tiles, 1U), 1u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_row(&b.tiles, 1U), 0u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_run_rows(&b.tiles, 3U, 12U), 12u);

    lh_os_system_megadrive_tiles_set_index(&b.tiles, 8, 16, 0xAU);
    lh_os_system_megadrive_tiles_set_index(&b.tiles, 9, 16, 0x5U);
    lh_os_system_megadrive_tiles_set_index(&b.tiles, 23, 31, 0xFU);
    EXPECT_EQ(b.bytes()[0], 0xA5u);
    EXPECT_EQ(b.bytes()[127], 0x0Fu);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_index(&b.tiles, 8, 16), 0xAu);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_index(&b.tiles, 9, 16), 0x5u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_index(&b.tiles, 23, 31), 0xFu);
}

TEST(megadrive_tiles, by_rows_a_line_is_a_row_of_tiles)
{
    buffer b(rect(8, 16, 24, 16), lh_os_system_megadrive_tiles_order_rows); /* 3 x 2 tiles */

    EXPECT_FALSE(lh_os_system_megadrive_tiles_is_by_columns(&b.tiles));
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_lines(&b.tiles), 2u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_tiles(&b.tiles), 3u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_size_of_bytes(&b.tiles), 96u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_size_of_bytes(&b.tiles), 192u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_step_across(&b.tiles), 32u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_step_down(&b.tiles), 96u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&b.tiles, 8, 17), 4u);   /* row 1 */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&b.tiles, 16, 16), 32u); /* tile right */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&b.tiles, 8, 24), 96u);  /* tile below */
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_offset(&b.tiles, 27, 31), 96u + 64u + 28u + 1u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line(&b.tiles, 1U), b.bytes() + 96);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_column(&b.tiles, 1U), 0u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_line_row(&b.tiles, 1U), 1u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_run_rows(&b.tiles, 3U, 12U), 5u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_run_rows(&b.tiles, 3U, 2U), 2u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_run_rows(&b.tiles, 8U, 8U), 8u);
}

TEST(megadrive_tiles, a_row_and_its_mask_in_memory_order)
{
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_pair(0x3U), 0x33u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_word(0x3U), 0x33333333u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_mask(0U, 8U), 0xFFFFFFFFu);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_mask(3U, 3U), 0u);

    const lh_u32_t mask = lh_os_system_megadrive_tiles_get_mask(1U, 5U); /* pixels 1..4 */
    lh_byte_t bytes[4];
    std::memcpy(bytes, &mask, sizeof(bytes));
    EXPECT_EQ(bytes[0], 0x0Fu);
    EXPECT_EQ(bytes[1], 0xFFu);
    EXPECT_EQ(bytes[2], 0xF0u);
    EXPECT_EQ(bytes[3], 0x00u);
}

TEST(megadrive_tiles, a_column_is_filled_whole_or_through_its_mask)
{
    lh_u32_t rows[3] = {0x11111111U, 0x11111111U, 0x11111111U};
    lh_os_system_megadrive_tiles_fill_column(rows, 2U, 0x22222222U, 0xFFFFFFFFU);
    EXPECT_EQ(rows[0], 0x22222222u);
    EXPECT_EQ(rows[1], 0x22222222u);
    EXPECT_EQ(rows[2], 0x11111111u);
    lh_os_system_megadrive_tiles_fill_column(rows + 2, 1U, 0x33333333U, 0x0000FFFFU);
    EXPECT_EQ(rows[2], 0x11113333u);
}

TEST(megadrive_tiles, a_rect_matches_pixel_by_pixel_writes)
{
    /* 3 x 3 tiles at (8, 8), in both orders; rectangles over every edge,
       against set_index. */
    const lh_math_rect_t area = rect(8, 8, 24, 24);
    for (const lh_os_system_megadrive_tiles_order_t order :
         {lh_os_system_megadrive_tiles_order_columns, lh_os_system_megadrive_tiles_order_rows})
    {
        for (lh_math_scalar_t left = 5; left < 34; left += 3)
        {
            for (lh_math_scalar_t width = 0; width < 30; width += 7)
            {
                for (lh_math_scalar_t top = 6; top < 34; top += 5)
                {
                    const lh_math_scalar_t height = 13;
                    buffer fast(area, order);
                    buffer slow(area, order);
                    const lh_math_rect_t r = rect(left, top, width, height);
                    lh_os_system_megadrive_tiles_fill_rect(&fast.tiles, &r, 0x7U);
                    for (lh_math_scalar_t y = top; y < top + height; ++y)
                    {
                        for (lh_math_scalar_t x = left; x < left + width; ++x)
                        {
                            if (x >= 8 && x < 32 && y >= 8 && y < 32)
                            {
                                lh_os_system_megadrive_tiles_set_index(&slow.tiles, x, y, 0x7U);
                            }
                        }
                    }
                    EXPECT_EQ(fast.words, slow.words)
                        << int(order) << " " << left << " " << width << " " << top;
                }
            }
        }
    }
}

TEST(megadrive_tiles, a_span_and_a_clear)
{
    buffer b(rect(0, 0, 16, 8));
    lh_os_system_megadrive_tiles_clear(&b.tiles, 0x1U);
    for (lh_usize_t i = 0; i < 64U; ++i)
    {
        EXPECT_EQ(b.bytes()[i], 0x11u) << i;
    }
    lh_os_system_megadrive_tiles_fill_span(&b.tiles, 3, 2, 9, 0x2U); /* x 3..11 */
    for (lh_math_scalar_t x = 0; x < 16; ++x)
    {
        const bool inside = x >= 3 && x < 12;
        EXPECT_EQ(lh_os_system_megadrive_tiles_get_index(&b.tiles, x, 2), inside ? 2u : 1u) << x;
        EXPECT_EQ(lh_os_system_megadrive_tiles_get_index(&b.tiles, x, 3), 1u) << x;
    }
}

TEST(megadrive_tiles, fill_rect_inside_matches_fill_rect_and_ignores_empty)
{
    const lh_math_rect_t area = rect(8, 8, 24, 16);
    for (const lh_os_system_megadrive_tiles_order_t order :
         {lh_os_system_megadrive_tiles_order_columns, lh_os_system_megadrive_tiles_order_rows})
    {
        buffer clipped(area, order);
        buffer direct(area, order);
        const lh_math_rect_t inside = rect(11, 10, 17, 11);
        const lh_math_rect_t empty = rect(11, 10, 0, 5);
        lh_os_system_megadrive_tiles_fill_rect(&clipped.tiles, &inside, 0x5U);
        lh_os_system_megadrive_tiles_fill_rect_inside(&direct.tiles, &inside, 0x5U);
        lh_os_system_megadrive_tiles_fill_rect_inside(&direct.tiles, &empty, 0x9U);
        EXPECT_EQ(direct.words, clipped.words);
    }
}
