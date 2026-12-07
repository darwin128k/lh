/**
 * @file draw_map.cpp
 * @brief The Mega Drive's map backend: a rectangle of one colour is a cell of
 *        the plane's map naming a solid tile, and a frame draws nothing
 *        outside the cells its damage covers.
 */

#include <gtest/gtest.h>

#include <lh/os/system/megadrive/draw/map.h>
#include <lh/os/system/megadrive/tileset.h>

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

/* The solid tiles and the plane's map, both in RAM. */
struct screen
{
    std::vector<lh_u32_t> tiles;
    std::vector<lh_u32_t> cells;
    lh_os_system_megadrive_tileset_t tileset{};
    lh_os_system_megadrive_draw_map_t map{};

    screen()
        : tiles(LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE / 4U, 0U),
          cells(LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS * 2U / 4U, 0U)
    {
        lh_os_system_megadrive_tileset_init(&tileset, tile_bytes(), tiles.size() * 4U, 0U, 7168U);
        lh_os_system_megadrive_tileset_build(&tileset);
        lh_os_system_megadrive_draw_map_init(
            &map, cell_bytes(), LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS, 0xC000U, &tileset, 7168U);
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

    void
    fill(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h,
         lh_u32_t color)
    {
        const lh_math_rect_t r = rect(x, y, w, h);
        lh_os_system_megadrive_draw_map_fill_rect(&map, &r, color);
    }

    void
    begin(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
    {
        const lh_math_rect_t r = rect(x, y, w, h);
        lh_os_system_megadrive_draw_map_begin(&map, &r);
    }

    lh_u16_t
    cell(lh_usize_t column, lh_usize_t row) const
    {
        return lh_os_system_megadrive_draw_map_get_cell(
            cell_bytes(), row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS + column);
    }
};

} // namespace

TEST(megadrive_draw_map, a_cell_is_two_bytes_in_the_vdps_order)
{
    std::vector<lh_u32_t> cells(4U, 0U);
    lh_byte_t *bytes = reinterpret_cast<lh_byte_t *>(cells.data());

    lh_os_system_megadrive_draw_map_set_cell(bytes, 0U, 0x0461U);

    EXPECT_EQ(bytes[0], 0x04u);
    EXPECT_EQ(bytes[1], 0x61u);
    EXPECT_EQ(lh_os_system_megadrive_draw_map_get_cell(bytes, 0U), 0x0461u);
}

TEST(megadrive_draw_map, the_map_starts_as_the_backdrop)
{
    screen s;

    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            EXPECT_EQ(s.cell(column, row), 0u) << column << " " << row;
        }
    }
}

TEST(megadrive_draw_map, a_rectangle_gives_its_cells_the_tile_of_the_colour)
{
    screen s;

    s.fill(8, 16, 16, 16, 3U);

    /* The cell of the plane's map is (column, row): a row of 64 cells. */
    EXPECT_EQ(s.cell(1, 2), 3u);
    EXPECT_EQ(s.cell(2, 2), 3u);
    EXPECT_EQ(s.cell(1, 3), 3u);
    EXPECT_EQ(s.cell(2, 3), 3u);
    EXPECT_EQ(s.cell(0, 2), 0u);
    EXPECT_EQ(s.cell(3, 2), 0u);
    EXPECT_EQ(s.cell(1, 1), 0u);
    EXPECT_EQ(s.cell(1, 4), 0u);
}

TEST(megadrive_draw_map, a_rectangle_off_the_grid_is_rounded_out)
{
    screen s;

    s.fill(2, 2, 6, 6, 1U); /* inside the first cell */
    EXPECT_EQ(s.cell(0, 0), 1u);

    screen t;
    t.fill(8, 8, 4, 4, 2U); /* inside the second cell */
    EXPECT_EQ(t.cell(1, 1), 2u);
    EXPECT_EQ(t.cell(0, 0), 0u);
    EXPECT_EQ(t.cell(2, 1), 0u);

    screen u;
    u.fill(9, 9, 8, 8, 4U); /* across the edges of a cell */
    EXPECT_EQ(u.cell(1, 1), 4u);
    EXPECT_EQ(u.cell(2, 1), 4u);
    EXPECT_EQ(u.cell(1, 2), 4u);
    EXPECT_EQ(u.cell(2, 2), 4u);
    EXPECT_EQ(u.cell(3, 1), 0u);

    screen v;
    v.fill(9, 9, 7, 7, 5U); /* ends on the edge of a cell: no cell beyond */
    EXPECT_EQ(v.cell(1, 1), 5u);
    EXPECT_EQ(v.cell(2, 1), 0u);
    EXPECT_EQ(v.cell(1, 2), 0u);
    EXPECT_EQ(v.cell(2, 2), 0u);
}

TEST(megadrive_draw_map, a_rectangle_outside_the_screen_is_cut_or_dropped)
{
    screen s;

    s.fill(-8, -8, 16, 16, 5U); /* half of it is on the screen */
    EXPECT_EQ(s.cell(0, 0), 5u);
    EXPECT_EQ(s.cell(1, 1), 0u);

    screen t;
    t.fill(-16, -16, 4, 4, 6U); /* none of it is on the screen */
    EXPECT_EQ(t.cell(0, 0), 0u);
}

TEST(megadrive_draw_map, a_later_rectangle_wins)
{
    screen s;

    s.fill(0, 0, 64, 64, 2U);
    s.fill(8, 8, 8, 8, 7U);

    EXPECT_EQ(s.cell(0, 0), 2u);
    EXPECT_EQ(s.cell(1, 1), 7u);
}

TEST(megadrive_draw_map, a_flush_sends_two_bytes_a_cell)
{
    screen s;

    EXPECT_EQ(lh_os_system_megadrive_draw_map_get_flush_bytes(&s.map),
              LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS * 2U);

    lh_os_system_megadrive_draw_map_set_cell_count(&s.map, 1120U);
    EXPECT_EQ(lh_os_system_megadrive_draw_map_get_flush_bytes(&s.map), 2240u);
}

TEST(megadrive_draw_map, the_backend_fills_the_contract)
{
    lh_draw_backend_t backend;

    lh_os_system_megadrive_draw_map_init_backend(&backend);

    EXPECT_TRUE(lh_draw_backend_is_complete(&backend));
    EXPECT_EQ(lh_draw_backend_get_begin(&backend), &lh_os_system_megadrive_draw_map_begin);
    EXPECT_EQ(lh_draw_backend_get_fill_rect(&backend), &lh_os_system_megadrive_draw_map_fill_rect);
}

TEST(megadrive_draw_map, the_cells_a_rectangle_covers_are_its_own_brick)
{
    lh_math_rect_t cells;
    const lh_math_rect_t inside = rect(2, 2, 6, 6);
    const lh_math_rect_t across = rect(9, 9, 8, 8);
    const lh_math_rect_t half_out = rect(-8, -8, 16, 16);
    const lh_math_rect_t out = rect(-16, -16, 4, 4);
    const lh_math_rect_t past = rect(320, 0, 16, 16);
    const lh_math_rect_t empty = rect(8, 8, 0, 8);

    EXPECT_TRUE(lh_os_system_megadrive_draw_map_try_get_cells(&inside, &cells));
    EXPECT_EQ(lh_math_rect_get_x(&cells), 0);
    EXPECT_EQ(lh_math_rect_get_y(&cells), 0);
    EXPECT_EQ(lh_math_rect_get_width(&cells), 1);
    EXPECT_EQ(lh_math_rect_get_height(&cells), 1);

    EXPECT_TRUE(lh_os_system_megadrive_draw_map_try_get_cells(&across, &cells));
    EXPECT_EQ(lh_math_rect_get_x(&cells), 1);
    EXPECT_EQ(lh_math_rect_get_y(&cells), 1);
    EXPECT_EQ(lh_math_rect_get_width(&cells), 2);
    EXPECT_EQ(lh_math_rect_get_height(&cells), 2);

    /* Half of it is left of the screen: one cell, the one it reaches. */
    EXPECT_TRUE(lh_os_system_megadrive_draw_map_try_get_cells(&half_out, &cells));
    EXPECT_EQ(lh_math_rect_get_x(&cells), 0);
    EXPECT_EQ(lh_math_rect_get_y(&cells), 0);
    EXPECT_EQ(lh_math_rect_get_width(&cells), 1);
    EXPECT_EQ(lh_math_rect_get_height(&cells), 1);

    lh_math_rect_init(&cells, 7, 7, 7, 7);
    EXPECT_FALSE(lh_os_system_megadrive_draw_map_try_get_cells(&out, &cells));
    EXPECT_FALSE(lh_os_system_megadrive_draw_map_try_get_cells(&past, &cells));
    EXPECT_FALSE(lh_os_system_megadrive_draw_map_try_get_cells(&empty, &cells));
    EXPECT_EQ(lh_math_rect_get_x(&cells), 7);
}

TEST(megadrive_draw_map, a_frame_draws_nothing_outside_its_damage)
{
    screen s;

    s.begin(8, 16, 16, 16);
    s.fill(0, 0, 320, 224, 5U);

    EXPECT_EQ(s.cell(1, 2), 5u);
    EXPECT_EQ(s.cell(2, 3), 5u);
    EXPECT_EQ(s.cell(0, 2), 0u);
    EXPECT_EQ(s.cell(3, 2), 0u);
    EXPECT_EQ(s.cell(1, 1), 0u);
    EXPECT_EQ(s.cell(1, 4), 0u);
}

TEST(megadrive_draw_map, a_damage_off_the_grid_covers_the_cells_it_touches)
{
    screen s;

    s.begin(2, 2, 6, 6);
    s.fill(0, 0, 16, 16, 5U);

    EXPECT_EQ(s.cell(0, 0), 5u);
    EXPECT_EQ(s.cell(1, 0), 0u);
    EXPECT_EQ(s.cell(0, 1), 0u);
}

TEST(megadrive_draw_map, a_frame_that_redraws_nothing_draws_nothing)
{
    screen s;

    s.begin(-16, -16, 4, 4);
    s.fill(0, 0, 16, 16, 5U);

    EXPECT_EQ(s.cell(0, 0), 0u);
}
