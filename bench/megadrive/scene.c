/**
 * @file scene.c
 * @brief The scene the Mega Drive bench stands share: the geometry of its
 *        rectangles, the two recorders and the screen set-up.
 */

#include "scene.h"

#include <lh/core/draw/canvas.h>
#include <lh/os/system/megadrive/cram.h>
#include <lh/os/system/megadrive/screen.h>
#include <lh/os/system/megadrive/tiles.h>
#include <lh/os/system/megadrive/vdp.h>

/* Mode 5, 320x224, display, DMA and the vertical blank interrupt on; plane A
   at 0xC000, B at 0xE000, window 0xF000, sprites 0xD800, H scroll 0xFC00;
   64x32 planes; backdrop colour 0; auto-increment 2. */
static const lh_u8_t vdp_registers[] = {0x04, 0x74, 0x30, 0x3C, 0x07, 0x6C, 0x00, 0x00, 0x00, 0x00,
                                        0xFF, 0x00, 0x81, 0x3F, 0x00, 0x02, 0x01, 0x00, 0x00};

lh_math_rect_t
lh_megadrive_bench_scene_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w,
                              lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* The cards of the scene: 70 by 64 pixels, their edges off the grid. */
lh_math_rect_t
lh_megadrive_bench_scene_card_rect(int index)
{
    const int column = index % CARD_COLUMNS;
    const int row = index / CARD_COLUMNS;
    return lh_megadrive_bench_scene_rect(
        lh_cast_static(lh_math_scalar_t, CARD_GAP + column * (CARD_WIDTH + CARD_GAP)),
        lh_cast_static(lh_math_scalar_t, CARD_GAP + row * (CARD_HEIGHT + CARD_GAP)), CARD_WIDTH,
        CARD_HEIGHT);
}

lh_math_rect_t
lh_megadrive_bench_scene_title_rect(int index)
{
    const lh_math_rect_t card = lh_megadrive_bench_scene_card_rect(index);
    return lh_megadrive_bench_scene_rect(lh_math_rect_get_x(&card), lh_math_rect_get_y(&card),
                                         CARD_WIDTH, TITLE_HEIGHT);
}

/* The same cards on the grid: 64 by 56 pixels, every edge on a cell line. */
lh_math_rect_t
lh_megadrive_bench_scene_grid_card_rect(int index)
{
    const int column = index % CARD_COLUMNS;
    const int row = index / CARD_COLUMNS;
    return lh_megadrive_bench_scene_rect(
        lh_cast_static(lh_math_scalar_t, CARD_GAP + column * (GRID_CARD_WIDTH + CARD_GAP)),
        lh_cast_static(lh_math_scalar_t, CARD_GAP + row * (GRID_CARD_HEIGHT + CARD_GAP)),
        GRID_CARD_WIDTH, GRID_CARD_HEIGHT);
}

lh_math_rect_t
lh_megadrive_bench_scene_grid_title_rect(int index)
{
    const lh_math_rect_t card = lh_megadrive_bench_scene_grid_card_rect(index);
    return lh_megadrive_bench_scene_rect(lh_math_rect_get_x(&card), lh_math_rect_get_y(&card),
                                         GRID_CARD_WIDTH, GRID_TITLE_HEIGHT);
}

lh_void
lh_megadrive_bench_scene_record_cards(lh_array_t *list, const lh_u32_t *colors,
                                      const lh_u32_t *titles, int changed, lh_math_scalar_t shift)
{
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, list);
    const lh_math_rect_t screen = lh_megadrive_bench_scene_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &screen, colors[0]);
    lh_draw_canvas_end_chunk(&canvas);
    if (shift != 0)
    {
        lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
        lh_draw_canvas_translate(&canvas, 0, shift);
        lh_draw_canvas_end_chunk(&canvas);
    }
    for (int i = 0; i < CARD_COLUMNS * CARD_ROWS; ++i)
    {
        const lh_math_rect_t card = lh_megadrive_bench_scene_card_rect(i);
        const lh_math_scalar_t x = lh_math_rect_get_x(&card);
        const lh_math_scalar_t y = lh_math_rect_get_y(&card);
        const lh_math_rect_t shadow =
            lh_megadrive_bench_scene_rect(x + 2, y + 2, CARD_WIDTH, CARD_HEIGHT);
        const lh_math_rect_t title = lh_megadrive_bench_scene_title_rect(i);
        const lh_math_rect_t icon =
            lh_megadrive_bench_scene_rect(x + 6, y + TITLE_HEIGHT + 6, ICON_SIZE, ICON_SIZE);
        const int shade = (i + (i == changed ? 1 : 0)) % 3;
        lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
        lh_draw_canvas_fill_rect(&canvas, &shadow, colors[1]);
        lh_draw_canvas_fill_rect(&canvas, &card, colors[2]);
        lh_draw_canvas_fill_rect(&canvas, &title, titles[shade]);
        lh_draw_canvas_fill_rect(&canvas, &icon, colors[6 + i % 2]);
        lh_draw_canvas_end_chunk(&canvas);
    }
    if (shift != 0)
    {
        lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
        lh_draw_canvas_translate(&canvas, 0, -shift);
        lh_draw_canvas_end_chunk(&canvas);
    }
}

lh_void
lh_megadrive_bench_scene_record_grid(lh_array_t *list, const lh_u32_t *colors,
                                     const lh_u32_t *titles, int changed)
{
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, list);
    const lh_math_rect_t screen = lh_megadrive_bench_scene_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &screen, colors[0]);
    lh_draw_canvas_end_chunk(&canvas);
    for (int i = 0; i < CARD_COLUMNS * CARD_ROWS; ++i)
    {
        const lh_math_rect_t card = lh_megadrive_bench_scene_grid_card_rect(i);
        const lh_math_scalar_t x = lh_math_rect_get_x(&card);
        const lh_math_scalar_t y = lh_math_rect_get_y(&card);
        const lh_math_rect_t shadow =
            lh_megadrive_bench_scene_rect(x + 8, y + 8, GRID_CARD_WIDTH, GRID_CARD_HEIGHT);
        const lh_math_rect_t title = lh_megadrive_bench_scene_grid_title_rect(i);
        const lh_math_rect_t icon =
            lh_megadrive_bench_scene_rect(x + 8, y + 16, ICON_SIZE, ICON_SIZE);
        const int shade = (i + (i == changed ? 1 : 0)) % 3;
        lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
        lh_draw_canvas_fill_rect(&canvas, &shadow, colors[1]);
        lh_draw_canvas_fill_rect(&canvas, &card, colors[2]);
        lh_draw_canvas_fill_rect(&canvas, &title, titles[shade]);
        lh_draw_canvas_fill_rect(&canvas, &icon, colors[6 + i % 2]);
        lh_draw_canvas_end_chunk(&canvas);
    }
}

lh_void
lh_megadrive_bench_scene_set_up_screen(const lh_u32_t *colors)
{
    (lh_void) lh_os_system_megadrive_vdp_get_status();
    for (lh_u8_t i = 0U; i < sizeof(vdp_registers); ++i)
    {
        lh_os_system_megadrive_vdp_set_register(i, vdp_registers[i]);
    }
    lh_os_system_megadrive_cram_write_colors(0U, colors, LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS);

    /* A blank tile past the screen's cells, for plane B behind the picture. */
    lh_os_system_megadrive_vdp_write_command(lh_os_system_megadrive_vdp_get_vram_write_command(
        LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES * LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE));
    for (lh_u16_t i = 0U; i < 16U; ++i)
    {
        lh_os_system_megadrive_vdp_write_data(0U);
    }
    lh_os_system_megadrive_screen_fill(0xE000U, LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES);

    /* No sprite, no scroll. */
    lh_os_system_megadrive_vdp_write_command(
        lh_os_system_megadrive_vdp_get_vram_write_command(0xD800U));
    for (lh_u16_t i = 0U; i < 4U; ++i)
    {
        lh_os_system_megadrive_vdp_write_data(0U);
    }
    lh_os_system_megadrive_vdp_write_command(
        lh_os_system_megadrive_vdp_get_vram_write_command(0xFC00U));
    lh_os_system_megadrive_vdp_write_data(0U);
    lh_os_system_megadrive_vdp_write_data(0U);
    lh_os_system_megadrive_vdp_write_command(
        lh_os_system_megadrive_vdp_get_vsram_write_command(0U));
    lh_os_system_megadrive_vdp_write_data(0U);
    lh_os_system_megadrive_vdp_write_data(0U);
}
