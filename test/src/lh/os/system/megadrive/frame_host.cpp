/**
 * @file frame_host.cpp
 * @brief The Mega Drive's frame host: the chain a frame goes through, owned by
 *        one entity — what a list drawn through it puts in the plane's map.
 *
 * Only the pure half is played here — `init`, the getters, `try_play` and
 * `play`. The port half (`flush`, `try_frame`, `frame`) sends the map to VRAM
 * by DMA in vertical blank and means nothing without the VDP; it is checked
 * where the VDP is (bench/megadrive/).
 */

#include <gtest/gtest.h>

#include <lh/core/draw/canvas.h>
#include <lh/expect/death.h>
#include <lh/os/system/megadrive/frame/host.h>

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

/* Four colours of a line of CRAM, as `0xRRGGBBAA`: black, red, green, blue. */
const lh_u32_t colors[] = {0x000000FFU, 0xFF0000FFU, 0x00FF00FFU, 0x0000FFFFU};

/* The same four with red and green swapped: the same list has to put other
   indices in the map through it. */
const lh_u32_t swapped_colors[] = {0x000000FFU, 0x00FF00FFU, 0xFF0000FFU, 0x0000FFFFU};

/* One fill of a list: where it lands, in pixels, and with which colour. */
struct fill
{
    lh_math_scalar_t x, y, w, h;
    lh_u32_t color;
};

using chunk = std::vector<fill>;

/* Record the chunks as a display list: one chunk of fills each. */
bytes
record(const std::vector<chunk> &chunks)
{
    lh_array_t target;
    lh_array_init(&target, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &target);

    for (const chunk &c : chunks)
    {
        lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
        for (const fill &f : c)
        {
            const lh_math_rect_t r = rect(f.x, f.y, f.w, f.h);
            lh_draw_canvas_fill_rect(&canvas, &r, f.color);
        }
        lh_draw_canvas_end_chunk(&canvas);
    }

    const auto *data = static_cast<const lh_byte_t *>(lh_array_get_begin(&target));
    bytes out(data, data + lh_array_get_size(&target));
    lh_array_deinit(&target);
    return out;
}

/* What the host does not own — the solid tiles, the plane's map in RAM and
   the colours — and the host wired to them. The tileset sits at 0x1000 in
   VRAM, so a cell names the tile 128 + the colour's index and the map is seen
   to name tiles, not indices. */
struct frame
{
    std::vector<lh_u32_t> tiles;
    std::vector<lh_u32_t> cells;
    lh_os_system_megadrive_tileset_t tileset{};
    lh_os_system_megadrive_frame_host_t host{};

    explicit frame(const lh_u32_t *palette = colors)
        : tiles(LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE / 4U, 0U),
          cells(LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS * 2U / 4U, 0U)
    {
        lh_os_system_megadrive_tileset_init(&tileset, tile_bytes(), tiles.size() * 4U, 0x1000U,
                                            7168U);
        lh_os_system_megadrive_tileset_build(&tileset);
        lh_os_system_megadrive_frame_host_init(&host, cell_bytes(),
                                               LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS, 0xC000U,
                                               &tileset, palette, 4U, 7168U);
    }

    lh_byte_t *
    tile_bytes()
    {
        return reinterpret_cast<lh_byte_t *>(tiles.data());
    }

    lh_byte_t *
    cell_bytes()
    {
        return reinterpret_cast<lh_byte_t *>(cells.data());
    }

    const lh_byte_t *
    cell_bytes() const
    {
        return reinterpret_cast<const lh_byte_t *>(cells.data());
    }

    /* The tile a cell has to name to show the colour at @p index. */
    lh_u16_t
    tile(lh_u8_t index) const
    {
        return lh_os_system_megadrive_tileset_get_tile_index(&tileset, index);
    }

    /* What the cell at (@p column, @p row) of the plane's map names. */
    lh_u16_t
    cell(lh_usize_t column, lh_usize_t row) const
    {
        return lh_os_system_megadrive_draw_map_get_cell(
            cell_bytes(), row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS + column);
    }
};

} // namespace

TEST(megadrive_frame_host, a_list_draws_the_cells_its_fills_cover)
{
    frame f;
    const lh_math_rect_t screen = rect(0, 0, 320, 224);
    const bytes list = record({{fill{8, 16, 16, 16, 0x0000FFFFU}, fill{64, 0, 8, 8, 0xFF0000FFU}}});

    ASSERT_TRUE(
        lh_os_system_megadrive_frame_host_try_play(&f.host, list.data(), list.size(), &screen));

    /* Blue is the palette's index 3 and red its index 1: the cells name the
       tiles of those colours. Both rectangles are on the 8-pixel grid. */
    EXPECT_EQ(f.cell(1, 2), f.tile(3));
    EXPECT_EQ(f.cell(2, 2), f.tile(3));
    EXPECT_EQ(f.cell(1, 3), f.tile(3));
    EXPECT_EQ(f.cell(2, 3), f.tile(3));
    EXPECT_EQ(f.cell(8, 0), f.tile(1));
    /* The cells around them are still the backdrop. */
    EXPECT_EQ(f.cell(0, 2), f.tile(0));
    EXPECT_EQ(f.cell(3, 2), f.tile(0));
    EXPECT_EQ(f.cell(1, 1), f.tile(0));
    EXPECT_EQ(f.cell(1, 4), f.tile(0));
    EXPECT_EQ(f.cell(7, 0), f.tile(0));
    EXPECT_EQ(f.cell(9, 0), f.tile(0));
}

TEST(megadrive_frame_host, a_rectangle_off_the_grid_is_rounded_out)
{
    frame f;
    const lh_math_rect_t screen = rect(0, 0, 320, 224);
    const bytes list = record({{fill{9, 9, 8, 8, 0x00FF00FFU}}});

    ASSERT_TRUE(
        lh_os_system_megadrive_frame_host_try_play(&f.host, list.data(), list.size(), &screen));

    /* Pixels 9..17 are the cells 1 and 2, and whole cells are what a cell of
       the map can show: the map backend's contract (S4), which a host inherits
       and does not soften. */
    EXPECT_EQ(f.cell(1, 1), f.tile(2));
    EXPECT_EQ(f.cell(2, 1), f.tile(2));
    EXPECT_EQ(f.cell(1, 2), f.tile(2));
    EXPECT_EQ(f.cell(2, 2), f.tile(2));
    EXPECT_EQ(f.cell(0, 1), f.tile(0));
    EXPECT_EQ(f.cell(3, 1), f.tile(0));
    EXPECT_EQ(f.cell(1, 0), f.tile(0));
    EXPECT_EQ(f.cell(1, 3), f.tile(0));
}

TEST(megadrive_frame_host, the_map_starts_as_the_backdrop)
{
    frame f;

    /* Every cell of the plane names the tile of the first colour of the
       tileset, and nothing has been drawn or sent. */
    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS; ++column)
        {
            EXPECT_EQ(f.cell(column, row), f.tile(0)) << column << " " << row;
        }
    }
    const lh_os_system_megadrive_upload_t *upload = lh_os_system_megadrive_draw_map_get_upload(
        lh_os_system_megadrive_frame_host_get_map(&f.host));
    EXPECT_EQ(lh_os_system_megadrive_upload_get_used(upload), 0u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_blank(upload),
              LH_OS_SYSTEM_MEGADRIVE_UPLOAD_BLANK_NONE);
}

TEST(megadrive_frame_host, a_play_over_a_region_changes_only_the_cells_inside_it)
{
    frame f;
    const lh_math_rect_t screen = rect(0, 0, 320, 224);
    const lh_math_rect_t card = rect(8, 16, 16, 16);
    const bytes red = record({{fill{0, 0, 320, 224, 0xFF0000FFU}}});
    const bytes blue = record({{fill{0, 0, 320, 224, 0x0000FFFFU}}});

    ASSERT_TRUE(
        lh_os_system_megadrive_frame_host_try_play(&f.host, red.data(), red.size(), &screen));
    ASSERT_TRUE(
        lh_os_system_megadrive_frame_host_try_play(&f.host, blue.data(), blue.size(), &card));

    /* The second frame redraws the four cells of the card and nothing else:
       every other cell still holds what the first frame left. */
    EXPECT_EQ(f.cell(1, 2), f.tile(3));
    EXPECT_EQ(f.cell(2, 2), f.tile(3));
    EXPECT_EQ(f.cell(1, 3), f.tile(3));
    EXPECT_EQ(f.cell(2, 3), f.tile(3));
    EXPECT_EQ(f.cell(0, 2), f.tile(1));
    EXPECT_EQ(f.cell(3, 2), f.tile(1));
    EXPECT_EQ(f.cell(1, 1), f.tile(1));
    EXPECT_EQ(f.cell(1, 4), f.tile(1));
}

TEST(megadrive_frame_host, a_fill_that_misses_the_damage_draws_nothing)
{
    frame f;
    const lh_math_rect_t card = rect(0, 0, 16, 16);
    const bytes list = record({{fill{64, 64, 16, 16, 0xFF0000FFU}}});

    ASSERT_TRUE(
        lh_os_system_megadrive_frame_host_try_play(&f.host, list.data(), list.size(), &card));

    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            EXPECT_EQ(f.cell(column, row), f.tile(0)) << column << " " << row;
        }
    }
}

TEST(megadrive_frame_host, a_colour_of_the_palette_becomes_its_own_index)
{
    frame f;
    const lh_math_rect_t screen = rect(0, 0, 320, 224);
    const bytes list = record({{fill{0, 0, 8, 8, 0x00FF00FFU}}});

    ASSERT_TRUE(
        lh_os_system_megadrive_frame_host_try_play(&f.host, list.data(), list.size(), &screen));

    /* Green is the palette's own index 2. */
    EXPECT_EQ(f.cell(0, 0), f.tile(2));
}

TEST(megadrive_frame_host, a_colour_outside_the_palette_becomes_the_nearest_index)
{
    frame f;
    const lh_math_rect_t screen = rect(0, 0, 320, 224);
    const bytes list = record({{fill{0, 0, 8, 8, 0xFE0000FFU}}});

    ASSERT_TRUE(
        lh_os_system_megadrive_frame_host_try_play(&f.host, list.data(), list.size(), &screen));

    /* No colour of the palette is 0xFE0000; red, one step of red away, is the
       nearest of them. */
    EXPECT_EQ(f.cell(0, 0), f.tile(1));
}

TEST(megadrive_frame_host, a_colour_that_is_not_mostly_opaque_is_not_drawn)
{
    frame f;
    const lh_math_rect_t screen = rect(0, 0, 320, 224);
    const bytes list = record({{fill{0, 0, 8, 8, 0xFF00007FU}}});

    ASSERT_TRUE(
        lh_os_system_megadrive_frame_host_try_play(&f.host, list.data(), list.size(), &screen));

    /* Indices do not blend, so a colour below half opaque is dropped: the cell
       keeps the backdrop. */
    EXPECT_EQ(f.cell(0, 0), f.tile(0));
}

TEST(megadrive_frame_host, an_empty_list_draws_nothing)
{
    frame f;
    const lh_math_rect_t screen = rect(0, 0, 320, 224);

    ASSERT_TRUE(lh_os_system_megadrive_frame_host_try_play(&f.host, nullptr, 0U, &screen));

    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            EXPECT_EQ(f.cell(column, row), f.tile(0)) << column << " " << row;
        }
    }
}

TEST(megadrive_frame_host, a_broken_list_stops_and_keeps_what_it_drew)
{
    frame f;
    const lh_math_rect_t screen = rect(0, 0, 320, 224);
    const bytes list = record({{fill{0, 0, 8, 8, 0xFF0000FFU}}, {fill{64, 64, 8, 8, 0x0000FFFFU}}});

    /* One byte short: the second chunk does not end where its header says. */
    EXPECT_FALSE(lh_os_system_megadrive_frame_host_try_play(&f.host, list.data(), list.size() - 1U,
                                                            &screen));

    /* What was drawn before the break stays in the map; the broken chunk
       drew nothing. */
    EXPECT_EQ(f.cell(0, 0), f.tile(1));
    EXPECT_EQ(f.cell(8, 8), f.tile(0));
}

TEST(megadrive_frame_host, a_flush_sends_two_bytes_a_cell)
{
    frame f;

    EXPECT_EQ(lh_os_system_megadrive_frame_host_get_flush_bytes(&f.host),
              LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS * 2U);
}

TEST(megadrive_frame_host, the_getters_hand_out_the_owned_members)
{
    frame f;
    const lh_os_system_megadrive_frame_host_t *const_host = &f.host;

    /* One member, two hands: the const getter and the mutable one name the
       same object inside the host. */
    EXPECT_EQ(lh_os_system_megadrive_frame_host_get_map(const_host),
              lh_os_system_megadrive_frame_host_get_map_mut(&f.host));
    EXPECT_EQ(lh_os_system_megadrive_frame_host_get_map_table(const_host),
              lh_os_system_megadrive_frame_host_get_map_table_mut(&f.host));
    EXPECT_EQ(lh_os_system_megadrive_frame_host_get_palette(const_host),
              lh_os_system_megadrive_frame_host_get_palette_mut(&f.host));
    EXPECT_EQ(lh_os_system_megadrive_frame_host_get_converter(const_host),
              lh_os_system_megadrive_frame_host_get_converter_mut(&f.host));
    EXPECT_EQ(lh_os_system_megadrive_frame_host_get_converter_table(const_host),
              lh_os_system_megadrive_frame_host_get_converter_table_mut(&f.host));
    EXPECT_EQ(lh_os_system_megadrive_frame_host_get_machine(const_host),
              lh_os_system_megadrive_frame_host_get_machine_mut(&f.host));

    /* The chain is wired inside the host: the machine plays into the
       converter's table, the converter turns colours with the palette and
       passes them on to the map backend's table, whose context is the map
       backend. */
    const lh_draw_machine_t *machine = lh_os_system_megadrive_frame_host_get_machine(const_host);
    const lh_draw_converter_t *converter =
        lh_os_system_megadrive_frame_host_get_converter(const_host);
    EXPECT_EQ(lh_draw_machine_get_backend(machine),
              lh_os_system_megadrive_frame_host_get_converter_table(const_host));
    EXPECT_EQ(lh_draw_machine_get_context(machine),
              lh_os_system_megadrive_frame_host_get_converter_mut(&f.host));
    EXPECT_EQ(lh_draw_converter_get_convert(converter), &lh_draw_palette_try_convert);
    EXPECT_EQ(lh_draw_converter_get_context(converter),
              lh_os_system_megadrive_frame_host_get_palette_mut(&f.host));
    EXPECT_EQ(lh_draw_converter_get_next(converter),
              lh_os_system_megadrive_frame_host_get_map_table(const_host));
    EXPECT_EQ(lh_draw_converter_get_next_context(converter),
              lh_os_system_megadrive_frame_host_get_map_mut(&f.host));
}

TEST(megadrive_frame_host, the_upload_behind_the_map_holds_the_budget_it_was_given)
{
    frame f;
    const lh_os_system_megadrive_upload_t *upload = lh_os_system_megadrive_draw_map_get_upload(
        lh_os_system_megadrive_frame_host_get_map(&f.host));

    EXPECT_EQ(lh_os_system_megadrive_upload_get_budget(upload), 7168u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_used(upload), 0u);
}

TEST(megadrive_frame_host, two_hosts_with_different_palettes_draw_different_indices)
{
    frame f;
    frame g(swapped_colors);
    const lh_math_rect_t screen = rect(0, 0, 320, 224);
    const bytes list = record({{fill{0, 0, 8, 8, 0xFF0000FFU}}});

    ASSERT_TRUE(
        lh_os_system_megadrive_frame_host_try_play(&f.host, list.data(), list.size(), &screen));
    ASSERT_TRUE(
        lh_os_system_megadrive_frame_host_try_play(&g.host, list.data(), list.size(), &screen));

    /* Red is index 1 of one palette and index 2 of the other: the host wires
       the palette into the chain, it keeps no colour of its own. */
    EXPECT_EQ(f.cell(0, 0), f.tile(1));
    EXPECT_EQ(g.cell(0, 0), g.tile(2));
    EXPECT_NE(f.cell(0, 0), g.cell(0, 0));
}

TEST(megadrive_frame_host_death, play_fails_the_check_on_a_broken_list)
{
    frame f;
    const lh_math_rect_t screen = rect(0, 0, 320, 224);
    const bytes list = record({{fill{0, 0, 8, 8, 0xFF0000FFU}}, {fill{64, 64, 8, 8, 0x0000FFFFU}}});

    LH_EXPECT_CHECK_DEATH(
        lh_os_system_megadrive_frame_host_play(&f.host, list.data(), list.size() - 1U, &screen));
}
