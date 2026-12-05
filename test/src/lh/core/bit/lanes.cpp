/**
 * @file lanes.cpp
 * @brief The four 16-bit lanes of a 64-bit word.
 */

#include <gtest/gtest.h>

#include <lh/core/bit/lanes.h>
#include <lh/core/math/ops.h>
#include <lh/core/size.h>

namespace
{

/* Four lanes out of four byte values: lane 0 is a, lane 3 is d. */
lh_u64_t
lanes_of_bytes(lh_u32_t a, lh_u32_t b, lh_u32_t c, lh_u32_t d)
{
    return lh_bit_lanes_widen_u32(a | (b << 8) | (c << 16) | (d << 24));
}

/* Four lanes out of four 16-bit values, without going through bytes. */
lh_u64_t
lanes_of_values(lh_u32_t a, lh_u32_t b, lh_u32_t c, lh_u32_t d)
{
    return static_cast<lh_u64_t>(a) | (static_cast<lh_u64_t>(b) << 16) |
           (static_cast<lh_u64_t>(c) << 32) | (static_cast<lh_u64_t>(d) << 48);
}

/* The value of the lane at index 0..3. */
lh_u32_t
lane_at(lh_u64_t lanes, lh_usize_t lane)
{
    return static_cast<lh_u32_t>((lanes >> (lane * 16U)) & 0xFFFFU);
}

/* The lane values worth trying: the ends, the halves and the top of what a
   blend of 8-bit channels can reach. */
const lh_u32_t interesting[] = {0U, 1U, 127U, 128U, 254U, 255U, 256U, 32640U, 65025U, 65152U};

const lh_usize_t interesting_count = sizeof(interesting) / sizeof(interesting[0]);

} // namespace

TEST(bit_lanes, widen_puts_each_byte_in_its_own_lane)
{
    EXPECT_EQ(lh_bit_lanes_widen_u32(0xAABBCCDDU), 0x00AA00BB00CC00DDULL);
    EXPECT_EQ(lh_bit_lanes_widen_u32(0U), 0ULL);
    EXPECT_EQ(lh_bit_lanes_widen_u32(0xFFFFFFFFU), 0x00FF00FF00FF00FFULL);
    EXPECT_EQ(lh_bit_lanes_widen_u32(0x000000FFU), 0x00000000000000FFULL);
    EXPECT_EQ(lh_bit_lanes_widen_u32(0xFF000000U), 0x00FF000000000000ULL);
}

TEST(bit_lanes, narrow_brings_the_four_lanes_back)
{
    EXPECT_EQ(lh_bit_lanes_narrow_u32(0x00AA00BB00CC00DDULL), 0xAABBCCDDU);
    EXPECT_EQ(lh_bit_lanes_narrow_u32(0ULL), 0U);
    EXPECT_EQ(lh_bit_lanes_narrow_u32(0x00FF00FF00FF00FFULL), 0xFFFFFFFFU);
    EXPECT_EQ(lh_bit_lanes_narrow_u32(0x00000000000000FFULL), 0x000000FFU);
    EXPECT_EQ(lh_bit_lanes_narrow_u32(0x00FF000000000000ULL), 0xFF000000U);
}

TEST(bit_lanes, widen_then_narrow_round_trips)
{
    /* Every byte value in every position, then whole words from a fixed sequence. */
    for (lh_u32_t byte = 0U; byte < 256U; ++byte)
    {
        for (lh_u32_t shift = 0U; shift < 32U; shift += 8U)
        {
            const lh_u32_t value = byte << shift;
            EXPECT_EQ(lh_bit_lanes_narrow_u32(lh_bit_lanes_widen_u32(value)), value);
        }
    }

    lh_u32_t state = 20261204U;
    for (lh_u32_t i = 0U; i < 100000U; ++i)
    {
        state = state * 1664525U + 1013904223U;
        EXPECT_EQ(lh_bit_lanes_narrow_u32(lh_bit_lanes_widen_u32(state)), state);
    }
}

TEST(bit_lanes, a_lane_multiplied_by_a_byte_stays_in_its_lane)
{
    /* What a blend does before it divides: every lane times 255, the largest a
       byte can be. Nothing may spill into the next lane. */
    for (lh_u32_t byte = 0U; byte < 256U; ++byte)
    {
        const lh_u64_t lanes = lh_bit_lanes_widen_u32(byte * 0x01010101U) * 255U;
        for (lh_usize_t lane = 0U; lane < 4U; ++lane)
        {
            ASSERT_EQ(lane_at(lanes, lane), byte * 255U) << "byte " << byte << ", lane " << lane;
        }
    }
}

TEST(bit_lanes, a_lane_divided_by_255_is_rounded_to_nearest)
{
    /* Every lane value the brick takes, against the one formula that defines the
       division: (x + 127) / 255. */
    for (lh_u32_t x = 0U; x <= 65152U; ++x)
    {
        ASSERT_EQ(lane_at(lh_bit_lanes_div_255_round(static_cast<lh_u64_t>(x)), 0U),
                  lh_math_div_round(x, 255U))
            << "lane " << x;
    }
}

TEST(bit_lanes, four_lanes_are_divided_at_once)
{
    /* Every four of the interesting values in the four lanes at once: each lane
       gets its own answer, and no lane's carry reaches its neighbour. */
    for (lh_usize_t a = 0U; a < interesting_count; ++a)
    {
        for (lh_usize_t b = 0U; b < interesting_count; ++b)
        {
            for (lh_usize_t c = 0U; c < interesting_count; ++c)
            {
                for (lh_usize_t d = 0U; d < interesting_count; ++d)
                {
                    const lh_u64_t lanes = lanes_of_values(interesting[a], interesting[b],
                                                           interesting[c], interesting[d]);
                    const lh_u64_t divided = lh_bit_lanes_div_255_round(lanes);
                    for (lh_usize_t lane = 0U; lane < 4U; ++lane)
                    {
                        ASSERT_EQ(lane_at(divided, lane),
                                  lh_math_div_round(interesting[lane == 0U   ? a
                                                                : lane == 1U ? b
                                                                : lane == 2U ? c
                                                                             : d],
                                                    255U))
                            << "lanes " << interesting[a] << ' ' << interesting[b] << ' '
                            << interesting[c] << ' ' << interesting[d] << ", lane " << lane;
                    }
                }
            }
        }
    }
}

TEST(bit_lanes, lanes_of_bytes_are_the_same_as_lanes_of_values)
{
    EXPECT_EQ(lanes_of_bytes(0xDDU, 0xCCU, 0xBBU, 0xAAU),
              lanes_of_values(0xDDU, 0xCCU, 0xBBU, 0xAAU));
}
