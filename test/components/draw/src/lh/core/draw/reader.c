/**
 * @file reader.c
 * @brief Walking a stored display list.
 */

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/reader.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_math_rect_t
reader_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* Two chunks: a parent that moves and clips, and a child that fills. */
lh_test_block_t
record_two_chunks(lh_void)
{
    lh_array_t target;
    lh_array_init(&target, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t area = reader_rect(0, 0, 8, 8);
    const lh_math_rect_t box = reader_rect(1, 1, 2, 2);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_CLIPS_CHILDREN);
    lh_draw_canvas_translate(&canvas, 10, 20);
    lh_draw_canvas_clip(&canvas, &area);
    lh_draw_canvas_fill_rect(&canvas, &area, 0xFFFFFFFFU);
    lh_draw_canvas_end_chunk(&canvas);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&canvas, &box, 0x000000FFU);
    lh_draw_canvas_end_chunk(&canvas);

    const lh_byte_t *begin = (const lh_byte_t *)lh_array_get_begin(&target);
    lh_test_block_t out = lh_test_block_from(begin, lh_array_get_size(&target));
    lh_array_deinit(&target);
    return out;
}

lh_void
draw_reader_reads_back_every_chunk_and_command_the_canvas_wrote(lh_test_t *test)
{
    const lh_test_block_t list = record_two_chunks();
    lh_draw_reader_t reader;
    lh_draw_reader_init(&reader, list.data, list.size);

    lh_test_check(test, lh_draw_reader_is_chunk_end(&reader));
    lh_draw_command_t command;
    lh_test_check(test, !lh_draw_reader_try_read_command(&reader, &command));

    lh_draw_chunk_header_t header;
    lh_test_require(test, lh_draw_reader_try_read_chunk(&reader, &header));
    lh_test_check_eq(test, lh_draw_chunk_header_get_size(&header), 5u + 9u + 13u);
    lh_test_check_eq(test, lh_draw_chunk_header_get_flags(&header),
                     LH_DRAW_CHUNK_FLAG_CLIPS_CHILDREN | LH_DRAW_CHUNK_FLAG_STATE);
    const lh_math_rect_t parent_ink = reader_rect(10, 20, 8, 8);
    lh_test_check(test, lh_math_rect_eq(lh_draw_chunk_header_get_ink(&header), &parent_ink));

    const lh_draw_command_kind_t kinds[] = {
        lh_draw_command_kind_translate, lh_draw_command_kind_clip, lh_draw_command_kind_fill_rect};
    for (lh_usize_t i_kind = 0; i_kind < sizeof(kinds) / sizeof(kinds[0]); ++i_kind)
    {
        const lh_draw_command_kind_t kind = kinds[i_kind];

        lh_test_require(test, lh_draw_reader_try_read_command(&reader, &command));
        lh_test_check_eq(test, (int)lh_draw_command_get_kind(&command), (int)kind);
    }
    lh_test_check(test, lh_draw_reader_is_chunk_end(&reader));
    lh_test_check(test, !lh_draw_reader_try_read_command(&reader, &command));
    lh_test_check(test, !lh_draw_reader_is_end(&reader));

    lh_test_require(test, lh_draw_reader_try_read_chunk(&reader, &header));
    const lh_math_rect_t child_ink = reader_rect(11, 21, 2, 2);
    lh_test_check(test, lh_math_rect_eq(lh_draw_chunk_header_get_ink(&header), &child_ink));
    lh_test_require(test, lh_draw_reader_try_read_command(&reader, &command));
    lh_test_check_eq(test, lh_draw_command_get_color(&command), 0x000000FFU);
    lh_test_check(test, lh_draw_reader_is_end(&reader));
    lh_test_check(test, !lh_draw_reader_try_read_chunk(&reader, &header));
}

lh_void
draw_reader_the_next_header_skips_the_commands_left_unread(lh_test_t *test)
{
    const lh_test_block_t list = record_two_chunks();
    lh_draw_reader_t reader;
    lh_draw_reader_init(&reader, list.data, list.size);
    lh_draw_chunk_header_t header;

    lh_test_require(test, lh_draw_reader_try_read_chunk(&reader, &header));
    lh_test_require(test, lh_draw_reader_try_read_chunk(&reader, &header));
    lh_test_check_eq(test, lh_draw_chunk_header_get_flags(&header), LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_test_check_eq(test, lh_draw_reader_get_offset(&reader), list.size - 13u);
}

lh_void
draw_reader_an_empty_list_is_at_its_end(lh_test_t *test)
{
    lh_draw_reader_t reader;
    lh_draw_reader_init(&reader, lh_null, 0U);

    lh_test_check(test, lh_draw_reader_is_end(&reader));
    lh_draw_chunk_header_t header;
    lh_test_check(test, !lh_draw_reader_try_read_chunk(&reader, &header));
    lh_draw_command_t command;
    lh_test_check(test, !lh_draw_reader_try_read_command(&reader, &command));
}

lh_void
draw_reader_broken_bytes_are_refused_without_moving(lh_test_t *test)
{
    const lh_test_block_t list = record_two_chunks();
    lh_draw_reader_t reader;

    /* A header cut short. */
    lh_draw_reader_init(&reader, list.data, LH_DRAW_CHUNK_HEADER_PACKED_SIZE - 1U);
    lh_draw_chunk_header_t header;
    lh_test_check(test, !lh_draw_reader_try_read_chunk(&reader, &header));

    /* A size past the end of the list. */
    lh_draw_reader_init(&reader, list.data, LH_DRAW_CHUNK_HEADER_PACKED_SIZE + 4U);
    lh_test_check(test, !lh_draw_reader_try_read_chunk(&reader, &header));
    lh_test_check_eq(test, lh_draw_reader_get_chunk_end(&reader), 0u);

    /* A reserved byte that is not zero. */
    lh_test_block_t reserved = list;
    reserved.data[11] = 1U;
    lh_draw_reader_init(&reader, reserved.data, reserved.size);
    lh_test_check(test, !lh_draw_reader_try_read_chunk(&reader, &header));

    /* A kind that is not a command. */
    lh_test_block_t kind = list;
    kind.data[LH_DRAW_CHUNK_HEADER_PACKED_SIZE] = 0U;
    lh_draw_reader_init(&reader, kind.data, kind.size);
    lh_test_require(test, lh_draw_reader_try_read_chunk(&reader, &header));
    lh_draw_command_t command;
    lh_test_check(test, !lh_draw_reader_try_read_command(&reader, &command));
    lh_test_check(test, !lh_draw_reader_is_chunk_end(&reader));
    lh_test_check_eq(test, lh_draw_reader_get_offset(&reader), LH_DRAW_CHUNK_HEADER_PACKED_SIZE);

    /* A command that runs past the end of its chunk: the size says 3 bytes, a translate is 5. */
    lh_test_block_t short_chunk = list;
    short_chunk.data[0] = 3U;
    lh_draw_reader_init(&reader, short_chunk.data, short_chunk.size);
    lh_test_require(test, lh_draw_reader_try_read_chunk(&reader, &header));
    lh_test_check(test, !lh_draw_reader_try_read_command(&reader, &command));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_reader, reads_back_every_chunk_and_command_the_canvas_wrote),
    lh_test_entry_of(draw_reader, the_next_header_skips_the_commands_left_unread),
    lh_test_entry_of(draw_reader, an_empty_list_is_at_its_end),
    lh_test_entry_of(draw_reader, broken_bytes_are_refused_without_moving),
};

const lh_test_list_t lh_core_draw_reader_tests = lh_test_list_initializer(entries);
