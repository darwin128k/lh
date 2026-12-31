/**
 * @file header.cpp
 * @brief The header in front of one chunk of commands.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/chunk/header.h>

#include <vector>

TEST(draw_chunk_header, is_twelve_bytes_by_the_table)
{
    lh_math_rect_t ink;
    lh_math_rect_init(&ink, -1, 2, 640, 480);
    lh_draw_chunk_header_t header;
    lh_draw_chunk_header_init(&header, 0x0102U, &ink,
                              LH_DRAW_CHUNK_FLAG_OPAQUE | LH_DRAW_CHUNK_FLAG_CLIPS_CHILDREN);
    lh_byte_t out[LH_DRAW_CHUNK_HEADER_PACKED_SIZE];
    lh_draw_chunk_header_pack(&header, out);

    EXPECT_EQ(LH_DRAW_CHUNK_HEADER_PACKED_SIZE, 12u);
    EXPECT_EQ(std::vector<lh_byte_t>(out, out + sizeof(out)),
              (std::vector<lh_byte_t>{0x02, 0x01, 0xFF, 0xFF, 0x02, 0x00, 0x80, 0x02, 0xE0, 0x01,
                                      0x05, 0x00}));

    lh_draw_chunk_header_t back;
    ASSERT_TRUE(lh_draw_chunk_header_try_unpack(&back, out));
    EXPECT_EQ(lh_draw_chunk_header_get_size(&back), 0x0102U);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_chunk_header_get_ink(&back), &ink));
    EXPECT_EQ(lh_draw_chunk_header_get_flags(&back), 0x05U);
}

TEST(draw_chunk_header, a_reserved_byte_that_is_not_zero_is_refused)
{
    const lh_byte_t stored[LH_DRAW_CHUNK_HEADER_PACKED_SIZE] = {3, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 1};
    lh_math_rect_t ink;
    lh_math_rect_init(&ink, 5, 6, 7, 8);
    lh_draw_chunk_header_t header;
    lh_draw_chunk_header_init(&header, 9U, &ink, LH_DRAW_CHUNK_FLAG_NONE);

    EXPECT_FALSE(lh_draw_chunk_header_try_unpack(&header, stored));
    EXPECT_EQ(lh_draw_chunk_header_get_size(&header), 9U);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_chunk_header_get_ink(&header), &ink));
}

TEST(draw_chunk_header, is_packable_when_the_ink_is)
{
    lh_math_rect_t ink;
    lh_math_rect_init(&ink, 0, 0, 32767, 32767);
    lh_draw_chunk_header_t header;
    lh_draw_chunk_header_init(&header, 0U, &ink, LH_DRAW_CHUNK_FLAG_NONE);
    EXPECT_TRUE(lh_draw_chunk_header_is_packable(&header));
    lh_math_rect_set_width(lh_draw_chunk_header_get_ink_mut(&header), 32768);
    EXPECT_FALSE(lh_draw_chunk_header_is_packable(&header));
}
