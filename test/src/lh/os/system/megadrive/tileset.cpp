/**
 * @file tileset.cpp
 * @brief The Mega Drive's tileset: the solid tile of every colour of a line of
 *        CRAM, and the tile index each of them has.
 */

#include <gtest/gtest.h>

#include <lh/os/system/megadrive/tileset.h>

#include <vector>

namespace
{

/* The tiles in RAM, word-aligned as the DMA needs them. */
struct tiles
{
    std::vector<lh_u32_t> words;
    lh_os_system_megadrive_tileset_t tileset{};

    explicit tiles(lh_u16_t address = 0U) : words(LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE / 4U, 0U)
    {
        lh_os_system_megadrive_tileset_init(&tileset, bytes(), words.size() * 4U, address, 7168U);
    }

    lh_byte_t *
    bytes()
    {
        return reinterpret_cast<lh_byte_t *>(words.data());
    }
};

} // namespace

TEST(megadrive_tileset, the_solid_tile_of_a_colour_is_its_index)
{
    tiles t;

    lh_os_system_megadrive_tileset_build(&t.tileset);

    for (lh_u8_t index = 0U; index < 16U; ++index)
    {
        const lh_byte_t *tile = t.bytes() + index * 32U;
        for (lh_usize_t byte = 0U; byte < 32U; ++byte)
        {
            EXPECT_EQ(tile[byte], static_cast<lh_byte_t>(index * 0x11U)) << index << " " << byte;
        }
    }
}

TEST(megadrive_tileset, a_tile_index_counts_from_the_address)
{
    tiles at_start(0U);
    tiles later(0x8C20U);

    EXPECT_EQ(lh_os_system_megadrive_tileset_get_tile_index(&at_start.tileset, 0U), 0u);
    EXPECT_EQ(lh_os_system_megadrive_tileset_get_tile_index(&at_start.tileset, 15U), 15u);
    /* 0x8C20 is the 1121st tile: past the 1024 a plane's map can name. */
    EXPECT_EQ(lh_os_system_megadrive_tileset_get_tile_index(&later.tileset, 0U), 1121u);
    EXPECT_EQ(lh_os_system_megadrive_tileset_get_tile_index(&later.tileset, 5U), 1126u);
}

TEST(megadrive_tileset, the_tiles_are_the_hosts)
{
    tiles t(0x0200U);

    EXPECT_EQ(lh_os_system_megadrive_tileset_get_address(&t.tileset), 0x0200u);
    EXPECT_EQ(lh_os_system_megadrive_tileset_get_capacity(&t.tileset), 512u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_budget(
                  lh_os_system_megadrive_tileset_get_upload(&t.tileset)),
              7168u);
}
