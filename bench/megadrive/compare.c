/**
 * @file compare.c
 * @brief The two Mega Drive backends on one list: the tiles of pixels and the
 *        map of tile indices.
 *
 * docs/design/drawing.md, section 10, step 6b.2: the Mega Drive has no frame
 * buffer. The pixel path draws the screen cell by cell — 35 KB of tiles in
 * five blanks. The map path draws the same list into a plane's map: a
 * rectangle of one colour is a cell naming a solid tile, and the map is 4 KB
 * — one upload.
 *
 * This bench plays the same display list into both backends and compares the
 * two pictures:
 *
 * - the cards scene (bench/megadrive/cards.c): the cards' edges are off the
 *   8-pixel grid, so the map path rounds them out to whole cells and the two
 *   pictures differ;
 * - the same scene on the grid: every rectangle on a cell line, so the two
 *   pictures must be the same, pixel for pixel;
 * - one label changed: the small repaint, in both.
 *
 * Measured in BlastEm 1.0.0 (H40, NTSC, a 320 x 224 piece): the cards scene
 * takes 17 frames in the pixel path and 5 in the map path, the same scene on
 * the grid 14 and 5, one changed label 2 and 2. The grid scene's pictures are
 * the same cell for cell (0 of 1120 cells differ); the cards scene differs in
 * 462 of 1120 — the cells an edge off the grid crosses.
 *
 * The results stay in RAM for a debugger (compare.gdb stops at `_halt`;
 * `volatile`, so link-time optimization keeps what only a debugger reads):
 * `frames_cards_pixel` / `frames_cards_map`, `frames_grid_pixel` /
 * `frames_grid_map`, `frames_label_pixel` / `frames_label_map` (the vertical
 * blanks each play took), `cells_differing_cards` / `_grid` and
 * `pixels_differing_cards` / `_grid` (how much of the screen the two pictures
 * differ in), and `diag_column` / `diag_row` / `diag_tile` / `diag_picture` /
 * `diag_expected` (the first cell where they do).
 */

#include <lh/core/assert/static.h>
#include <lh/core/bit/endian.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/converter/backend.h>
#include <lh/core/draw/fill/backend.h>
#include <lh/core/draw/palette.h>
#include <lh/core/draw/pieces.h>
#include <lh/core/math/ops.h>
#include <lh/os/system/megadrive/cram.h>
#include <lh/os/system/megadrive/draw.h>
#include <lh/os/system/megadrive/draw/map.h>
#include <lh/os/system/megadrive/frame.h>
#include <lh/os/system/megadrive/screen.h>
#include <lh/os/system/megadrive/tiles.h>
#include <lh/os/system/megadrive/tileset.h>
#include <lh/os/system/megadrive/vdp.h>

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 224
#define PIECE_BYTES (LH_MEGADRIVE_PIECE_WIDTH * LH_MEGADRIVE_PIECE_HEIGHT / 2)

/* The order of the tiles that fits the piece: a tall piece's columns of
   tiles, a wide piece's rows, follow each other on the screen. A piece as
   tall as the screen takes columns even when it is as wide too: filling a
   column then writes all its rows in one run. */
#define ORDER                                                                                      \
    (LH_MEGADRIVE_PIECE_HEIGHT == SCREEN_HEIGHT ||                                                 \
             LH_MEGADRIVE_PIECE_HEIGHT > LH_MEGADRIVE_PIECE_WIDTH                                  \
         ? lh_os_system_megadrive_tiles_order_columns                                              \
         : lh_os_system_megadrive_tiles_order_rows)

#define DMA_BUDGET 7168U
/* The queue: at least one piece, at least one blank's budget, so a blank
   takes a whole queue of small pieces at once. */
#define BUFFER_BYTES (PIECE_BYTES > DMA_BUDGET ? PIECE_BYTES : DMA_BUDGET)
/* read_back_picture() reads the whole screen's tiles into piece_buffer. */
#define PICTURE_BYTES                                                                              \
    (LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES * LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE)
#define PICTURE_BUFFER_BYTES (BUFFER_BYTES > PICTURE_BYTES ? BUFFER_BYTES : PICTURE_BYTES)
#define QUEUE_PIECES 64U
#define ARENA_BYTES 8192U

/* The plane's map: where the map path draws, and where the pixel path's map
   (every cell its own tile) stands. */
#define PLANE_ADDRESS 0xC000U
/* The solid tiles: the first tiles of VRAM, so a cell of the map can name
   them. The picture's own tiles follow, and the map path overwrites the
   first of them — the picture is read back before that happens. */
#define TILESET_ADDRESS 0x0000U

/* A plane's map names a tile with eleven bits, and the pixel path gives every
   cell of the screen a tile of its own: the screen has to fit in what a cell
   can name. It is a property of the configuration, so it is checked where the
   configuration is written, not measured into a variable no code reads. */
#define MAP_NAMED_TILES 2048U
lh_assert_static(LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES <= MAP_NAMED_TILES,
                 "the screen's tiles must fit in what a plane's map can name");

#define CARD_COLUMNS 4
#define CARD_ROWS 3
#define CARD_GAP 8
#define CARD_WIDTH ((SCREEN_WIDTH - (CARD_COLUMNS + 1) * CARD_GAP) / CARD_COLUMNS)
#define CARD_HEIGHT ((SCREEN_HEIGHT - (CARD_ROWS + 1) * CARD_GAP) / CARD_ROWS)
#define TITLE_HEIGHT 12
#define ICON_SIZE 16

/* The same scene on the 8-pixel grid: every rectangle on a cell line, so the
   two backends must draw the same picture. */
#define GRID_CARD_WIDTH 64
#define GRID_CARD_HEIGHT 56
#define GRID_TITLE_HEIGHT 8

/* The 16 colours of CRAM line 0, 0xRRGGBBAA; colour 0 is also the backdrop. */
const lh_u32_t colors[LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS] = {
    0x202840FFU, /* 0 background */
    0x000000FFU, /* 1 shadow */
    0xE0E0E0FFU, /* 2 card */
    0x2060C0FFU, /* 3 title blue */
    0xC04020FFU, /* 4 title red */
    0x20A040FFU, /* 5 title green */
    0xE0C020FFU, /* 6 icon yellow */
    0x8040C0FFU, /* 7 icon purple */
    0x606060FFU, /* 8 grey */
    0xFFFFFFFFU, /* 9 white */
    0x40C0E0FFU, /* 10 cyan */
    0xE08040FFU, /* 11 orange */
    0x404040FFU, /* 12 dark grey */
    0xA0A0A0FFU, /* 13 light grey */
    0x800000FFU, /* 14 dark red */
    0x004080FFU, /* 15 dark blue */
};

const lh_u32_t titles[3] = {0x2060C0FFU, 0xC04020FFU, 0x20A040FFU};

/* The pixel path's tiles, and the picture read back from VRAM into them. */
lh_u16_t piece_buffer[PICTURE_BUFFER_BYTES / 2];
/* The map path's plane's map in RAM, and the map read back from VRAM into
   it. */
lh_u16_t map_cells[LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS];
/* The solid tiles of the tileset. */
lh_u32_t solid_tiles[LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE / 4U];
lh_math_rect_t queue[QUEUE_PIECES];
lh_byte_t arena[ARENA_BYTES];
lh_usize_t arena_used;

volatile lh_u32_t frames_cards_pixel;
volatile lh_u32_t frames_cards_map;
volatile lh_u32_t frames_grid_pixel;
volatile lh_u32_t frames_grid_map;
volatile lh_u32_t frames_label_pixel;
volatile lh_u32_t frames_label_map;
volatile lh_usize_t cells_differing_cards;
volatile lh_usize_t cells_differing_grid;
volatile lh_usize_t cells_differing_label;
volatile lh_usize_t pixels_differing_cards;
volatile lh_usize_t pixels_differing_grid;
volatile lh_usize_t pixels_differing_label;
/* The first cell where the two pictures differ: where to look when they do.
   The grid scene and the label must not differ at all, so what is left here
   is the cards scene's first cell. */
volatile lh_usize_t diag_column;
volatile lh_usize_t diag_row;
volatile lh_u16_t diag_tile;
volatile lh_byte_t diag_picture;
volatile lh_byte_t diag_expected;

/* Mode 5, 320x224, display, DMA and the vertical blank interrupt on; plane A
   at 0xC000, B at 0xE000, window 0xF000, sprites 0xD800, H scroll 0xFC00;
   64x32 planes; backdrop colour 0; auto-increment 2. */
const lh_u8_t vdp_registers[] = {0x04, 0x74, 0x30, 0x3C, 0x07, 0x6C, 0x00, 0x00, 0x00, 0x00,
                                 0xFF, 0x00, 0x81, 0x3F, 0x00, 0x02, 0x01, 0x00, 0x00};

/* The arena: blocks one after another, the last one grows in place. */
lh_ptr
arena_alloc(lh_self_ptr self, lh_usize_t size)
{
    (lh_void) self;
    const lh_usize_t at = (arena_used + 1U) & ~(lh_usize_t)1U;
    if (at + size > ARENA_BYTES)
    {
        return lh_null;
    }
    arena_used = at + size;
    return arena + at;
}

lh_void
arena_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    (lh_void) self;
    (lh_void) ptr;
}

lh_ptr
arena_realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size, lh_usize_t new_size)
{
    (lh_void) self;
    const lh_usize_t at = lh_cast_static(lh_usize_t, ((lh_byte_t *)ptr - arena));
    if (at + old_size != arena_used || at + new_size > ARENA_BYTES)
    {
        return lh_null;
    }
    arena_used = at + new_size;
    return ptr;
}

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* The cards of the scene: 70 by 64 pixels, their edges off the grid. */
lh_math_rect_t
card_rect(int index)
{
    const int column = index % CARD_COLUMNS;
    const int row = index / CARD_COLUMNS;
    return rect(lh_cast_static(lh_math_scalar_t, CARD_GAP + column * (CARD_WIDTH + CARD_GAP)),
                lh_cast_static(lh_math_scalar_t, CARD_GAP + row * (CARD_HEIGHT + CARD_GAP)),
                CARD_WIDTH, CARD_HEIGHT);
}

lh_math_rect_t
title_rect(int index)
{
    const lh_math_rect_t card = card_rect(index);
    return rect(lh_math_rect_get_x(&card), lh_math_rect_get_y(&card), CARD_WIDTH, TITLE_HEIGHT);
}

/* The same cards on the grid: 64 by 56 pixels, every edge on a cell line. */
lh_math_rect_t
grid_card_rect(int index)
{
    const int column = index % CARD_COLUMNS;
    const int row = index / CARD_COLUMNS;
    return rect(lh_cast_static(lh_math_scalar_t, CARD_GAP + column * (GRID_CARD_WIDTH + CARD_GAP)),
                lh_cast_static(lh_math_scalar_t, CARD_GAP + row * (GRID_CARD_HEIGHT + CARD_GAP)),
                GRID_CARD_WIDTH, GRID_CARD_HEIGHT);
}

lh_math_rect_t
grid_title_rect(int index)
{
    const lh_math_rect_t card = grid_card_rect(index);
    return rect(lh_math_rect_get_x(&card), lh_math_rect_get_y(&card), GRID_CARD_WIDTH,
                GRID_TITLE_HEIGHT);
}

/* The list: the background, then one chunk per card. Card @p changed gets the
   next title colour: the label that changes. */
lh_void
record(lh_array_t *list, int changed)
{
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, list);
    const lh_math_rect_t screen = rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &screen, colors[0]);
    lh_draw_canvas_end_chunk(&canvas);
    for (int i = 0; i < CARD_COLUMNS * CARD_ROWS; ++i)
    {
        const lh_math_rect_t card = card_rect(i);
        const lh_math_scalar_t x = lh_math_rect_get_x(&card);
        const lh_math_scalar_t y = lh_math_rect_get_y(&card);
        const lh_math_rect_t shadow = rect(x + 2, y + 2, CARD_WIDTH, CARD_HEIGHT);
        const lh_math_rect_t title = title_rect(i);
        const lh_math_rect_t icon = rect(x + 6, y + TITLE_HEIGHT + 6, ICON_SIZE, ICON_SIZE);
        const int shade = (i + (i == changed ? 1 : 0)) % 3;
        lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
        lh_draw_canvas_fill_rect(&canvas, &shadow, colors[1]);
        lh_draw_canvas_fill_rect(&canvas, &card, colors[2]);
        lh_draw_canvas_fill_rect(&canvas, &title, titles[shade]);
        lh_draw_canvas_fill_rect(&canvas, &icon, colors[6 + i % 2]);
        lh_draw_canvas_end_chunk(&canvas);
    }
}

/* The same scene on the grid: the shadow a whole cell down and to the right,
   the title a cell high, the icon a cell in. */
lh_void
record_grid(lh_array_t *list, int changed)
{
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, list);
    const lh_math_rect_t screen = rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &screen, colors[0]);
    lh_draw_canvas_end_chunk(&canvas);
    for (int i = 0; i < CARD_COLUMNS * CARD_ROWS; ++i)
    {
        const lh_math_rect_t card = grid_card_rect(i);
        const lh_math_scalar_t x = lh_math_rect_get_x(&card);
        const lh_math_scalar_t y = lh_math_rect_get_y(&card);
        const lh_math_rect_t shadow = rect(x + 8, y + 8, GRID_CARD_WIDTH, GRID_CARD_HEIGHT);
        const lh_math_rect_t title = grid_title_rect(i);
        const lh_math_rect_t icon = rect(x + 8, y + 16, ICON_SIZE, ICON_SIZE);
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
set_up_screen(lh_void)
{
    (lh_void) lh_os_system_megadrive_vdp_get_status();
    for (lh_u8_t i = 0U; i < sizeof(vdp_registers); ++i)
    {
        lh_os_system_megadrive_vdp_set_register(i, vdp_registers[i]);
    }
    lh_os_system_megadrive_cram_write_colors(0U, colors, LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS);

    /* A blank tile after the screen's, for plane B behind the picture. */
    lh_os_system_megadrive_vdp_write_command(lh_os_system_megadrive_vdp_get_vram_write_command(
        LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES * LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE));
    for (lh_u16_t i = 0U; i < 16U; ++i)
    {
        lh_os_system_megadrive_vdp_write_data(0U);
    }
    lh_os_system_megadrive_screen_fill(0xE000U, LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES);
    lh_os_system_megadrive_screen_map(PLANE_ADDRESS, ORDER);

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

/* Read the screen's tiles back from VRAM, a budget at a time (the buffer
   holds at least that): the picture the pixel path drew. The data port reads
   a word at a time, and the word's high byte is the first byte in VRAM, so
   the picture is filled in the order VRAM holds it. */
lh_void
read_back_picture(lh_void)
{
    const lh_usize_t bytes =
        LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES * LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE;
    lh_byte_t *picture = (lh_byte_t *)piece_buffer;
    for (lh_usize_t at = 0U; at < bytes; at += DMA_BUDGET)
    {
        lh_os_system_megadrive_vdp_write_command(
            lh_os_system_megadrive_vdp_get_vram_read_command(lh_cast_static(lh_u16_t, at)));
        const lh_usize_t run = lh_math_min(bytes - at, DMA_BUDGET);
        for (lh_usize_t i = 0U; i < run; i += 2U)
        {
            const lh_u16_t word = lh_os_system_megadrive_vdp_read_data();
            lh_bit_pack_be16(word, picture + at + i);
        }
    }
}

/* Read the plane's map back from VRAM into the map the map path drew: the
   same bytes it holds, so the comparison is of what the DMA put there. A
   cell is one word, so the map is read a cell at a time. */
lh_void
read_back_map(lh_void)
{
    lh_byte_t *cells = (lh_byte_t *)map_cells;
    lh_os_system_megadrive_vdp_write_command(
        lh_os_system_megadrive_vdp_get_vram_read_command(PLANE_ADDRESS));
    for (lh_usize_t cell = 0U; cell < LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS; ++cell)
    {
        const lh_u16_t word = lh_os_system_megadrive_vdp_read_data();
        lh_bit_pack_be16(word, cells + cell * 2U);
    }
}

/* The two pictures, cell by cell: the tile the pixel path drew and the cell
   the map path gave. A cell of the map names the solid tile of its colour;
   the tile of the picture holds that index in every one of its pixels. */
lh_void
compare(const lh_math_rect_t *region, lh_usize_t *cells_differing, lh_usize_t *pixels_differing)
{
    const lh_usize_t first_column = lh_cast_static(lh_usize_t, lh_math_rect_get_x(region) / 8);
    const lh_usize_t last_column = lh_cast_static(
        lh_usize_t, (lh_math_rect_get_x(region) + lh_math_rect_get_width(region)) / 8);
    const lh_usize_t first_row = lh_cast_static(lh_usize_t, lh_math_rect_get_y(region) / 8);
    const lh_usize_t last_row = lh_cast_static(
        lh_usize_t, (lh_math_rect_get_y(region) + lh_math_rect_get_height(region)) / 8);
    lh_usize_t cells = 0U;
    lh_usize_t pixels = 0U;
    for (lh_usize_t row = first_row; row < last_row; ++row)
    {
        for (lh_usize_t column = first_column; column < last_column; ++column)
        {
            const lh_u16_t tile = lh_os_system_megadrive_draw_map_get_cell(
                (const lh_byte_t *)map_cells,
                row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS + column);
            const lh_u8_t colour = lh_cast_static(
                lh_u8_t, tile - TILESET_ADDRESS / LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE);
            const lh_byte_t expected = lh_os_system_megadrive_tiles_get_pair(colour);
            const lh_u16_t index = lh_os_system_megadrive_screen_get_tile_index(
                ORDER, lh_cast_static(lh_u16_t, column), lh_cast_static(lh_u16_t, row));
            const lh_byte_t *picture = (const lh_byte_t *)piece_buffer +
                                       index * LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE;
            lh_usize_t different = 0U;
            for (lh_usize_t byte = 0U; byte < LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE; ++byte)
            {
                if (picture[byte] != expected)
                {
                    ++different;
                }
            }
            if (different > 0U)
            {
                ++cells;
                pixels += different * 2U;
                if (cells == 1U)
                {
                    diag_column = column;
                    diag_row = row;
                    diag_tile = tile;
                    diag_picture = picture[0];
                    diag_expected = expected;
                }
            }
        }
    }
    *cells_differing = cells;
    *pixels_differing = pixels;
}

/* The fills of one frame, and room for the indices of one row of pieces. */
#define FILLS 64U

int
main(lh_void)
{
    set_up_screen();
    lh_os_system_megadrive_frame_enable();

    lh_memory_allocator_t allocator;
    lh_memory_allocator_init(&allocator, arena_alloc, arena_dealloc);
    lh_memory_allocator_set_realloc_cb(&allocator, arena_realloc);
    lh_array_t list;
    lh_array_init_by(&list, 1U, &allocator);
    lh_array_reserve(&list, 1024U);
    lh_array_t fills;
    lh_array_init_by(&fills, sizeof(lh_draw_fill_t), &allocator);
    lh_array_reserve(&fills, FILLS);
    lh_array_t band;
    lh_array_init_by(&band, sizeof(lh_usize_t), &allocator);
    lh_array_reserve(&band, FILLS);

    /* The list is played once, through the palette, into the fills; the
       fills are drawn piece by piece into the backend. */
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS);
    lh_draw_backend_t fill_backend;
    lh_draw_fill_backend_init(&fill_backend);
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, lh_draw_palette_try_convert, &palette, &fill_backend,
                           &fills);
    lh_draw_backend_t converter_backend;
    lh_draw_converter_backend_init(&converter_backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &converter_backend, &converter);

    /* The pixel path: the tiles of a piece in RAM, DMA in vertical blank. */
    lh_os_system_megadrive_draw_t screen_backend;
    lh_os_system_megadrive_draw_init(&screen_backend, (lh_byte_t *)piece_buffer, BUFFER_BYTES,
                                     DMA_BUDGET, queue, QUEUE_PIECES, ORDER);
    /* The list paints its own background: no piece needs clearing. */
    lh_os_system_megadrive_draw_set_clears(&screen_backend, lh_bool_false);
    lh_draw_backend_t md_backend;
    lh_os_system_megadrive_draw_init_backend(&md_backend);

    /* The map path: the solid tiles the cells name, and the plane's map in
       RAM. */
    lh_os_system_megadrive_tileset_t tileset;
    lh_os_system_megadrive_tileset_init(&tileset, (lh_byte_t *)solid_tiles,
                                        LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE, TILESET_ADDRESS,
                                        DMA_BUDGET);
    lh_os_system_megadrive_tileset_build(&tileset);
    lh_os_system_megadrive_tileset_send(&tileset);
    lh_os_system_megadrive_draw_map_t map_backend;
    lh_os_system_megadrive_draw_map_init(&map_backend, (lh_byte_t *)map_cells,
                                         LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS, PLANE_ADDRESS,
                                         &tileset, DMA_BUDGET);
    lh_draw_backend_t map_table;
    lh_os_system_megadrive_draw_map_init_backend(&map_table);

    const lh_math_rect_t screen = rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    lh_math_size_t cell;
    lh_math_size_init(&cell, 8, 8);
    lh_math_size_t piece;
    lh_math_size_init(&piece, LH_MEGADRIVE_PIECE_WIDTH, LH_MEGADRIVE_PIECE_HEIGHT);
    lh_math_rect_t region;

    /* The cards scene: the same list into both backends. */
    record(&list, -1);
    const lh_usize_t list_size = lh_array_get_size(&list);
    lh_draw_pieces_try_get_region(&screen, &screen, &cell, &region);
    lh_os_system_megadrive_screen_map(PLANE_ADDRESS, ORDER);
    lh_os_system_megadrive_vdp_wait_vblank_start();
    lh_u32_t start = lh_os_system_megadrive_frame_get_count();
    lh_array_clear(&fills);
    lh_draw_machine_play(&machine, lh_array_get_begin(&list), list_size, &region);
    lh_draw_pieces_play_fills(&md_backend, &screen_backend, lh_array_get_begin(&fills),
                              lh_array_get_size(&fills), &region, &piece, &band);
    lh_os_system_megadrive_draw_flush(&screen_backend);
    frames_cards_pixel = lh_os_system_megadrive_frame_get_count() - start;
    read_back_picture();

    /* The solid tiles again: the pixel path's picture took the first tiles of
       VRAM, and the map path's cells name them. The picture is in RAM now, so
       the VRAM is the map path's. */
    lh_os_system_megadrive_tileset_send(&tileset);

    lh_os_system_megadrive_vdp_wait_vblank_start();
    start = lh_os_system_megadrive_frame_get_count();
    lh_array_clear(&fills);
    lh_draw_machine_play(&machine, lh_array_get_begin(&list), list_size, &region);
    lh_draw_pieces_play_fills(&map_table, &map_backend, lh_array_get_begin(&fills),
                              lh_array_get_size(&fills), &region, &piece, &band);
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    frames_cards_map = lh_os_system_megadrive_frame_get_count() - start;
    read_back_map();
    lh_usize_t cells_differing = 0U;
    lh_usize_t pixels_differing = 0U;
    compare(&screen, &cells_differing, &pixels_differing);
    cells_differing_cards = cells_differing;
    pixels_differing_cards = pixels_differing;

    /* The same scene on the grid: the two pictures must be the same. */
    lh_array_clear(&list);
    record_grid(&list, -1);
    const lh_usize_t grid_size = lh_array_get_size(&list);
    lh_os_system_megadrive_screen_map(PLANE_ADDRESS, ORDER);
    lh_os_system_megadrive_vdp_wait_vblank_start();
    start = lh_os_system_megadrive_frame_get_count();
    lh_array_clear(&fills);
    lh_draw_machine_play(&machine, lh_array_get_begin(&list), grid_size, &region);
    lh_draw_pieces_play_fills(&md_backend, &screen_backend, lh_array_get_begin(&fills),
                              lh_array_get_size(&fills), &region, &piece, &band);
    lh_os_system_megadrive_draw_flush(&screen_backend);
    frames_grid_pixel = lh_os_system_megadrive_frame_get_count() - start;
    read_back_picture();

    /* The solid tiles again: the pixel path's picture took the first tiles of
       VRAM, and the map path's cells name them. The picture is in RAM now, so
       the VRAM is the map path's. */
    lh_os_system_megadrive_tileset_send(&tileset);

    lh_os_system_megadrive_vdp_wait_vblank_start();
    start = lh_os_system_megadrive_frame_get_count();
    lh_array_clear(&fills);
    lh_draw_machine_play(&machine, lh_array_get_begin(&list), grid_size, &region);
    lh_draw_pieces_play_fills(&map_table, &map_backend, lh_array_get_begin(&fills),
                              lh_array_get_size(&fills), &region, &piece, &band);
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    frames_grid_map = lh_os_system_megadrive_frame_get_count() - start;
    read_back_map();
    compare(&screen, &cells_differing, &pixels_differing);
    cells_differing_grid = cells_differing;
    pixels_differing_grid = pixels_differing;

    /* One label changed: card 5's title, re-recorded, only its rectangle
       played. */
    lh_array_clear(&list);
    record_grid(&list, 5);
    const lh_math_rect_t label = grid_title_rect(5);
    lh_draw_pieces_try_get_region(&screen, &label, &cell, &region);
    lh_os_system_megadrive_screen_map(PLANE_ADDRESS, ORDER);
    lh_os_system_megadrive_vdp_wait_vblank_start();
    start = lh_os_system_megadrive_frame_get_count();
    lh_array_clear(&fills);
    lh_draw_machine_play(&machine, lh_array_get_begin(&list), lh_array_get_size(&list), &region);
    lh_draw_pieces_play_fills(&md_backend, &screen_backend, lh_array_get_begin(&fills),
                              lh_array_get_size(&fills), &region, &piece, &band);
    lh_os_system_megadrive_draw_flush(&screen_backend);
    frames_label_pixel = lh_os_system_megadrive_frame_get_count() - start;
    read_back_picture();

    /* The solid tiles again: the pixel path's picture took the first tiles of
       VRAM, and the map path's cells name them. The picture is in RAM now, so
       the VRAM is the map path's. */
    lh_os_system_megadrive_tileset_send(&tileset);

    lh_os_system_megadrive_vdp_wait_vblank_start();
    start = lh_os_system_megadrive_frame_get_count();
    lh_array_clear(&fills);
    lh_draw_machine_play(&machine, lh_array_get_begin(&list), lh_array_get_size(&list), &region);
    lh_draw_pieces_play_fills(&map_table, &map_backend, lh_array_get_begin(&fills),
                              lh_array_get_size(&fills), &region, &piece, &band);
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    frames_label_map = lh_os_system_megadrive_frame_get_count() - start;
    read_back_map();
    compare(&region, &cells_differing, &pixels_differing);
    cells_differing_label = cells_differing;
    pixels_differing_label = pixels_differing;

    /* Back in crt0.s, which stops at _halt: a debugger breaks there. */
    return 0;
}
