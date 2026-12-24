/**
 * @file command.cpp
 * @brief One drawing command and its bytes.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/command.h>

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

bytes
pack(const lh_draw_command_t &command)
{
    bytes out(lh_draw_command_get_packed_size(&command));
    lh_draw_command_pack(&command, out.data());
    return out;
}

} // namespace

TEST(draw_command, every_kind_has_its_size_and_none_is_not_a_command)
{
    EXPECT_EQ(lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_none), 0u);
    EXPECT_EQ(lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_fill_rect), 13u);
    EXPECT_EQ(lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_translate), 5u);
    EXPECT_EQ(lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_clip), 9u);
    EXPECT_EQ(lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_unclip), 1u);
    EXPECT_EQ(lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_blit), 11u);
    EXPECT_EQ(lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_blit_mask), 15u);
    EXPECT_EQ(lh_draw_command_get_packed_size_by_kind(
                  static_cast<lh_draw_command_kind_t>(LH_DRAW_COMMAND_KIND_COUNT)),
              0u);
    EXPECT_EQ(LH_DRAW_COMMAND_MAX_PACKED_SIZE, 15u);
}

TEST(draw_command, each_kind_is_stored_byte_for_byte)
{
    const lh_math_rect_t r = rect(1, -2, 300, 4);

    lh_draw_command_t command;
    lh_draw_command_init_fill_rect(&command, &r, 0x11223344U);
    EXPECT_EQ(pack(command), (bytes{0x01, 0x01, 0x00, 0xFE, 0xFF, 0x2C, 0x01, 0x04, 0x00, 0x44,
                                    0x33, 0x22, 0x11}));
    lh_draw_command_init_translate(&command, -1, 2);
    EXPECT_EQ(pack(command), (bytes{0x02, 0xFF, 0xFF, 0x02, 0x00}));
    lh_draw_command_init_clip(&command, &r);
    EXPECT_EQ(pack(command), (bytes{0x03, 0x01, 0x00, 0xFE, 0xFF, 0x2C, 0x01, 0x04, 0x00}));
    lh_draw_command_init_unclip(&command);
    EXPECT_EQ(pack(command), (bytes{0x04}));
}

TEST(draw_command, unpack_reads_back_what_pack_wrote)
{
    const lh_math_rect_t r = rect(-32768, 32767, 0, -1);
    lh_draw_command_t command;
    lh_draw_command_init_fill_rect(&command, &r, 0xA0B0C0D0U);
    const bytes stored = pack(command);

    lh_draw_command_t back;
    ASSERT_TRUE(lh_draw_command_try_unpack(&back, stored.data(), stored.size()));
    EXPECT_EQ(lh_draw_command_get_kind(&back), lh_draw_command_kind_fill_rect);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_command_get_rect(&back), &r));
    EXPECT_EQ(lh_draw_command_get_color(&back), 0xA0B0C0D0U);

    lh_draw_command_init_translate(&command, 7, -8);
    const bytes moved = pack(command);
    ASSERT_TRUE(lh_draw_command_try_unpack(&back, moved.data(), moved.size()));
    EXPECT_EQ(lh_draw_command_get_kind(&back), lh_draw_command_kind_translate);
    EXPECT_EQ(lh_math_point_get_x(lh_draw_command_get_offset(&back)), 7);
    EXPECT_EQ(lh_math_point_get_y(lh_draw_command_get_offset(&back)), -8);
}

TEST(draw_command, unpack_refuses_what_is_not_a_whole_command)
{
    lh_draw_command_t back;
    lh_draw_command_init_unclip(&back);
    const bytes zero{0x00};
    const bytes past{static_cast<lh_byte_t>(LH_DRAW_COMMAND_KIND_COUNT)};
    const bytes short_clip{0x03, 0x01, 0x00};

    EXPECT_FALSE(lh_draw_command_try_unpack(&back, nullptr, 0));
    EXPECT_FALSE(lh_draw_command_try_unpack(&back, zero.data(), zero.size()));
    EXPECT_FALSE(lh_draw_command_try_unpack(&back, past.data(), past.size()));
    EXPECT_FALSE(lh_draw_command_try_unpack(&back, short_clip.data(), short_clip.size()));
    EXPECT_EQ(lh_draw_command_get_kind(&back), lh_draw_command_kind_unclip);
}

TEST(draw_command, is_packable_checks_only_what_the_kind_stores)
{
    const lh_math_rect_t wide = rect(0, 0, 40000, 1);

    lh_draw_command_t command;
    lh_draw_command_init_fill_rect(&command, &wide, 0U);
    EXPECT_FALSE(lh_draw_command_is_packable(&command));
    lh_draw_command_init_clip(&command, &wide);
    EXPECT_FALSE(lh_draw_command_is_packable(&command));
    lh_draw_command_init_translate(&command, 0, 40000);
    EXPECT_FALSE(lh_draw_command_is_packable(&command));
    lh_draw_command_init_translate(&command, 0, 1);
    EXPECT_TRUE(lh_draw_command_is_packable(&command));
    lh_draw_command_init_unclip(&command);
    EXPECT_TRUE(lh_draw_command_is_packable(&command));
    lh_draw_command_set_kind(&command, lh_draw_command_kind_none);
    EXPECT_FALSE(lh_draw_command_is_packable(&command));
}
