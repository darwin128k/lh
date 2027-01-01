/**
 * @file command.c
 * @brief One drawing command and its bytes.
 */

#include <lh/core/draw/command.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_math_rect_t
command_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

lh_test_block_t
pack(const lh_draw_command_t *command)
{
    lh_test_block_t out = lh_test_block_from_byte(0u, lh_draw_command_get_packed_size(command));
    lh_draw_command_pack(command, out.data);
    return out;
}

lh_void
draw_command_every_kind_has_its_size_and_none_is_not_a_command(lh_test_t *test)
{
    lh_test_check_eq(test, lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_none), 0u);
    lh_test_check_eq(test, lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_fill_rect),
                     13u);
    lh_test_check_eq(test, lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_translate),
                     5u);
    lh_test_check_eq(test, lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_clip), 9u);
    lh_test_check_eq(test, lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_unclip),
                     1u);
    lh_test_check_eq(test, lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_blit), 11u);
    lh_test_check_eq(test, lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_blit_mask),
                     15u);
    lh_test_check_eq(
        test,
        lh_draw_command_get_packed_size_by_kind((lh_draw_command_kind_t)LH_DRAW_COMMAND_KIND_COUNT),
        0u);
    lh_test_check_eq(test, LH_DRAW_COMMAND_MAX_PACKED_SIZE, 15u);
}

lh_void
draw_command_each_kind_is_stored_byte_for_byte(lh_test_t *test)
{
    const lh_math_rect_t r = command_rect(1, -2, 300, 4);

    lh_draw_command_t command;
    lh_draw_command_init_fill_rect(&command, &r, 0x11223344U);
    lh_test_check_block_eq(test, pack(&command),
                           (lh_test_block_of(0x01, 0x01, 0x00, 0xFE, 0xFF, 0x2C, 0x01, 0x04, 0x00,
                                             0x44, 0x33, 0x22, 0x11)));
    lh_draw_command_init_translate(&command, -1, 2);
    lh_test_check_block_eq(test, pack(&command), (lh_test_block_of(0x02, 0xFF, 0xFF, 0x02, 0x00)));
    lh_draw_command_init_clip(&command, &r);
    lh_test_check_block_eq(
        test, pack(&command),
        (lh_test_block_of(0x03, 0x01, 0x00, 0xFE, 0xFF, 0x2C, 0x01, 0x04, 0x00)));
    lh_draw_command_init_unclip(&command);
    lh_test_check_block_eq(test, pack(&command), (lh_test_block_of(0x04)));
}

lh_void
draw_command_unpack_reads_back_what_pack_wrote(lh_test_t *test)
{
    const lh_math_rect_t r = command_rect(-32768, 32767, 0, -1);
    lh_draw_command_t command;
    lh_draw_command_init_fill_rect(&command, &r, 0xA0B0C0D0U);
    const lh_test_block_t stored = pack(&command);

    lh_draw_command_t back;
    lh_test_require(test, lh_draw_command_try_unpack(&back, stored.data, stored.size));
    lh_test_check_eq(test, lh_draw_command_get_kind(&back), lh_draw_command_kind_fill_rect);
    lh_test_check(test, lh_math_rect_eq(lh_draw_command_get_rect(&back), &r));
    lh_test_check_eq(test, lh_draw_command_get_color(&back), 0xA0B0C0D0U);

    lh_draw_command_init_translate(&command, 7, -8);
    const lh_test_block_t moved = pack(&command);
    lh_test_require(test, lh_draw_command_try_unpack(&back, moved.data, moved.size));
    lh_test_check_eq(test, lh_draw_command_get_kind(&back), lh_draw_command_kind_translate);
    lh_test_check_eq(test, lh_math_point_get_x(lh_draw_command_get_offset(&back)), 7);
    lh_test_check_eq(test, lh_math_point_get_y(lh_draw_command_get_offset(&back)), -8);
}

lh_void
draw_command_unpack_refuses_what_is_not_a_whole_command(lh_test_t *test)
{
    lh_draw_command_t back;
    lh_draw_command_init_unclip(&back);
    const lh_byte_t zero[] = {0x00};
    const lh_byte_t past[] = {(lh_byte_t)LH_DRAW_COMMAND_KIND_COUNT};
    const lh_byte_t short_clip[] = {0x03, 0x01, 0x00};

    lh_test_check(test, !lh_draw_command_try_unpack(&back, lh_null, 0));
    lh_test_check(test, !lh_draw_command_try_unpack(&back, zero, (sizeof(zero) / sizeof(zero[0]))));
    lh_test_check(test, !lh_draw_command_try_unpack(&back, past, (sizeof(past) / sizeof(past[0]))));
    lh_test_check(test, !lh_draw_command_try_unpack(&back, short_clip,
                                                    (sizeof(short_clip) / sizeof(short_clip[0]))));
    lh_test_check_eq(test, lh_draw_command_get_kind(&back), lh_draw_command_kind_unclip);
}

lh_void
draw_command_is_packable_checks_only_what_the_kind_stores(lh_test_t *test)
{
    const lh_math_rect_t wide = command_rect(0, 0, 40000, 1);

    lh_draw_command_t command;
    lh_draw_command_init_fill_rect(&command, &wide, 0U);
    lh_test_check(test, !lh_draw_command_is_packable(&command));
    lh_draw_command_init_clip(&command, &wide);
    lh_test_check(test, !lh_draw_command_is_packable(&command));
    lh_draw_command_init_translate(&command, 0, 40000);
    lh_test_check(test, !lh_draw_command_is_packable(&command));
    lh_draw_command_init_translate(&command, 0, 1);
    lh_test_check(test, lh_draw_command_is_packable(&command));
    lh_draw_command_init_unclip(&command);
    lh_test_check(test, lh_draw_command_is_packable(&command));
    lh_draw_command_set_kind(&command, lh_draw_command_kind_none);
    lh_test_check(test, !lh_draw_command_is_packable(&command));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_command, every_kind_has_its_size_and_none_is_not_a_command),
    lh_test_entry_of(draw_command, each_kind_is_stored_byte_for_byte),
    lh_test_entry_of(draw_command, unpack_reads_back_what_pack_wrote),
    lh_test_entry_of(draw_command, unpack_refuses_what_is_not_a_whole_command),
    lh_test_entry_of(draw_command, is_packable_checks_only_what_the_kind_stores),
};

const lh_test_list_t lh_core_draw_command_tests = lh_test_list_initializer(entries);
