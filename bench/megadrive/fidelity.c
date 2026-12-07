/**
 * @file fidelity.c
 * @brief What the cards scene's exact edges would cost: the cells that are
 *        not one solid colour, the tiles they would need, and what it takes
 *        to send those tiles.
 *
 * docs/design/megadrive.md, slice S4, step 1. The map path rounds a rectangle
 * off the 8-pixel grid out to whole cells, so the cards scene — a card is 70
 * by 64 pixels — is not drawn the way the list asks for it. Whether the
 * backend should draw it exactly is the owner's question, and this stand
 * measures what the answer would cost. It changes nothing in the engine: it
 * plays the scene the way bench/megadrive/compare.c plays it, and counts.
 *
 * The picture the list asks for is taken cell by cell. Every fill of the list
 * is cut to one cell, which leaves a rectangle inside the 8 x 8 cell — the
 * part of the cell that fill covers, named by its four insets — and the fills
 * are painted in the list's order, so the last fill that covers a pixel wins.
 * The fills are read from the stored list with the reader
 * (lh/core/draw/reader.h) and placed with the state (lh/core/draw/state.h),
 * the two bricks the machine itself uses, so what is counted is the list the
 * machine plays and not a second copy of the scene's geometry.
 *
 * What is counted, for each of the 40 x 28 cells of the screen:
 *
 * - `cells_solid`: every pixel of the cell is the same colour, so a solid
 *   tile of the tileset draws it exactly;
 * - `cells_mixed`: the cell is more than one colour, so it needs a tile that
 *   is not solid. This is the number the map path gets wrong, and
 *   `cells_differing_today` says the same thing from the other side: how many
 *   cells the map the backend really left differ from the picture the list
 *   asks for;
 * - `cells_uncovered`: no fill touches the cell, so the picture there is what
 *   the cell held before.
 *
 * Two counts say how many tiles exactness would take:
 *
 * - `pictures_count` and `pictures_non_solid`: the different 8 x 8 pictures
 *   the cells need — all of them, and those that are not a solid tile. A cell
 *   names one tile, so this is the number of tiles exactness needs, and
 *   `picture_cells` / `picture_colors` say how many cells each of them serves
 *   and how many colours it holds;
 * - `pairs_count` and `pairs_visible_count`: the different pairs of a colour
 *   and a covered part of a cell (the four insets), all of them and those that
 *   still show in a cell that needs a tile which is not solid. A pair is what
 *   a tile of one colour over the cell's own colour would be, and it is not
 *   enough on its own: a cell two fills cross needs two of them, and a cell
 *   whose second fill hides part of the first needs a picture no pair
 *   describes. `cells_by_pairs` says how many of the cells that need a tile
 *   which is not solid one pair is enough for, and how many are not.
 *
 * `tile_bytes` is what the tiles that are not solid would cost to send — 32
 * bytes a tile (lh/os/system/megadrive/tiles.h) — and what the upload's own
 * rule makes of them (lh/os/system/megadrive/upload.h): `tile_blanks`, the
 * blanks the upload's part rule cuts the transfer into, `tile_lines_blanks`,
 * the blanks it takes when it is cut into runs a blank's lines can hold,
 * `tile_lines`, the lines of a blank the whole run needs, and
 * `tile_latest_phase`, the last line of a blank at which it still goes at
 * once (`tile_goes_at_once` is 0 when no line of a blank takes it). The same
 * are measured for the pairs alone (`pair_tile_*`) and for the tiles and the
 * plane's map together (`map_tile_*`), which is what a frame would send if
 * the tiles went with it.
 *
 * The stand measures what the scene costs today as well, the way
 * bench/megadrive/label.c measures its phases: `frames_cards_play` /
 * `lines_cards_play` for the play, `frames_cards_flush` /
 * `lines_cards_flush` for the flush of the whole plane, and
 * `frames_cards_map` / `lines_cards_map` for the two together. The play does
 * not fit in a frame, so it starts at the first line of the active display
 * and its flush waits for the blank after it.
 *
 * The results stay in RAM for a debugger (fidelity.gdb stops at `_halt`;
 * `volatile`, so link-time optimization keeps what only a debugger reads).
 */

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/converter/backend.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/palette.h>
#include <lh/core/memory/heap.h>
#include <lh/core/memory/std.h>
#include <lh/os/system/megadrive/cram.h>
#include <lh/os/system/megadrive/draw/map.h>
#include <lh/os/system/megadrive/frame.h>
#include <lh/os/system/megadrive/tiles.h>
#include <lh/os/system/megadrive/vdp.h>

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 224

#define DMA_BUDGET 7168U
#define HEAP_BYTES 8192U

/* The plane's map: where the map path draws. */
#define PLANE_ADDRESS 0xC000U
/* The solid tiles: the first tiles of VRAM, so a cell of the map can name
   them. */
#define TILESET_ADDRESS 0x0000U

#define CARD_COLUMNS 4
#define CARD_ROWS 3
#define CARD_GAP 8
#define CARD_WIDTH ((SCREEN_WIDTH - (CARD_COLUMNS + 1) * CARD_GAP) / CARD_COLUMNS)
#define CARD_HEIGHT ((SCREEN_HEIGHT - (CARD_ROWS + 1) * CARD_GAP) / CARD_ROWS)
#define TITLE_HEIGHT 12
#define ICON_SIZE 16

/* Lines the whole cards scene takes: it does not fit in a frame, so its play
   starts at the first line of the active display and its flush waits. */
#define SCENE_PLAY_LINES 4096U

/* Pixels on each side of a cell, and in one cell. */
#define CELL_SIZE LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE
#define CELL_PIXELS (CELL_SIZE * CELL_SIZE)

/* Room for what the stand keeps: the fills of the list, the pieces of one
   cell, the pictures the cells need and the pairs they are made of. A count
   that does not fit is reported (`*_overflow`) and never dropped in
   silence. */
#define FILL_CAPACITY 64U
#define PIECE_CAPACITY 16U
#define PICTURE_CAPACITY 128U
#define PAIR_CAPACITY 160U
#define PAIRS_PER_CELL_CAPACITY (PIECE_CAPACITY + 1U)

/* A picture is painted with this first: no fill covers the pixel. */
#define PICTURE_NONE 0xFFU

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

/* The map path's plane's map in RAM. */
lh_u16_t map_cells[LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS];
/* The solid tiles of the tileset. */
lh_u32_t solid_tiles[LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE / 4U];
/* The list comes from here. */
lh_byte_t heap_buffer[HEAP_BYTES];

/* The fills of the list, in the order the machine plays them: the rectangle
   as the state placed it and cut it to the screen, and the colour's index in
   the line of CRAM. */
lh_math_rect_t fill_rects[FILL_CAPACITY];
lh_u32_t fill_colors[FILL_CAPACITY];
volatile lh_usize_t fills_count;
volatile lh_usize_t state_commands;
volatile lh_usize_t commands_refused;

/* The pieces of the cell being looked at: one key per fill that touches it
   (::piece_key). */
lh_u32_t piece_keys[PIECE_CAPACITY];
volatile lh_usize_t pieces_overflow;
volatile lh_usize_t max_pieces_in_cell;

/* The picture of the cell being looked at: one colour index a pixel, row
   after row. */
lh_byte_t cell_picture[CELL_PIXELS];

/* The pictures the cells need, and how many cells each of them serves. */
lh_byte_t picture_table[PICTURE_CAPACITY][CELL_PIXELS];
volatile lh_u32_t picture_cells[PICTURE_CAPACITY];
volatile lh_u32_t picture_colors[PICTURE_CAPACITY];
volatile lh_usize_t pictures_count;
volatile lh_usize_t pictures_non_solid;
volatile lh_usize_t pictures_overflow;

/* The pairs of a colour and a covered part of a cell: every one the scene
   holds, and those that still show in a cell that needs a tile which is not
   solid. A key is `colour | left << 4 | top << 8 | right << 12 |
   bottom << 16`. */
volatile lh_u32_t pair_keys[PAIR_CAPACITY];
volatile lh_u32_t pair_cells[PAIR_CAPACITY];
volatile lh_usize_t pairs_count;
volatile lh_usize_t pairs_overflow;
volatile lh_u32_t pair_visible_keys[PAIR_CAPACITY];
volatile lh_u32_t pair_visible_cells[PAIR_CAPACITY];
volatile lh_usize_t pairs_visible_count;
volatile lh_usize_t pairs_visible_overflow;

/* The cells that need a tile which is not solid, by the number of pairs that
   still show in them: `0` is a cell no pair describes, `1` a cell one pair is
   enough for. */
volatile lh_u32_t cells_by_pairs[PAIRS_PER_CELL_CAPACITY];

/* The cells of the screen. */
volatile lh_usize_t cells_solid;
volatile lh_usize_t cells_mixed;
volatile lh_usize_t cells_uncovered;
volatile lh_usize_t cells_differing_today;
volatile lh_usize_t max_colors_in_cell;

/* What the tiles would cost to send, by the upload's own rule. `*_blanks`
   cuts the transfer by the upload's part rule, `*_lines_blanks` into runs a
   blank's lines take; `*_lines` is the lines of a blank the whole run needs
   and `*_goes_at_once` says whether any line of a blank takes it at all. */
volatile lh_u32_t blank_lines;
volatile lh_usize_t blank_run_bytes;
volatile lh_usize_t tile_bytes;
volatile lh_u32_t tile_blanks;
volatile lh_u32_t tile_lines_blanks;
volatile lh_u32_t tile_lines;
volatile lh_u32_t tile_latest_phase;
volatile lh_u32_t tile_goes_at_once;
volatile lh_usize_t pair_tile_bytes;
volatile lh_u32_t pair_tile_blanks;
volatile lh_u32_t pair_tile_lines_blanks;
volatile lh_u32_t pair_tile_lines;
volatile lh_usize_t map_bytes;
volatile lh_usize_t map_tile_bytes;
volatile lh_u32_t map_tile_blanks;
volatile lh_u32_t map_tile_lines_blanks;
volatile lh_u32_t map_tile_lines;
volatile lh_u32_t map_tile_latest_phase;
volatile lh_u32_t map_tile_goes_at_once;

/* What the scene costs today. */
volatile lh_u32_t frames_cards_play;
volatile lh_u32_t lines_cards_play;
volatile lh_u32_t frames_cards_flush;
volatile lh_u32_t lines_cards_flush;
volatile lh_u32_t frames_cards_map;
volatile lh_u32_t lines_cards_map;

/* Mode 5, 320x224, display, DMA and the vertical blank interrupt on; plane A
   at 0xC000, B at 0xE000, window 0xF000, sprites 0xD800, H scroll 0xFC00;
   64x32 planes; backdrop colour 0; auto-increment 2. */
const lh_u8_t vdp_registers[] = {0x04, 0x74, 0x30, 0x3C, 0x07, 0x6C, 0x00, 0x00, 0x00, 0x00,
                                 0xFF, 0x00, 0x81, 0x3F, 0x00, 0x02, 0x01, 0x00, 0x00};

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

/* The cards scene, the list bench/megadrive/compare.c records and plays: the
   background, then one chunk per card — its shadow, the card, the title and
   the icon. */
lh_void
record_cards(lh_array_t *list)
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
        lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
        lh_draw_canvas_fill_rect(&canvas, &shadow, colors[1]);
        lh_draw_canvas_fill_rect(&canvas, &card, colors[2]);
        lh_draw_canvas_fill_rect(&canvas, &title, titles[i % 3]);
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

/* Wait until the beam leaves the vertical blank: the first line of the active
   display. The blank is waited for first, so the wait means the same thing
   wherever the beam was. The beam's position comes from the HV counter, which
   no read clears. */
lh_void
wait_vblank_end(lh_void)
{
    lh_os_system_megadrive_vdp_wait_vblank_start();
    while (
        lh_os_system_megadrive_vdp_is_beam_in_vblank(lh_os_system_megadrive_vdp_get_hv_counter()))
    {
    }
}

/* Wait for line @p line of the active display. The beam's line is exact from
   the first line of the display to its last (the V counter's repeat is inside
   the blank), so a play can be started at a line the flush can follow. */
lh_void
wait_beam_line(lh_u32_t line)
{
    wait_vblank_end();
    while (lh_os_system_megadrive_vdp_get_beam_line(lh_os_system_megadrive_vdp_get_hv_counter()) <
           line)
    {
    }
}

/* The line of the frame at which a play of @p play_lines must start so that it
   ends by line @p phase of the blank that follows: the play writes only RAM,
   so it may start in the active display. A play that does not fit starts at
   the first line, and its flush waits for the blank after it. */
lh_u32_t
play_start_line(lh_u32_t play_lines, lh_u32_t phase)
{
    const lh_u32_t latest = LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_START_LINE + phase;
    if (play_lines >= latest)
    {
        return 0U;
    }
    return latest - play_lines;
}

/* Scanlines between two readings of the frame counter and the HV counter. */
lh_u32_t
elapsed_scanlines(lh_u32_t f0, lh_u16_t hv0, lh_u32_t f1, lh_u16_t hv1)
{
    const lh_u32_t t0 = f0 * LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME +
                        lh_os_system_megadrive_vdp_get_vblank_phase(hv0);
    const lh_u32_t t1 = f1 * LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME +
                        lh_os_system_megadrive_vdp_get_vblank_phase(hv1);
    return t1 - t0;
}

/* The fills of the stored list @p data, as the machine would place them: the
   state moves and cuts every command, the palette turns its colour into an
   index, and what does not reach @p screen is not drawn. `state_commands`
   counts the commands that change where drawing goes and `commands_refused`
   those the machine would refuse, so a list this stand does not understand is
   seen rather than half counted. */
lh_void
collect_fills(const lh_byte_t *data, lh_usize_t size, const lh_math_rect_t *screen,
              lh_draw_palette_t *palette)
{
    fills_count = 0U;
    state_commands = 0U;
    commands_refused = 0U;

    lh_draw_state_t state;
    lh_draw_state_init(&state);
    lh_draw_reader_t reader;
    lh_draw_reader_init(&reader, data, size);
    lh_draw_chunk_header_t header;
    while (lh_draw_reader_try_read_chunk(&reader, &header))
    {
        lh_draw_command_t command;
        while (lh_draw_reader_try_read_command(&reader, &command))
        {
            if (lh_draw_command_get_kind(&command) != lh_draw_command_kind_fill_rect)
            {
                ++state_commands;
                if (!lh_draw_state_try_apply(&state, &command))
                {
                    ++commands_refused;
                }
                continue;
            }

            lh_math_rect_t placed;
            if (!lh_draw_state_try_measure(&state, lh_draw_command_get_rect(&command), &placed))
            {
                ++commands_refused;
                continue;
            }

            lh_math_rect_t visible;
            if (!lh_math_rect_try_get_intersection(&placed, screen, &visible))
            {
                continue;
            }

            lh_u32_t index = 0U;
            if (!lh_draw_palette_try_convert(lh_cast_static(lh_ptr, palette),
                                             lh_draw_command_get_color(&command), &index))
            {
                ++commands_refused;
                continue;
            }

            if (fills_count >= FILL_CAPACITY)
            {
                ++commands_refused;
                continue;
            }

            lh_math_rect_copy(&visible, &fill_rects[fills_count]);
            fill_colors[fills_count] = index;
            ++fills_count;
        }
    }
}

/* The key of a piece: the colour and the four insets of the part of the cell
   the fill covers — how far the covered part starts from the cell's left and
   top edge, and how far it stops from its right and bottom edge. */
lh_u32_t
piece_key(lh_u32_t color, lh_u32_t left, lh_u32_t top, lh_u32_t right, lh_u32_t bottom)
{
    return lh_bit_or(lh_bit_or(lh_bit_or(color, lh_bit_shl(left, 4U)), lh_bit_shl(top, 8U)),
                     lh_bit_or(lh_bit_shl(right, 12U), lh_bit_shl(bottom, 16U)));
}

lh_u32_t
piece_color(lh_u32_t key)
{
    return lh_bit_and(key, 0xFU);
}

lh_u32_t
piece_left(lh_u32_t key)
{
    return lh_bit_and(lh_bit_shr(key, 4U), 0xFU);
}

lh_u32_t
piece_top(lh_u32_t key)
{
    return lh_bit_and(lh_bit_shr(key, 8U), 0xFU);
}

lh_u32_t
piece_right(lh_u32_t key)
{
    return lh_bit_and(lh_bit_shr(key, 12U), 0xFU);
}

lh_u32_t
piece_bottom(lh_u32_t key)
{
    return lh_bit_and(lh_bit_shr(key, 16U), 0xFU);
}

/* Whether the piece @p key covers less than the whole cell: a fill that
   covers a cell entirely needs no tile of its own, the solid tile of its
   colour draws it. */
lh_bool_t
piece_is_partial(lh_u32_t key)
{
    return lh_cast_static(lh_bool_t,
                          (lh_bit_or(lh_bit_or(piece_left(key), piece_top(key)),
                                     lh_bit_or(piece_right(key), piece_bottom(key))) != 0U));
}

/* The pieces of the cell at (@p column, @p row): every fill that touches it,
   in the order the list holds them, so painting them in order leaves the
   picture the list asks for. A fill that does not reach the cell is not a
   piece. Returns how many pieces there are; a cell with more pieces than the
   stand keeps is counted in `pieces_overflow`. */
lh_usize_t
collect_pieces(lh_usize_t column, lh_usize_t row)
{
    const lh_math_scalar_t cell_x = lh_cast_static(lh_math_scalar_t, column * CELL_SIZE);
    const lh_math_scalar_t cell_y = lh_cast_static(lh_math_scalar_t, row * CELL_SIZE);
    lh_usize_t pieces = 0U;
    for (lh_usize_t fill = 0U; fill < fills_count; ++fill)
    {
        const lh_math_rect_t *fill_rect = &fill_rects[fill];
        const lh_math_scalar_t x = lh_math_rect_get_x(fill_rect);
        const lh_math_scalar_t y = lh_math_rect_get_y(fill_rect);
        const lh_math_scalar_t far_x = x + lh_math_rect_get_width(fill_rect);
        const lh_math_scalar_t far_y = y + lh_math_rect_get_height(fill_rect);
        const lh_u32_t left = lh_cast_static(lh_u32_t, lh_math_max(x, cell_x) - cell_x);
        const lh_u32_t top = lh_cast_static(lh_u32_t, lh_math_max(y, cell_y) - cell_y);
        const lh_u32_t right =
            lh_cast_static(lh_u32_t, (cell_x + CELL_SIZE) - lh_math_min(far_x, cell_x + CELL_SIZE));
        const lh_u32_t bottom =
            lh_cast_static(lh_u32_t, (cell_y + CELL_SIZE) - lh_math_min(far_y, cell_y + CELL_SIZE));
        if (left >= CELL_SIZE || top >= CELL_SIZE || right >= CELL_SIZE || bottom >= CELL_SIZE)
        {
            continue;
        }

        if (pieces >= PIECE_CAPACITY)
        {
            ++pieces_overflow;
            continue;
        }

        piece_keys[pieces] = piece_key(fill_colors[fill], left, top, right, bottom);
        ++pieces;
    }
    return pieces;
}

/* Paint the picture of the cell from its @p pieces, in their order: the last
   fill that covers a pixel wins, as it does on the screen. */
lh_void
paint_picture(lh_usize_t pieces)
{
    lh_memory_std_set(cell_picture, lh_cast_static(lh_byte_t, PICTURE_NONE), CELL_PIXELS);
    for (lh_usize_t piece = 0U; piece < pieces; ++piece)
    {
        const lh_u32_t key = piece_keys[piece];
        const lh_byte_t color = lh_cast_static(lh_byte_t, piece_color(key));
        for (lh_u32_t y = piece_top(key); y < CELL_SIZE - piece_bottom(key); ++y)
        {
            for (lh_u32_t x = piece_left(key); x < CELL_SIZE - piece_right(key); ++x)
            {
                cell_picture[y * CELL_SIZE + x] = color;
            }
        }
    }
}

/* How many different colours the painted picture holds, and whether any pixel
   of it is covered by no fill at all: a cell nothing touches is not a picture
   the list asks for, it is what the cell held before. */
lh_usize_t
count_picture_colors(lh_bool_t *uncovered)
{
    lh_u32_t seen = 0U;
    lh_usize_t bare = 0U;
    for (lh_usize_t pixel = 0U; pixel < CELL_PIXELS; ++pixel)
    {
        const lh_byte_t color = cell_picture[pixel];
        if (color == PICTURE_NONE)
        {
            ++bare;
            continue;
        }
        lh_bit_set(seen, lh_bit_mask(color));
    }

    lh_usize_t colors = 0U;
    for (lh_u32_t color = 0U; color < LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS; ++color)
    {
        if (!lh_bit_disjoint(seen, lh_bit_mask(color)))
        {
            ++colors;
        }
    }
    *uncovered = lh_cast_static(lh_bool_t, bare == CELL_PIXELS);
    return colors;
}

/* Whether the piece @p key still shows in the painted picture: at least one
   pixel it covers is its colour once every later fill has been painted. */
lh_bool_t
piece_shows(lh_u32_t key)
{
    const lh_byte_t color = lh_cast_static(lh_byte_t, piece_color(key));
    for (lh_u32_t y = piece_top(key); y < CELL_SIZE - piece_bottom(key); ++y)
    {
        for (lh_u32_t x = piece_left(key); x < CELL_SIZE - piece_right(key); ++x)
        {
            if (cell_picture[y * CELL_SIZE + x] == color)
            {
                return lh_bool_true;
            }
        }
    }
    return lh_bool_false;
}

/* The picture of the painted cell in the stand's table: how many cells need
   it, and how many colours it holds. A picture that is not there yet is
   added; one that does not fit is counted in `pictures_overflow`. */
lh_usize_t
find_picture(lh_usize_t colors)
{
    for (lh_usize_t at = 0U; at < pictures_count; ++at)
    {
        if (lh_ptr_is_null(lh_memory_std_compare(picture_table[at], cell_picture, CELL_PIXELS)))
        {
            ++picture_cells[at];
            return at;
        }
    }

    if (pictures_count >= PICTURE_CAPACITY)
    {
        ++pictures_overflow;
        return PICTURE_CAPACITY;
    }

    const lh_usize_t at = pictures_count;
    lh_memory_std_copy(picture_table[at], cell_picture, CELL_PIXELS);
    picture_cells[at] = 1U;
    picture_colors[at] = lh_cast_static(lh_u32_t, colors);
    if (colors > 1U)
    {
        ++pictures_non_solid;
    }
    pictures_count = at + 1U;
    return at;
}

/* The pair @p key in a table of pairs: how many cells it serves. A pair that
   is not there yet is added; one that does not fit is counted in
   @p overflow. */
lh_usize_t
find_pair(volatile lh_u32_t *keys, volatile lh_u32_t *cells, volatile lh_usize_t *count,
          volatile lh_usize_t *overflow, lh_u32_t key)
{
    for (lh_usize_t at = 0U; at < *count; ++at)
    {
        if (keys[at] == key)
        {
            ++cells[at];
            return at;
        }
    }

    if (*count >= PAIR_CAPACITY)
    {
        ++*overflow;
        return PAIR_CAPACITY;
    }

    const lh_usize_t at = *count;
    keys[at] = key;
    cells[at] = 1U;
    *count = at + 1U;
    return at;
}

/* The colour of the solid tile @p tile, or ::PICTURE_NONE when the tileset
   has no solid tile of that index: what a cell of the map the backend left
   shows. */
lh_byte_t
color_of_tile(const lh_os_system_megadrive_tileset_t *tileset, lh_u16_t tile)
{
    for (lh_u8_t color = 0U; color < LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS; ++color)
    {
        if (lh_os_system_megadrive_tileset_get_tile_index(tileset, color) == tile)
        {
            return color;
        }
    }
    return PICTURE_NONE;
}

/* Everything the cell at (@p column, @p row) asks for, counted into the
   stand's tables, and whether the cell the backend left — one solid tile, of
   the colour @p map_color — shows it. */
lh_void
count_cell(lh_usize_t column, lh_usize_t row, lh_byte_t map_color)
{
    const lh_usize_t pieces = collect_pieces(column, row);
    if (pieces > max_pieces_in_cell)
    {
        max_pieces_in_cell = pieces;
    }

    paint_picture(pieces);

    lh_bool_t uncovered = lh_bool_false;
    const lh_usize_t colors = count_picture_colors(&uncovered);
    if (colors > max_colors_in_cell)
    {
        max_colors_in_cell = colors;
    }

    if (uncovered)
    {
        ++cells_uncovered;
        return;
    }

    if (colors == 1U)
    {
        ++cells_solid;
    }
    else
    {
        ++cells_mixed;
    }

    find_picture(colors);

    lh_usize_t pairs_showing = 0U;
    for (lh_usize_t piece = 0U; piece < pieces; ++piece)
    {
        const lh_u32_t key = piece_keys[piece];
        find_pair(pair_keys, pair_cells, &pairs_count, &pairs_overflow, key);
        if (colors > 1U && piece_is_partial(key) && piece_shows(key))
        {
            find_pair(pair_visible_keys, pair_visible_cells, &pairs_visible_count,
                      &pairs_visible_overflow, key);
            ++pairs_showing;
        }
    }

    if (colors > 1U)
    {
        ++cells_by_pairs[pairs_showing];
    }

    for (lh_usize_t pixel = 0U; pixel < CELL_PIXELS; ++pixel)
    {
        const lh_byte_t color = cell_picture[pixel];
        if (color != PICTURE_NONE && color != map_color)
        {
            ++cells_differing_today;
            return;
        }
    }
}

/* Every cell of the screen, counted against the map the backend left. */
lh_void
count_scene(const lh_os_system_megadrive_draw_map_t *map_backend,
            const lh_os_system_megadrive_tileset_t *tileset)
{
    const lh_byte_t *cells = lh_os_system_megadrive_draw_map_get_cells(map_backend);
    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            const lh_u16_t tile = lh_os_system_megadrive_draw_map_get_cell(
                cells, row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS + column);
            count_cell(column, row, color_of_tile(tileset, tile));
        }
    }
}

/* The largest run a blank takes at its first line: the most bytes for which
 * the upload's own rule holds with every line of the blank left
 * (::lh_os_system_megadrive_upload_get_lines_left). A transfer larger than
 * this has to be sent in more than one blank.
 */
lh_usize_t
largest_run_of_blank(const lh_os_system_megadrive_upload_t *upload)
{
    const lh_u32_t lines_left = lh_os_system_megadrive_upload_get_lines_left(0U);
    lh_usize_t bytes = lh_os_system_megadrive_upload_get_budget(upload);
    while (bytes > 0U &&
           !lh_os_system_megadrive_upload_has_room_in_lines(upload, bytes, lines_left))
    {
        --bytes;
    }
    return bytes;
}

/* The blanks a transfer of @p bytes takes when it goes in runs of at most
 * @p run bytes: one run a blank, the rest in the next.
 */
lh_u32_t
blanks_of_runs(lh_usize_t bytes, lh_usize_t run)
{
    lh_u32_t blanks = 0U;
    while (bytes > 0U)
    {
        bytes -= lh_math_min(bytes, run);
        ++blanks;
    }
    return blanks;
}

/* The lines of a blank a run of @p bytes needs: the fewest lines left at
 * which the upload's own rule still takes the run
 * (::lh_os_system_megadrive_upload_has_room_in_lines), or one more than a
 * blank has when no line of a blank takes it.
 */
lh_u32_t
lines_of_run(const lh_os_system_megadrive_upload_t *upload, lh_usize_t bytes)
{
    for (lh_u32_t lines = 0U; lines <= LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES; ++lines)
    {
        if (lh_os_system_megadrive_upload_has_room_in_lines(upload, bytes, lines))
        {
            return lines;
        }
    }
    return LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES + 1U;
}

int
main(lh_void)
{
    set_up_screen();
    lh_os_system_megadrive_frame_enable();

    lh_memory_heap_t heap;
    lh_memory_heap_init(&heap, heap_buffer, sizeof(heap_buffer));
    lh_memory_allocator_t allocator;
    lh_memory_heap_init_allocator(&heap, &allocator);
    lh_array_t list;
    lh_array_init_by(&list, 1U, &allocator);
    lh_array_reserve(&list, 1024U);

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

    /* The frame enters the map backend directly: machine -> converter
       (palette: colour -> index) -> map backend. */
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS);
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, lh_draw_palette_try_convert, &palette, &map_table,
                           &map_backend);
    lh_draw_backend_t converter_backend;
    lh_draw_converter_backend_init(&converter_backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &converter_backend, &converter);

    const lh_math_rect_t screen = rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

    /* The cards scene, recorded once: the list the machine plays is the list
       the stand counts. */
    record_cards(&list);
    collect_fills(lh_array_get_begin(&list), lh_array_get_size(&list), &screen, &palette);

    /* The scene as the map path draws it today, measured the way
       bench/megadrive/label.c measures its phases. The play does not fit in a
       frame, so it starts at the first line of the active display and its
       flush waits for the blank after it. */
    const lh_u32_t latest_phase = lh_os_system_megadrive_upload_get_latest_phase(
        lh_os_system_megadrive_draw_map_get_upload(&map_backend),
        lh_os_system_megadrive_draw_map_get_flush_bytes(&map_backend));
    wait_beam_line(play_start_line(SCENE_PLAY_LINES, latest_phase));
    const lh_u32_t play_f0 = lh_os_system_megadrive_frame_get_count();
    const lh_u16_t play_hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_draw_machine_play(&machine, lh_array_get_begin(&list), lh_array_get_size(&list), &screen);
    const lh_u16_t play_hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    const lh_u32_t play_f1 = lh_os_system_megadrive_frame_get_count();
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    const lh_u16_t flush_hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    const lh_u32_t flush_f1 = lh_os_system_megadrive_frame_get_count();
    frames_cards_play = play_f1 - play_f0;
    lines_cards_play = elapsed_scanlines(play_f0, play_hv0, play_f1, play_hv1);
    frames_cards_flush = flush_f1 - play_f1;
    lines_cards_flush = elapsed_scanlines(play_f1, play_hv1, flush_f1, flush_hv1);
    frames_cards_map = flush_f1 - play_f0;
    lines_cards_map = elapsed_scanlines(play_f0, play_hv0, flush_f1, flush_hv1);

    /* What the picture the list asks for needs, counted against the map the
       backend left. */
    count_scene(&map_backend, &tileset);

    /* What the tiles would cost to send, by the upload's own rule: the tiles
       that are not solid, the pairs alone, and the tiles together with the
       plane's map. */
    lh_os_system_megadrive_upload_t upload;
    lh_os_system_megadrive_upload_init(&upload, DMA_BUDGET);

    /* A blank offers `blank_lines` lines once the margin is off, so it takes a
       run of at most `blank_run_bytes`; the upload's own part rule
       (::lh_os_system_megadrive_upload_get_part) cuts by the budget alone,
       which is what `*_blanks` counts, and `*_lines_blanks` counts the blanks
       when the transfer is cut into runs a blank's lines take. */
    blank_lines = lh_os_system_megadrive_upload_get_lines_left(0U);
    blank_run_bytes = largest_run_of_blank(&upload);

    tile_bytes = pictures_non_solid * LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE;
    tile_blanks =
        blanks_of_runs(tile_bytes, lh_os_system_megadrive_upload_get_part(&upload, tile_bytes));
    tile_lines_blanks = blanks_of_runs(tile_bytes, blank_run_bytes);
    tile_lines = lines_of_run(&upload, tile_bytes);
    lh_u32_t phase = 0U;
    tile_goes_at_once = lh_cast_static(
        lh_u32_t, lh_os_system_megadrive_upload_try_get_latest_phase(&upload, tile_bytes, &phase));
    tile_latest_phase = phase;

    pair_tile_bytes = pairs_visible_count * LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE;
    pair_tile_blanks = blanks_of_runs(
        pair_tile_bytes, lh_os_system_megadrive_upload_get_part(&upload, pair_tile_bytes));
    pair_tile_lines_blanks = blanks_of_runs(pair_tile_bytes, blank_run_bytes);
    pair_tile_lines = lines_of_run(&upload, pair_tile_bytes);

    map_bytes = lh_os_system_megadrive_draw_map_get_flush_bytes(&map_backend);
    map_tile_bytes = map_bytes + tile_bytes;
    map_tile_blanks = blanks_of_runs(
        map_tile_bytes, lh_os_system_megadrive_upload_get_part(&upload, map_tile_bytes));
    map_tile_lines_blanks = blanks_of_runs(map_tile_bytes, blank_run_bytes);
    map_tile_lines = lines_of_run(&upload, map_tile_bytes);
    phase = 0U;
    map_tile_goes_at_once = lh_cast_static(
        lh_u32_t,
        lh_os_system_megadrive_upload_try_get_latest_phase(&upload, map_tile_bytes, &phase));
    map_tile_latest_phase = phase;

    /* Back in crt0.s, which stops at _halt: a debugger breaks there. */
    return 0;
}
