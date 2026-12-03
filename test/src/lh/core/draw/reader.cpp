/**
 * @file reader.cpp
 * @brief Walking a stored display list.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/reader.h>

#include <vector>

namespace
{

using bytes = std::vector<lh_byte_t>;

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* Two chunks: a parent that moves and clips, and a child that fills. */
bytes
record_two_chunks()
{
    lh_array_t target;
    lh_array_init(&target, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t area = rect(0, 0, 8, 8);
    const lh_math_rect_t box = rect(1, 1, 2, 2);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_CLIPS_CHILDREN);
    lh_draw_canvas_translate(&canvas, 10, 20);
    lh_draw_canvas_clip(&canvas, &area);
    lh_draw_canvas_fill_rect(&canvas, &area, 0xFFFFFFFFU);
    lh_draw_canvas_end_chunk(&canvas);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&canvas, &box, 0x000000FFU);
    lh_draw_canvas_end_chunk(&canvas);

    const auto *begin = static_cast<const lh_byte_t *>(lh_array_get_begin(&target));
    bytes out(begin, begin + lh_array_get_size(&target));
    lh_array_deinit(&target);
    return out;
}

} // namespace

TEST(draw_reader, reads_back_every_chunk_and_command_the_canvas_wrote)
{
    const bytes list = record_two_chunks();
    lh_draw_reader_t reader;
    lh_draw_reader_init(&reader, list.data(), list.size());

    EXPECT_TRUE(lh_draw_reader_is_chunk_end(&reader));
    lh_draw_command_t command;
    EXPECT_FALSE(lh_draw_reader_try_read_command(&reader, &command));

    lh_draw_chunk_header_t header;
    ASSERT_TRUE(lh_draw_reader_try_read_chunk(&reader, &header));
    EXPECT_EQ(lh_draw_chunk_header_get_size(&header), 5u + 9u + 13u);
    EXPECT_EQ(lh_draw_chunk_header_get_flags(&header),
              LH_DRAW_CHUNK_FLAG_CLIPS_CHILDREN | LH_DRAW_CHUNK_FLAG_STATE);
    const lh_math_rect_t parent_ink = rect(10, 20, 8, 8);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_chunk_header_get_ink(&header), &parent_ink));

    const lh_draw_command_kind_t kinds[] = {
        lh_draw_command_kind_translate, lh_draw_command_kind_clip, lh_draw_command_kind_fill_rect};
    for (const lh_draw_command_kind_t kind : kinds)
    {
        ASSERT_TRUE(lh_draw_reader_try_read_command(&reader, &command));
        EXPECT_EQ(lh_draw_command_get_kind(&command), kind);
    }
    EXPECT_TRUE(lh_draw_reader_is_chunk_end(&reader));
    EXPECT_FALSE(lh_draw_reader_try_read_command(&reader, &command));
    EXPECT_FALSE(lh_draw_reader_is_end(&reader));

    ASSERT_TRUE(lh_draw_reader_try_read_chunk(&reader, &header));
    const lh_math_rect_t child_ink = rect(11, 21, 2, 2);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_chunk_header_get_ink(&header), &child_ink));
    ASSERT_TRUE(lh_draw_reader_try_read_command(&reader, &command));
    EXPECT_EQ(lh_draw_command_get_color(&command), 0x000000FFU);
    EXPECT_TRUE(lh_draw_reader_is_end(&reader));
    EXPECT_FALSE(lh_draw_reader_try_read_chunk(&reader, &header));
}

TEST(draw_reader, the_next_header_skips_the_commands_left_unread)
{
    const bytes list = record_two_chunks();
    lh_draw_reader_t reader;
    lh_draw_reader_init(&reader, list.data(), list.size());
    lh_draw_chunk_header_t header;

    ASSERT_TRUE(lh_draw_reader_try_read_chunk(&reader, &header));
    ASSERT_TRUE(lh_draw_reader_try_read_chunk(&reader, &header));
    EXPECT_EQ(lh_draw_chunk_header_get_flags(&header), LH_DRAW_CHUNK_FLAG_OPAQUE);
    EXPECT_EQ(lh_draw_reader_get_offset(&reader), list.size() - 13u);
}

TEST(draw_reader, an_empty_list_is_at_its_end)
{
    lh_draw_reader_t reader;
    lh_draw_reader_init(&reader, nullptr, 0U);

    EXPECT_TRUE(lh_draw_reader_is_end(&reader));
    lh_draw_chunk_header_t header;
    EXPECT_FALSE(lh_draw_reader_try_read_chunk(&reader, &header));
    lh_draw_command_t command;
    EXPECT_FALSE(lh_draw_reader_try_read_command(&reader, &command));
}

TEST(draw_reader, broken_bytes_are_refused_without_moving)
{
    const bytes list = record_two_chunks();
    lh_draw_reader_t reader;

    /* A header cut short. */
    lh_draw_reader_init(&reader, list.data(), LH_DRAW_CHUNK_HEADER_PACKED_SIZE - 1U);
    lh_draw_chunk_header_t header;
    EXPECT_FALSE(lh_draw_reader_try_read_chunk(&reader, &header));

    /* A size past the end of the list. */
    lh_draw_reader_init(&reader, list.data(), LH_DRAW_CHUNK_HEADER_PACKED_SIZE + 4U);
    EXPECT_FALSE(lh_draw_reader_try_read_chunk(&reader, &header));
    EXPECT_EQ(lh_draw_reader_get_chunk_end(&reader), 0u);

    /* A reserved byte that is not zero. */
    bytes reserved = list;
    reserved[11] = 1U;
    lh_draw_reader_init(&reader, reserved.data(), reserved.size());
    EXPECT_FALSE(lh_draw_reader_try_read_chunk(&reader, &header));

    /* A kind that is not a command. */
    bytes kind = list;
    kind[LH_DRAW_CHUNK_HEADER_PACKED_SIZE] = 0U;
    lh_draw_reader_init(&reader, kind.data(), kind.size());
    ASSERT_TRUE(lh_draw_reader_try_read_chunk(&reader, &header));
    lh_draw_command_t command;
    EXPECT_FALSE(lh_draw_reader_try_read_command(&reader, &command));
    EXPECT_FALSE(lh_draw_reader_is_chunk_end(&reader));
    EXPECT_EQ(lh_draw_reader_get_offset(&reader), LH_DRAW_CHUNK_HEADER_PACKED_SIZE);

    /* A command that runs past the end of its chunk: the size says 3 bytes, a translate is 5. */
    bytes short_chunk = list;
    short_chunk[0] = 3U;
    lh_draw_reader_init(&reader, short_chunk.data(), short_chunk.size());
    ASSERT_TRUE(lh_draw_reader_try_read_chunk(&reader, &header));
    EXPECT_FALSE(lh_draw_reader_try_read_command(&reader, &command));
}
