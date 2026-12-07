/**
 * @file exact_fast.c
 * @brief What the play of exact edges costs when it is written the way a
 *        competent implementation would write it: the fills walked once for
 *        the whole scene, the bounds of a piece hoisted out of the paint
 *        loops, the pictures told apart by a key, and a solid cell named
 *        without a picture at all.
 *
 * docs/design/megadrive.md, slice S4, step 3. Step 2 (bench/megadrive/exact.c)
 * measured the play a straightforward exact-edge implementation would do —
 * 366 frames / 95,906 lines for the play, 46,470,868 cycles, about 41,491 a
 * cell — and said what inflates it: every cell scans all 49 fills, the paint
 * loop asks a piece for its bounds once a pixel, and the look-up compares 64
 * bytes a picture. This stand measures the same play with those three things
 * written the way they should be, and asks whether it fits the six frames of
 * room against the budget of ten (about 767,000 cycles, about 685 a cell).
 *
 * The scene, the four phases of a cell, the measurement method and the
 * counters are bench/megadrive/exact.c's, so that the two stands are
 * comparable: the same cards scene, the same HV counter read around each
 * phase of each cell with the elapsed time kept only when both readings lie in
 * the active display, and one reading around the whole loop as a cross-check.
 * The counters of the scene — 658 solid cells, 462 mixed, 76 tiles, 2,432
 * bytes of tiles — have to come out the same here; an optimization that
 * changes them is a bug in the optimization.
 *
 * The engine has no exact-edge code and this stand adds none: the selection
 * and the assembly live here, in the stand, and nothing under `src/` or
 * `include/` is touched.
 *
 * What this stand does differently from exact.c:
 *
 * 1. **The fills are walked once for the scene, not once a cell**
 *    (::build_cell_pieces). Every fill is cut to the cells it touches and its
 *    piece is appended to each of them, in the order of the list, so that a
 *    cell's pieces are contiguous in `piece_keys` between `cell_starts[cell]`
 *    and `cell_cursors[cell]`. The cells a fill touches are found by dividing
 *    its rectangle by eight, and the insets of a piece are worked out once a
 *    fill-row and once a fill-column, not once a cell. A fill that covers a
 *    whole cell hides every piece before it: such a piece starts the cell's
 *    list again, and `pieces_hidden` counts what that dropped.
 * 2. **The bounds of a piece are hoisted** (::paint_cell). The four insets are
 *    read once a piece, outside the loops; a piece that spans the whole width
 *    of the cell is one call of the memory kernel (::lh_memory_std_set) for
 *    all its rows, and only a piece with a left or right inset is painted row
 *    by row.
 * 3. **Pictures are told apart by a key, not by their bytes**
 *    (::cell_piece_key, ::lookup_cell_tile). The key is built from the cell's
 *    pieces — the choice this stand makes, and not a hash of the 64 pixels:
 *    a piece key holds the colour and the four insets of a piece in sixteen
 *    bits, and the cell's key folds its pieces with a rotate, so that two
 *    cells that hold the same pieces hold the same key. The pictures already
 *    built are found through an open-addressed table of keys
 *    (`key_slots`), and the 64-byte compare of the memory kernel
 *    (::lh_memory_std_compare) only confirms a key match. Because a key made
 *    of the pieces is not a function of the picture, a cell whose picture is
 *    already built under another key would get a tile of its own: the
 *    count of tiles is therefore part of what this stand checks, and it comes
 *    out at the 76 exact.c builds.
 * 4. **A solid cell is named without a picture** (::collect_and_paint). A cell
 *    whose last piece covers the whole cell shows that piece's colour and
 *    nothing else, whatever was painted before it — so the cell names the
 *    tileset's solid tile of that colour and no picture is painted, no colour
 *    set is counted and nothing is searched. Every other cell is painted and
 *    looked up; ::count_cells_classified_wrong checks afterwards, cell by
 *    cell, that none of those was solid after all.
 *
 * The work an exact play adds is measured in five parts, the four phases of a
 * cell and the piece lists the cells are painted from:
 *
 * - **collect and paint** (`collect_and_paint`): the pieces of the cell (read
 *   from the lists the fills were walked into), the picture painted from them
 *   when the cell is not solid, and the cell's key;
 * - **look up** (`lookup_cell_tile`): the tile the cell names — the tileset's
 *   solid tile for a solid cell, the key table for any other;
 * - **build a new tile** (`build_cell_tile`): a picture the key table does not
 *   hold gets a tile index and is written into the stand's tile buffer in the
 *   packed 4-bit format the VDP reads (lh/os/system/megadrive/tiles.h);
 * - **write the map cell** (`write_cell_tile`): the cell of the plane's map
 *   names that tile index, through the map backend's own
 *   ::lh_os_system_megadrive_draw_map_set_cell;
 * - **build the piece lists** (`build_cell_pieces`): once a scene, not once a
 *   cell, so it is measured with one reading around it
 *   (`lines_build_pieces` / `cycles_build_pieces`) and not with a delta a
 *   cell.
 *
 * `cycles_exact_work` is the five together and `cycles_cell_average` the
 * average cell. The clock reads and the arithmetic around them are a harness
 * that is not part of the work: `measure_harness` runs the same loop over the
 * same cells with the same reads and no work, and
 * `cycles_harness_per_delta` is what one read-and-add costs. Every phase
 * figure has it taken off.
 *
 * The whole work is measured a second time without the harness at all
 * (`lines_exact_work_clean` / `cycles_exact_work_clean`), from one reading of
 * the frame counter and the HV counter around the loop, the way
 * bench/megadrive/label.c measures its phases. The two figures are a check on
 * each other: one is the sum of thousands of small readings turned into a
 * scene total, the other is one reading around all of them.
 *
 * The worst cell is the cell whose four phases together took the longest
 * (`cycles_worst_cell`, at `worst_cell_column` / `worst_cell_row`). Only a
 * cell whose four deltas were all kept can be the worst one, so
 * `cells_measured` says how many of the 1,120 cells were eligible and
 * `cells_refused` how many were not.
 *
 * The whole frame is measured the way label.c measures its phases, in blocks
 * that each start at a known line of the beam:
 *
 * - `frames_play_today` / `lines_play_today` and `frames_flush_today` /
 *   `lines_flush_today`: the scene as the map path plays it today — the
 *   machine plays the list into the map backend through the palette
 *   converter, and the whole plane's map goes to VRAM. This is the control.
 * - `lines_collect_fills`: reading the stored list and placing and cutting
 *   its fills, which an exact-edge play needs before it can look at a cell.
 * - `frames_play_exact` / `lines_play_exact`, `frames_flush_exact` /
 *   `lines_flush_exact` and `frames_frame_exact` / `lines_frame_exact`: the
 *   play of a frame with exact edges — the machine play as today **plus** this
 *   stand's work, the fills collected, the piece lists built and every cell
 *   chosen and built — and then the flush of the tiles and of the plane's map
 *   through one upload, so that both share the budget of a blank.
 *
 * What this stand does not measure: the picture is never checked against the
 * screen (bench/megadrive/compare.c checks the map path's cells), no tile is
 * ever read back from VRAM, and nothing here says how a damaged region would
 * change the work — every cell of the screen is done, as a full frame is.
 * What it does check is that the tiles it built hold the pictures they were
 * built from (`tile_bytes_wrong`), and that no cell it painted was solid
 * (`cells_classified_wrong`).
 *
 * The RAM the work needs is reported as well (`ram_*`): the piece lists, the
 * key table, the pictures, the tile buffer and the map, against the 64 KB the
 * Mega Drive has.
 *
 * The results stay in RAM for a debugger (exact_fast.gdb stops at `_halt`;
 * `volatile`, so link-time optimization keeps what only a debugger reads).
 */

#include <lh/core/bit/rotate.h>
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
/* Where the tiles this stand builds go in VRAM: right after the tileset's
   sixteen solid tiles, so that a cell of the map can name them too. */
#define EXACT_TILES_ADDRESS (TILESET_ADDRESS + LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE)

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

/* Pixels on each side of a cell, in one cell, and the bytes of one packed
   tile. */
#define CELL_SIZE LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE
#define CELL_PIXELS (CELL_SIZE * CELL_SIZE)
#define CELL_PACKED_SIZE LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE

/* The cells of the screen: 40 across, 28 down. */
#define SCREEN_CELLS LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES

/* Room for what the stand keeps: the fills of the list, the pieces of every
   cell, and the pictures the cells need. A count that does not fit is reported
   (`*_overflow`) and never dropped in silence. */
#define FILL_CAPACITY 64U
#define PIECE_CAPACITY 4096U
#define PICTURE_CAPACITY 128U

/* Slots of the key table: twice the pictures it can hold, so that a probe
   ends after a step or two. A slot holds the index of a picture plus one;
   zero is an empty slot. */
#define KEY_SLOTS 256U
#define KEY_SLOT_MASK (KEY_SLOTS - 1U)

/* The bits of a piece key that are not its colour: the four insets. A piece
   whose insets are all zero covers the whole cell. */
#define PIECE_INSETS_MASK 0xFFF0U

/* A picture is painted with this first: no fill covers the pixel. */
#define PICTURE_NONE 0xFFU

/* What a cell names when no tile of the tileset and no tile built so far shows
   its picture. */
#define TILE_NONE 0xFFFFU

/* A scanline of H40 NTSC, in 68000 cycles. */
#define CYCLES_PER_LINE 488U
/* H counter units in one line: the counter steps every two pixels. */
#define H_UNITS_PER_LINE 171U
/* The longest a delta may be, in lines, for the guard to keep it: the whole
   active display. A phase of one cell is far shorter, and a delta that left
   the active display and came back would show the phase falling back. */
#define DELTA_MAX_LINES LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_START_LINE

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
/* The tiles this stand builds, in the VDP's packed format; word-aligned, as an
   upload wants its source. */
lh_u32_t tile_buffer[PICTURE_CAPACITY * CELL_PACKED_SIZE / 4U];

/* The path the stand measures the control on: the tileset the cells name, and
   the map backend the machine plays into. */
lh_os_system_megadrive_tileset_t tileset;
lh_os_system_megadrive_draw_map_t map_backend;

/* The fills of the list, in the order the machine plays them: the rectangle
   as the state placed it and cut it to the screen, and the colour's index in
   the line of CRAM. */
lh_math_rect_t fill_rects[FILL_CAPACITY];
lh_u32_t fill_colors[FILL_CAPACITY];
volatile lh_usize_t fills_count;
volatile lh_usize_t state_commands;
volatile lh_usize_t commands_refused;

/* The pieces of every cell, in the order of the list: the pieces of the cell
   `cell` are `piece_keys[cell_starts[cell] .. cell_cursors[cell])`. A piece is
   sixteen bits — the colour's index in four bits, then the four insets of the
   part of the cell the fill covers (::piece_key) — so that the lists of the
   whole scene fit the 64 KB the Mega Drive has. */
lh_u16_t piece_keys[PIECE_CAPACITY];
lh_u16_t cell_starts[SCREEN_CELLS + 1U];
lh_u16_t cell_cursors[SCREEN_CELLS];
volatile lh_usize_t pieces_total;
volatile lh_usize_t pieces_hidden;
volatile lh_usize_t pieces_overflow;
volatile lh_usize_t max_pieces_in_cell;

/* The picture of the cell being looked at: one colour index a pixel, row after
   row, and what it turned out to be. */
lh_byte_t cell_picture[CELL_PIXELS];
volatile lh_usize_t cell_pieces;
volatile lh_u32_t cell_colors;
volatile lh_u32_t cell_color;
volatile lh_u32_t cell_key;
volatile lh_bool_t cell_is_solid;
volatile lh_bool_t cell_is_uncovered;

/* The pictures the cells need that are not solid, the key each of them has,
   the tile index each of them has, and how many cells each of them serves. */
lh_byte_t picture_table[PICTURE_CAPACITY][CELL_PIXELS];
volatile lh_u32_t picture_keys[PICTURE_CAPACITY];
volatile lh_u16_t picture_tiles[PICTURE_CAPACITY];
volatile lh_u32_t picture_cells[PICTURE_CAPACITY];
volatile lh_usize_t pictures_count;
volatile lh_usize_t pictures_overflow;

/* The key table: the slot a key probes first, and what it holds. */
lh_u16_t key_slots[KEY_SLOTS];
volatile lh_u32_t key_probes;
volatile lh_u32_t key_confirms;
volatile lh_u32_t key_confirms_wrong;
volatile lh_u32_t max_probes_in_cell;

/* The tile index the first tile this stand builds has. */
volatile lh_u16_t first_tile_index;

/* The cells of the screen. */
volatile lh_usize_t cells_solid;
volatile lh_usize_t cells_mixed;
volatile lh_usize_t cells_uncovered;
volatile lh_usize_t cells_painted;

/* How many cells were solid although they were painted, and how many cells
 * were classified differently from the exact count of their picture's
 * colours (::count_cells_classified_wrong). */
volatile lh_usize_t cells_solid_after_paint;
volatile lh_usize_t cells_classified_wrong;

/* The size of what the stand built. */
volatile lh_usize_t tiles_built;
volatile lh_usize_t tile_bytes;
volatile lh_usize_t map_bytes;
/* How many bytes of the tiles built do not hold what the picture they were
   built from asks for (::count_tile_bytes_wrong). */
volatile lh_usize_t tile_bytes_wrong;

/* The phases of the work, in H units (171 of them in a line of 488 cycles)
   and in the number of deltas added to each. */
volatile lh_u32_t h_units_collect_paint;
volatile lh_u32_t h_units_lookup;
volatile lh_u32_t h_units_build;
volatile lh_u32_t h_units_map_cell;
volatile lh_u32_t deltas_collect_paint;
volatile lh_u32_t deltas_lookup;
volatile lh_u32_t deltas_build;
volatile lh_u32_t deltas_map_cell;
volatile lh_u32_t deltas_refused;

/* The cells whose four phases were all measured, and those that were not. */
volatile lh_u32_t cells_measured;
volatile lh_u32_t cells_refused;

/* The worst cell: its phases together, in H units, how many deltas that is,
   and where it is. */
volatile lh_u32_t worst_cell_units;
volatile lh_u32_t worst_cell_deltas;
volatile lh_u32_t worst_cell_column;
volatile lh_u32_t worst_cell_row;

/* What one read of the HV counter and one addition cost, measured by running
   the same loop with no work in it. */
volatile lh_u32_t harness_units;
volatile lh_u32_t harness_deltas;
volatile lh_u32_t cycles_harness_per_delta;

/* The phases in cycles for the whole scene — every cell collects and paints,
   every cell looks its tile up, every cell writes its map cell, and one build
   serves each tile the scene needs — the cost of one cell of each, the five
   together, the worst cell that was measured, and the average cell. */
volatile lh_u32_t cycles_collect_paint;
volatile lh_u32_t cycles_lookup;
volatile lh_u32_t cycles_build;
volatile lh_u32_t cycles_map_cell;
volatile lh_u32_t cycles_collect_paint_cell;
volatile lh_u32_t cycles_lookup_cell;
volatile lh_u32_t cycles_build_tile;
volatile lh_u32_t cycles_map_cell_cell;
volatile lh_u32_t cycles_exact_work;
volatile lh_u32_t cycles_worst_cell;
volatile lh_u32_t cycles_cell_average;

/* The work measured without the harness, from one reading around the whole
   loop, and the two parts of it that are not a phase of a cell: reading the
   list, and building the piece lists. */
volatile lh_u32_t lines_exact_work_clean;
volatile lh_u32_t cycles_exact_work_clean;
volatile lh_u32_t lines_collect_fills;
volatile lh_u32_t cycles_collect_fills;
volatile lh_u32_t lines_build_pieces;
volatile lh_u32_t cycles_build_pieces;

/* The scene as the map path plays it today. */
volatile lh_u32_t frames_play_today;
volatile lh_u32_t lines_play_today;
volatile lh_u32_t frames_flush_today;
volatile lh_u32_t lines_flush_today;
volatile lh_u32_t frames_frame_today;
volatile lh_u32_t lines_frame_today;

/* The whole frame with exact edges: the machine play and this stand's work,
   then the flush of the tiles and of the map through one upload. */
volatile lh_u32_t frames_play_exact;
volatile lh_u32_t lines_play_exact;
volatile lh_u32_t cycles_play_exact;
volatile lh_u32_t frames_flush_exact;
volatile lh_u32_t lines_flush_exact;
volatile lh_u32_t cycles_flush_exact;
volatile lh_u32_t frames_frame_exact;
volatile lh_u32_t lines_frame_exact;
volatile lh_u32_t cycles_frame_exact;

/* The flush of the map alone and of the tiles alone, each from the first line
   of the active display with the budget untouched. */
volatile lh_u32_t frames_flush_map_alone;
volatile lh_u32_t lines_flush_map_alone;
volatile lh_u32_t frames_flush_tiles_alone;
volatile lh_u32_t lines_flush_tiles_alone;

/* The RAM the work keeps, in bytes: the piece lists and their indexes, the
   key table, the pictures the cells are compared with, the tile buffer, the
   map, and the sum of them. `ram_work_without_pictures` is the same sum
   without the pictures, which an implementation that trusts its key does not
   keep. */
volatile lh_usize_t ram_piece_lists;
volatile lh_usize_t ram_key_table;
volatile lh_usize_t ram_pictures;
volatile lh_usize_t ram_tiles;
volatile lh_usize_t ram_map;
volatile lh_usize_t ram_work;
volatile lh_usize_t ram_work_without_pictures;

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

/* The cards scene, the list bench/megadrive/compare.c records and plays and
   bench/megadrive/fidelity.c counts: the background, then one chunk per card —
   its shadow, the card, the title and the icon. */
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

/* Cycles in @p lines of H40 NTSC. */
lh_u32_t
cycles_of_lines(lh_u32_t lines)
{
    return lines * CYCLES_PER_LINE;
}

/* H counter units between two readings of the HV counter: the lines between
   them, and the place inside the line. The H counter counts in units of two
   pixels, so a line is ::H_UNITS_PER_LINE of them and a unit is
   `488 / 171` cycles. */
lh_u32_t
elapsed_h_units(lh_u16_t hv0, lh_u16_t hv1)
{
    const lh_u32_t p0 = lh_os_system_megadrive_vdp_get_vblank_phase(hv0);
    const lh_u32_t p1 = lh_os_system_megadrive_vdp_get_vblank_phase(hv1);
    return (p1 - p0) * H_UNITS_PER_LINE + lh_bit_and(lh_cast_static(lh_u32_t, hv1), 0xFFU) -
           lh_bit_and(lh_cast_static(lh_u32_t, hv0), 0xFFU);
}

/* Whether the time between two readings of the HV counter may be added: both
   readings are in the active display, where the V counter counts up by one a
   line, and the second is not behind the first by more than
   ::DELTA_MAX_LINES. Inside the vertical blank the V counter repeats six of
   its values, so a delta taken there can read up to six lines short. */
lh_bool_t
is_clean_delta(lh_u16_t hv0, lh_u16_t hv1)
{
    const lh_u32_t p0 = lh_os_system_megadrive_vdp_get_vblank_phase(hv0);
    const lh_u32_t p1 = lh_os_system_megadrive_vdp_get_vblank_phase(hv1);
    if (p0 < LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES)
    {
        return lh_bool_false;
    }
    if (p1 < p0 || (p1 - p0) >= DELTA_MAX_LINES)
    {
        return lh_bool_false;
    }
    return lh_bool_true;
}

/* Add the time between two readings of the HV counter to @p units, and count
   it in @p count, when ::is_clean_delta takes it. Returns whether it was
   added; a delta that is not is counted in `deltas_refused` and dropped, so
   that a figure never holds a reading the guard cannot vouch for. */
lh_bool_t
add_delta(volatile lh_u32_t *units, volatile lh_u32_t *count, lh_u16_t hv0, lh_u16_t hv1)
{
    if (!is_clean_delta(hv0, hv1))
    {
        ++deltas_refused;
        return lh_bool_false;
    }
    *units += elapsed_h_units(hv0, hv1);
    ++*count;
    return lh_bool_true;
}

/* Cycles in @p units of the H counter. The division is done on the quotient
   and the remainder apart, so that a long run of units never overflows a
   32-bit product. */
lh_u32_t
cycles_of_h_units(lh_u32_t units)
{
    return (units / H_UNITS_PER_LINE) * CYCLES_PER_LINE +
           ((units % H_UNITS_PER_LINE) * CYCLES_PER_LINE) / H_UNITS_PER_LINE;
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
   top edge, and how far it stops from its right and bottom edge. An inset is
   below 8 (a fill that starts a whole cell away is not a piece of the cell),
   so three bits hold each of them and the whole piece fits sixteen bits: the
   colour in bits 0..3, left in 4..6, top in 7..9, right in 10..12, bottom in
   13..15. */
lh_u32_t
piece_key(lh_u32_t color, lh_u32_t left, lh_u32_t top, lh_u32_t right, lh_u32_t bottom)
{
    return lh_bit_or(lh_bit_or(lh_bit_or(color, lh_bit_shl(left, 4U)), lh_bit_shl(top, 7U)),
                     lh_bit_or(lh_bit_shl(right, 10U), lh_bit_shl(bottom, 13U)));
}

lh_u32_t
piece_color(lh_u32_t key)
{
    return lh_bit_and(key, 0xFU);
}

lh_u32_t
piece_left(lh_u32_t key)
{
    return lh_bit_and(lh_bit_shr(key, 4U), 0x7U);
}

lh_u32_t
piece_top(lh_u32_t key)
{
    return lh_bit_and(lh_bit_shr(key, 7U), 0x7U);
}

lh_u32_t
piece_right(lh_u32_t key)
{
    return lh_bit_and(lh_bit_shr(key, 10U), 0x7U);
}

lh_u32_t
piece_bottom(lh_u32_t key)
{
    return lh_bit_and(lh_bit_shr(key, 13U), 0x7U);
}

/* Whether the piece @p key covers the whole cell: no inset on any side. A
   cell whose last piece covers it whole shows that piece's colour and nothing
   else, whatever was painted before it. */
lh_bool_t
piece_is_full(lh_u32_t key)
{
    return lh_cast_static(lh_bool_t, lh_bit_and(key, PIECE_INSETS_MASK) == 0U);
}

/* How many pieces of the fills the scene has, counted cell by cell into
   `cell_starts[cell + 1]`: the first walk over the fills, which does nothing
   but reserve the room of every cell's list. */
lh_void
count_pieces(lh_void)
{
    lh_memory_std_set((lh_ptr)cell_starts, 0U, sizeof(cell_starts));
    for (lh_usize_t fill = 0U; fill < fills_count; ++fill)
    {
        const lh_math_rect_t *fill_rect = &fill_rects[fill];
        const lh_u32_t x = lh_cast_static(lh_u32_t, lh_math_rect_get_x(fill_rect));
        const lh_u32_t y = lh_cast_static(lh_u32_t, lh_math_rect_get_y(fill_rect));
        const lh_u32_t far_x = x + lh_cast_static(lh_u32_t, lh_math_rect_get_width(fill_rect));
        const lh_u32_t far_y = y + lh_cast_static(lh_u32_t, lh_math_rect_get_height(fill_rect));
        for (lh_u32_t row = y / CELL_SIZE; row <= (far_y - 1U) / CELL_SIZE; ++row)
        {
            const lh_usize_t base = row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS;
            for (lh_u32_t column = x / CELL_SIZE; column <= (far_x - 1U) / CELL_SIZE; ++column)
            {
                ++cell_starts[base + column + 1U];
            }
        }
    }
}

/* Turn the counts ::count_pieces left into where every cell's list starts, and
   set every cursor there: `cell_starts[cell]` is the first piece of the cell,
   and `cell_starts[SCREEN_CELLS]` the number of pieces the scene has. */
lh_void
sum_piece_starts(lh_void)
{
    for (lh_usize_t cell = 0U; cell < SCREEN_CELLS; ++cell)
    {
        cell_starts[cell + 1U] =
            lh_cast_static(lh_u16_t, cell_starts[cell + 1U] + cell_starts[cell]);
    }
    lh_memory_std_copy((lh_ptr)cell_cursors, (const lh_ptr)cell_starts, sizeof(cell_cursors));
}

/* The pieces of every cell, in the order of the list: the second walk over the
   fills, which writes a piece into the room ::count_pieces reserved. The
   insets of a piece are worked out once a fill-row and once a fill-column, not
   once a cell: a row of cells inside the fill has no top or bottom inset, and
   a column inside it no left or right inset.

   A piece that covers the whole cell hides every piece before it — nothing
   painted earlier can show through it — so it starts the cell's list again and
   `pieces_hidden` counts what that dropped. The lists are therefore the
   shortest the scene allows, and a cell whose last piece covers it whole holds
   that piece alone.

   Nothing is written when the scene's pieces do not fit ::PIECE_CAPACITY; the
   count that does not fit is reported in `pieces_overflow`. */
lh_void
append_pieces(lh_void)
{
    lh_u32_t total = 0U;
    lh_u32_t hidden = 0U;
    for (lh_usize_t fill = 0U; fill < fills_count; ++fill)
    {
        const lh_math_rect_t *fill_rect = &fill_rects[fill];
        const lh_u32_t x = lh_cast_static(lh_u32_t, lh_math_rect_get_x(fill_rect));
        const lh_u32_t y = lh_cast_static(lh_u32_t, lh_math_rect_get_y(fill_rect));
        const lh_u32_t far_x = x + lh_cast_static(lh_u32_t, lh_math_rect_get_width(fill_rect));
        const lh_u32_t far_y = y + lh_cast_static(lh_u32_t, lh_math_rect_get_height(fill_rect));
        const lh_u32_t color = fill_colors[fill];
        for (lh_u32_t row = y / CELL_SIZE; row <= (far_y - 1U) / CELL_SIZE; ++row)
        {
            const lh_u32_t cell_y = row * CELL_SIZE;
            const lh_u32_t top = lh_math_max(y, cell_y) - cell_y;
            const lh_u32_t bottom = (cell_y + CELL_SIZE) - lh_math_min(far_y, cell_y + CELL_SIZE);
            const lh_u32_t row_bits = lh_bit_or(lh_bit_shl(top, 7U), lh_bit_shl(bottom, 13U));
            const lh_usize_t base = row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS;
            for (lh_u32_t column = x / CELL_SIZE; column <= (far_x - 1U) / CELL_SIZE; ++column)
            {
                const lh_u32_t cell_x = column * CELL_SIZE;
                const lh_u32_t left = lh_math_max(x, cell_x) - cell_x;
                const lh_u32_t right =
                    (cell_x + CELL_SIZE) - lh_math_min(far_x, cell_x + CELL_SIZE);
                const lh_u32_t key =
                    lh_bit_or(lh_bit_or(color, row_bits),
                              lh_bit_or(lh_bit_shl(left, 4U), lh_bit_shl(right, 10U)));
                const lh_usize_t cell = base + column;
                if (piece_is_full(key))
                {
                    hidden += cell_cursors[cell] - cell_starts[cell];
                    cell_cursors[cell] = cell_starts[cell];
                }
                piece_keys[cell_cursors[cell]++] = lh_cast_static(lh_u16_t, key);
                ++total;
            }
        }
    }

    pieces_total = total;
    pieces_hidden = hidden;
}

/* The piece lists of the whole scene: the fills walked twice, once to count
   what every cell gets and once to write it, instead of once a cell. This is
   the work an exact play does before it looks at a cell, and it is measured
   with one reading around it. */
lh_void
build_cell_pieces(lh_void)
{
    count_pieces();
    sum_piece_starts();
    pieces_overflow = 0U;
    if (cell_starts[SCREEN_CELLS] > PIECE_CAPACITY)
    {
        pieces_overflow = cell_starts[SCREEN_CELLS] - PIECE_CAPACITY;
        return;
    }
    append_pieces();
}

/* Paint the picture of a cell from its pieces, the first at @p first and the
   last before @p last, in their order: the last fill that covers a pixel wins,
   as it does on the screen. The four insets of a piece are read once, outside
   the loops, and a piece that spans the whole width of the cell is one call of
   the memory kernel for all its rows; only a piece with a left or right inset
   is painted row by row.

   The picture is cleared first unless the cell's first piece covers it whole —
   a piece that covers the whole cell is always first, because it starts the
   cell's list again (::append_pieces). */
lh_void
paint_cell(lh_usize_t first, lh_usize_t last)
{
    lh_byte_t *picture = cell_picture;
    if (!piece_is_full(piece_keys[first]))
    {
        lh_memory_std_set(picture, lh_cast_static(lh_byte_t, PICTURE_NONE), CELL_PIXELS);
    }

    for (lh_usize_t at = first; at < last; ++at)
    {
        const lh_u32_t key = piece_keys[at];
        const lh_u32_t left = piece_left(key);
        const lh_u32_t right = piece_right(key);
        const lh_u32_t top = piece_top(key);
        const lh_u32_t bottom = piece_bottom(key);
        const lh_byte_t color = lh_cast_static(lh_byte_t, piece_color(key));
        const lh_u32_t rows = CELL_SIZE - top - bottom;
        const lh_u32_t width = CELL_SIZE - left - right;
        if (left == 0U && right == 0U)
        {
            lh_memory_std_set(picture + top * CELL_SIZE, color, rows * CELL_SIZE);
            continue;
        }
        for (lh_u32_t y = top; y < top + rows; ++y)
        {
            lh_memory_std_set(picture + y * CELL_SIZE + left, color, width);
        }
    }
}

/* The key of the cell whose pieces run from @p first to before @p last: the
   pieces folded onto each other, each one rotated further than the one before
   it, so that the same pieces in the same order give the same key and a
   different list is unlikely to give it too. The key is built from the pieces
   and not from the 64 pixels of the picture — a cell whose picture is already
   built under another key would then get a tile of its own, which the count of
   tiles shows (it comes out at the 76 exact.c builds for this scene). */
lh_u32_t
cell_piece_key(lh_usize_t first, lh_usize_t last)
{
    lh_u32_t key = 0U;
    for (lh_usize_t at = first; at < last; ++at)
    {
        key = lh_bit_xor(lh_bit_rotate_left_u32(key, 5U), piece_keys[at]);
    }
    return key;
}

/* What the painted picture is: how many colours it holds, the one colour when
   it holds exactly one, and whether any pixel of it is covered by no fill at
   all — a cell nothing touches is not a picture the list asks for, it is what
   the cell held before. The answers stay in `cell_colors`, `cell_color`,
   `cell_is_solid` and `cell_is_uncovered`. The play of a cell never needs
   this: ::collect_and_paint decides a solid cell from its last piece and takes
   every other cell as one that needs a picture. It is here for
   ::count_cells_classified_wrong, which checks that decision. */
lh_void
classify_picture(lh_void)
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
    lh_u32_t only = 0U;
    for (lh_u32_t color = 0U; color < LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS; ++color)
    {
        if (!lh_bit_disjoint(seen, lh_bit_mask(color)))
        {
            only = color;
            ++colors;
        }
    }

    cell_colors = lh_cast_static(lh_u32_t, colors);
    cell_color = only;
    cell_is_solid = lh_cast_static(lh_bool_t, colors == 1U);
    cell_is_uncovered = lh_cast_static(lh_bool_t, bare == CELL_PIXELS);
}

/* Phase 1: the pieces of the cell at (@p column, @p row) — read from the lists
   the fills were walked into — the picture painted from them when the cell is
   not solid, and the cell's key.

   A cell whose last piece covers the whole cell shows that piece's colour and
   nothing else, so it is solid with that colour and no picture is painted: no
   clear, no pieces painted, no colours counted. A cell no fill touches holds
   what it held before. Every other cell is painted and gets a key. */
lh_void
collect_and_paint(lh_usize_t column, lh_usize_t row)
{
    const lh_usize_t cell = row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS + column;
    const lh_usize_t first = cell_starts[cell];
    const lh_usize_t last = cell_cursors[cell];
    cell_pieces = last - first;
    if (cell_pieces > max_pieces_in_cell)
    {
        max_pieces_in_cell = cell_pieces;
    }

    cell_key = 0U;
    cell_color = 0U;
    if (cell_pieces == 0U)
    {
        cell_is_solid = lh_bool_false;
        cell_is_uncovered = lh_bool_true;
        return;
    }

    const lh_u32_t last_key = piece_keys[last - 1U];
    cell_is_uncovered = lh_bool_false;
    if (piece_is_full(last_key))
    {
        cell_is_solid = lh_bool_true;
        cell_color = piece_color(last_key);
        return;
    }

    cell_is_solid = lh_bool_false;
    ++cells_painted;
    paint_cell(first, last);
    cell_key = cell_piece_key(first, last);
}

/* The slot a key probes first in the key table. The key of a cell is folded
   from sixteen-bit piece keys, so its high half says as much as its low half;
   both halves go into the slot, or every cell whose pieces differ only above
   the eighth bit would walk the same chain. */
lh_usize_t
key_slot(lh_u32_t key)
{
    return lh_bit_and(lh_bit_xor(key, lh_bit_shr(key, 8U)), KEY_SLOT_MASK);
}

/* Phase 2: the tile the painted cell names. A picture of one colour names the
   tileset's solid tile of that colour, as the map backend does today, and
   nothing is searched. Any other picture is looked up by its key in the table
   of the pictures already built: the slots from the key's own slot are walked
   until one is empty, a slot whose picture has the same key is confirmed with
   the memory kernel over the 64 pixels, and a picture that is not there gets
   ::TILE_NONE. `key_probes` counts the slots walked, `key_confirms` the
   compares made and `key_confirms_wrong` the keys that matched a picture
   that was not the same. */
lh_u16_t
lookup_cell_tile(lh_void)
{
    if (cell_is_uncovered)
    {
        return TILE_NONE;
    }

    if (cell_is_solid)
    {
        return lh_os_system_megadrive_tileset_get_tile_index(&tileset,
                                                             lh_cast_static(lh_u8_t, cell_color));
    }

    lh_u32_t probes = 0U;
    lh_usize_t slot = key_slot(cell_key);
    while (key_slots[slot] != 0U && probes < KEY_SLOTS)
    {
        ++probes;
        const lh_usize_t at = lh_cast_static(lh_usize_t, key_slots[slot]) - 1U;
        if (picture_keys[at] == cell_key)
        {
            ++key_confirms;
            if (lh_ptr_is_null(lh_memory_std_compare(picture_table[at], cell_picture, CELL_PIXELS)))
            {
                key_probes += probes;
                if (probes > max_probes_in_cell)
                {
                    max_probes_in_cell = probes;
                }
                return picture_tiles[at];
            }
            ++key_confirms_wrong;
        }
        slot = lh_bit_and(slot + 1U, KEY_SLOT_MASK);
    }

    key_probes += probes;
    if (probes > max_probes_in_cell)
    {
        max_probes_in_cell = probes;
    }
    return TILE_NONE;
}

/* Write the 8 x 8 picture @p picture into the 32 bytes at @p tile in the
 * format the VDP reads: 8 rows of 4 bytes, each byte two pixels of 4 bits, the
 * left pixel in the high nibble.
 */
lh_void
pack_tile(const lh_byte_t *picture, lh_byte_t *tile)
{
    for (lh_u32_t row = 0U; row < CELL_SIZE; ++row)
    {
        for (lh_u32_t pair = 0U; pair < CELL_SIZE / 2U; ++pair)
        {
            const lh_u32_t pixel = row * CELL_SIZE + pair * 2U;
            tile[row * (CELL_SIZE / 2U) + pair] = lh_cast_static(
                lh_byte_t, lh_bit_or(lh_bit_shl(picture[pixel], 4U), picture[pixel + 1U]));
        }
    }
}

/* Phase 3: build a tile for the painted picture — the picture is kept in the
   table the look-up confirms against, is written into the stand's tile buffer
   in the VDP's packed format, and its key goes into the key table at the first
   empty slot from the key's own slot. Returns the tile index the cell names; a
   picture that does not fit the stand's room is counted in
   `pictures_overflow` and gets ::TILE_NONE. */
lh_u16_t
build_cell_tile(lh_void)
{
    if (pictures_count >= PICTURE_CAPACITY)
    {
        ++pictures_overflow;
        return TILE_NONE;
    }

    const lh_usize_t at = pictures_count;
    lh_memory_std_copy(picture_table[at], cell_picture, CELL_PIXELS);
    pack_tile(cell_picture, ((lh_byte_t *)tile_buffer) + at * CELL_PACKED_SIZE);
    picture_keys[at] = cell_key;

    lh_usize_t slot = key_slot(cell_key);
    while (key_slots[slot] != 0U)
    {
        slot = lh_bit_and(slot + 1U, KEY_SLOT_MASK);
    }
    key_slots[slot] = lh_cast_static(lh_u16_t, at + 1U);

    const lh_u16_t tile = lh_cast_static(lh_u16_t, first_tile_index + at);
    picture_tiles[at] = tile;
    picture_cells[at] = 0U;
    pictures_count = at + 1U;
    tiles_built = at + 1U;
    tile_bytes = tiles_built * CELL_PACKED_SIZE;
    return tile;
}

/* Phase 4: the cell of the plane's map names @p tile. */
lh_void
write_cell_tile(lh_usize_t column, lh_usize_t row, lh_u16_t tile)
{
    lh_os_system_megadrive_draw_map_set_cell(
        lh_os_system_megadrive_draw_map_get_cells_mut(&map_backend),
        row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS + column, tile);
}

/* Count what the cell at (@p column, @p row) turned out to be. */
lh_void
count_cell(lh_void)
{
    if (cell_is_uncovered)
    {
        ++cells_uncovered;
        return;
    }
    if (cell_is_solid)
    {
        ++cells_solid;
        return;
    }
    ++cells_mixed;
}

/* One cell of the exact play, the four phases in order, with nothing measured
   around them. */
lh_void
play_cell(lh_usize_t column, lh_usize_t row)
{
    collect_and_paint(column, row);
    count_cell();
    lh_u16_t tile = lookup_cell_tile();
    if (tile == TILE_NONE && !cell_is_uncovered)
    {
        tile = build_cell_tile();
    }
    if (tile != TILE_NONE)
    {
        write_cell_tile(column, row, tile);
        if (!cell_is_solid)
        {
            ++picture_cells[tile - first_tile_index];
        }
    }
}

/* Every cell of the screen, the way a frame plays it: the piece lists of the
   scene first, then row after row, cell after cell. */
lh_void
play_exact_scene(lh_void)
{
    build_cell_pieces();
    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            play_cell(column, row);
        }
    }
}

/* The same loop as ::play_exact_scene, with the HV counter read around each
   of the four phases and the elapsed time added to that phase's figure. The
   piece lists are built before the loop and measured apart
   (`lines_build_pieces`), because they are the scene's work and not a cell's.
   The phase that builds a tile is only added for the cells that really built
   one. A cell whose four phases were all taken is counted in `cells_measured`
   and its total is compared with the worst cell so far; a cell that lost a
   phase to the guard is counted in `cells_refused` and takes no part in the
   worst cell. */
lh_void
measure_exact_scene(lh_void)
{
    build_cell_pieces();
    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
            collect_and_paint(column, row);
            count_cell();
            const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
            lh_u16_t tile = lookup_cell_tile();
            const lh_u16_t hv2 = lh_os_system_megadrive_vdp_get_hv_counter();
            const lh_bool_t builds =
                lh_cast_static(lh_bool_t, tile == TILE_NONE && !cell_is_uncovered);
            if (builds)
            {
                tile = build_cell_tile();
            }
            const lh_u16_t hv3 = lh_os_system_megadrive_vdp_get_hv_counter();
            if (tile != TILE_NONE)
            {
                write_cell_tile(column, row, tile);
                if (!cell_is_solid)
                {
                    ++picture_cells[tile - first_tile_index];
                }
            }
            const lh_u16_t hv4 = lh_os_system_megadrive_vdp_get_hv_counter();

            const lh_bool_t took1 =
                add_delta(&h_units_collect_paint, &deltas_collect_paint, hv0, hv1);
            const lh_bool_t took2 = add_delta(&h_units_lookup, &deltas_lookup, hv1, hv2);
            lh_bool_t took3 = lh_bool_true;
            if (builds)
            {
                took3 = add_delta(&h_units_build, &deltas_build, hv2, hv3);
            }
            const lh_bool_t took4 = add_delta(&h_units_map_cell, &deltas_map_cell, hv3, hv4);

            if (!took1 || !took2 || !took3 || !took4)
            {
                ++cells_refused;
                continue;
            }

            ++cells_measured;
            const lh_u32_t units = elapsed_h_units(hv0, hv1) + elapsed_h_units(hv1, hv2) +
                                   (builds ? elapsed_h_units(hv2, hv3) : 0U) +
                                   elapsed_h_units(hv3, hv4);
            const lh_u32_t deltas = builds ? 4U : 3U;
            if (units > worst_cell_units)
            {
                worst_cell_units = units;
                worst_cell_deltas = deltas;
                worst_cell_column = lh_cast_static(lh_u32_t, column);
                worst_cell_row = lh_cast_static(lh_u32_t, row);
            }
        }
    }
}

/* The harness of ::measure_exact_scene and nothing else: the same loop over
   the same cells, the same five reads of the HV counter and the same four
   additions, and no work at all. What one read-and-add costs is what the phase
   figures have to give back. */
lh_void
measure_harness(lh_void)
{
    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
            const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
            const lh_u16_t hv2 = lh_os_system_megadrive_vdp_get_hv_counter();
            const lh_u16_t hv3 = lh_os_system_megadrive_vdp_get_hv_counter();
            const lh_u16_t hv4 = lh_os_system_megadrive_vdp_get_hv_counter();
            (lh_void) add_delta(&harness_units, &harness_deltas, hv0, hv1);
            (lh_void) add_delta(&harness_units, &harness_deltas, hv1, hv2);
            (lh_void) add_delta(&harness_units, &harness_deltas, hv2, hv3);
            (lh_void) add_delta(&harness_units, &harness_deltas, hv3, hv4);
        }
    }
}

/* The cycles of @p units with the harness taken off: @p deltas reads and
   additions at @p harness_units each. A figure that does not exceed its own
   harness is reported as zero rather than as a wrapped unsigned number. */
lh_u32_t
cycles_without_harness(lh_u32_t units, lh_u32_t deltas, lh_u32_t harness_units_per_delta)
{
    const lh_u32_t overhead = deltas * harness_units_per_delta;
    if (units <= overhead)
    {
        return 0U;
    }
    return cycles_of_h_units(units - overhead);
}

/* What one of @p count equal things costs when together they take @p cycles;
   nothing when there was none. */
lh_u32_t
cycles_per(lh_u32_t cycles, lh_u32_t count)
{
    if (count == 0U)
    {
        return 0U;
    }
    return cycles / count;
}

/* Whether the tiles this stand built hold what the pictures they were built
   from ask for. Every byte of every tile is worked out again from the picture
   in the table — the high nibble the left pixel, the low nibble the right one,
   and a byte whose two pixels are the same the engine's own pair of that
   colour (::lh_os_system_megadrive_tiles_get_pair) — and compared with what
   ::pack_tile wrote. Returns how many bytes are not the same. */
lh_usize_t
count_tile_bytes_wrong(lh_void)
{
    lh_usize_t wrong = 0U;
    for (lh_usize_t at = 0U; at < pictures_count; ++at)
    {
        const lh_byte_t *tile = ((const lh_byte_t *)tile_buffer) + at * CELL_PACKED_SIZE;
        for (lh_u32_t row = 0U; row < CELL_SIZE; ++row)
        {
            for (lh_u32_t pair = 0U; pair < CELL_SIZE / 2U; ++pair)
            {
                const lh_u32_t pixel = row * CELL_SIZE + pair * 2U;
                const lh_byte_t left = picture_table[at][pixel];
                const lh_byte_t right = picture_table[at][pixel + 1U];
                const lh_byte_t wanted =
                    (left == right)
                        ? lh_os_system_megadrive_tiles_get_pair(left)
                        : lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_shl(left, 4U), right));
                if (tile[row * (CELL_SIZE / 2U) + pair] != wanted)
                {
                    ++wrong;
                }
            }
        }
    }
    return wrong;
}

/* Check the decision ::collect_and_paint makes without a picture, cell by cell:
   every cell that has a piece is painted from its pieces, whatever the play
   decided, the picture is counted the way bench/megadrive/exact.c counts it,
   and the answer is compared with the rule the play uses — the cell is solid
   when its last piece covers it whole. `cells_solid_after_paint` counts the
   cells the play painted that turn out to hold one colour (a solid one would
   have named the tileset's tile instead of a picture), and
   `cells_classified_wrong` counts the cells whose two answers differ at all.
   Both are zero when the shortcut is exact for the scene.

   This reads only RAM and runs after every measurement. */
lh_void
count_cells_classified_wrong(lh_void)
{
    cells_solid_after_paint = 0U;
    cells_classified_wrong = 0U;
    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            const lh_usize_t cell = row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS + column;
            const lh_usize_t first = cell_starts[cell];
            const lh_usize_t last = cell_cursors[cell];
            if (last == first)
            {
                continue;
            }

            const lh_bool_t played_solid = piece_is_full(piece_keys[last - 1U]);
            paint_cell(first, last);
            classify_picture();
            if (cell_is_solid && !played_solid)
            {
                ++cells_solid_after_paint;
            }
            if (cell_is_solid != played_solid || cell_is_uncovered)
            {
                ++cells_classified_wrong;
            }
        }
    }
}

/* Send the tiles this stand built and the plane's map to VRAM through one
   upload, so that both share the budget of a blank: the tiles first, so that
   the map never names a tile VRAM does not hold yet. */
lh_void
flush_tiles_and_map(lh_void)
{
    lh_os_system_megadrive_upload_t upload;
    lh_os_system_megadrive_upload_init(&upload, DMA_BUDGET);
    lh_os_system_megadrive_upload_send(&upload, (const lh_byte_t *)tile_buffer, EXACT_TILES_ADDRESS,
                                       tile_bytes);
    lh_os_system_megadrive_upload_send(
        &upload, lh_os_system_megadrive_draw_map_get_cells(&map_backend), PLANE_ADDRESS,
        lh_os_system_megadrive_draw_map_get_flush_bytes(&map_backend));
}

/* Send only the tiles this stand built, with a budget of its own. */
lh_void
flush_tiles(lh_void)
{
    lh_os_system_megadrive_upload_t upload;
    lh_os_system_megadrive_upload_init(&upload, DMA_BUDGET);
    lh_os_system_megadrive_upload_send(&upload, (const lh_byte_t *)tile_buffer, EXACT_TILES_ADDRESS,
                                       tile_bytes);
}

/* Forget what a pass built, so that the next one starts from nothing and does
   the same work again. */
lh_void
reset_tables(lh_void)
{
    pictures_count = 0U;
    tiles_built = 0U;
    tile_bytes = 0U;
    pieces_overflow = 0U;
    pictures_overflow = 0U;
    max_pieces_in_cell = 0U;
    key_probes = 0U;
    key_confirms = 0U;
    key_confirms_wrong = 0U;
    max_probes_in_cell = 0U;
    cells_solid = 0U;
    cells_mixed = 0U;
    cells_uncovered = 0U;
    cells_painted = 0U;
    h_units_collect_paint = 0U;
    h_units_lookup = 0U;
    h_units_build = 0U;
    h_units_map_cell = 0U;
    deltas_collect_paint = 0U;
    deltas_lookup = 0U;
    deltas_build = 0U;
    deltas_map_cell = 0U;
    deltas_refused = 0U;
    cells_measured = 0U;
    cells_refused = 0U;
    worst_cell_units = 0U;
    worst_cell_deltas = 0U;
    worst_cell_column = 0U;
    worst_cell_row = 0U;
    lh_memory_std_set((lh_ptr)picture_table, 0U, sizeof(picture_table));
    lh_memory_std_set((lh_ptr)tile_buffer, 0U, sizeof(tile_buffer));
    lh_memory_std_set((lh_ptr)key_slots, 0U, sizeof(key_slots));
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
    lh_os_system_megadrive_tileset_init(&tileset, (lh_byte_t *)solid_tiles,
                                        LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE, TILESET_ADDRESS,
                                        DMA_BUDGET);
    lh_os_system_megadrive_tileset_build(&tileset);
    lh_os_system_megadrive_tileset_send(&tileset);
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

    /* The tile index the first tile this stand builds has: the VRAM address of
       the tiles, in tiles. */
    first_tile_index = lh_cast_static(lh_u16_t, EXACT_TILES_ADDRESS / CELL_PACKED_SIZE);
    map_bytes = lh_os_system_megadrive_draw_map_get_flush_bytes(&map_backend);

    /* The RAM the work keeps, against the 64 KB the Mega Drive has. */
    ram_piece_lists = sizeof(piece_keys) + sizeof(cell_starts) + sizeof(cell_cursors);
    ram_key_table = sizeof(key_slots) + sizeof(picture_keys);
    ram_pictures = sizeof(picture_table);
    ram_tiles = sizeof(tile_buffer);
    ram_map = sizeof(map_cells);
    ram_work = ram_piece_lists + ram_key_table + ram_pictures + ram_tiles + ram_map;
    ram_work_without_pictures = ram_work - ram_pictures;

    /* The cards scene, recorded once: the list the machine plays is the list
       the stand counts. */
    record_cards(&list);
    const lh_byte_t *data = lh_array_get_begin(&list);
    const lh_usize_t size = lh_array_get_size(&list);

    /* The last line of a blank at which the flush of the whole plane still
       goes at once. */
    const lh_u32_t latest_phase = lh_os_system_megadrive_upload_get_latest_phase(
        lh_os_system_megadrive_draw_map_get_upload(&map_backend),
        lh_os_system_megadrive_draw_map_get_flush_bytes(&map_backend));

    /* 1. The scene as the map path plays it today: the play does not fit in a
       frame, so it starts at the first line of the active display and its
       flush waits for the blank after it. */
    wait_beam_line(play_start_line(SCENE_PLAY_LINES, latest_phase));
    lh_u32_t f0 = lh_os_system_megadrive_frame_get_count();
    lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_draw_machine_play(&machine, data, size, &screen);
    lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_u32_t f1 = lh_os_system_megadrive_frame_get_count();
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    lh_u16_t hv2 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_u32_t f2 = lh_os_system_megadrive_frame_get_count();
    frames_play_today = f1 - f0;
    lines_play_today = elapsed_scanlines(f0, hv0, f1, hv1);
    frames_flush_today = f2 - f1;
    lines_flush_today = elapsed_scanlines(f1, hv1, f2, hv2);
    frames_frame_today = f2 - f0;
    lines_frame_today = elapsed_scanlines(f0, hv0, f2, hv2);

    /* 2. Reading the stored list and placing and cutting its fills: what an
       exact-edge play needs before it can look at a cell at all. */
    wait_beam_line(0U);
    f0 = lh_os_system_megadrive_frame_get_count();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    collect_fills(data, size, &screen, &palette);
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    lines_collect_fills = elapsed_scanlines(f0, hv0, f1, hv1);
    cycles_collect_fills = cycles_of_lines(lines_collect_fills);

    /* 3. The work of an exact play for the whole scene, with nothing measured
       around it: one reading before the loop and one after it. This is the
       cross-check of the sum of the phases. */
    reset_tables();
    wait_beam_line(0U);
    f0 = lh_os_system_megadrive_frame_get_count();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    play_exact_scene();
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    lines_exact_work_clean = elapsed_scanlines(f0, hv0, f1, hv1);
    cycles_exact_work_clean = cycles_of_lines(lines_exact_work_clean);

    /* 4. The piece lists of the scene alone: the part of the work that is not
       a phase of a cell, measured with one reading around it. */
    reset_tables();
    wait_beam_line(0U);
    f0 = lh_os_system_megadrive_frame_get_count();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    build_cell_pieces();
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    lines_build_pieces = elapsed_scanlines(f0, hv0, f1, hv1);
    cycles_build_pieces = cycles_of_lines(lines_build_pieces);

    /* 5. The whole frame with exact edges: the machine play as today plus this
       stand's work, then the flush of the tiles and of the map through one
       upload. The play does not fit in a frame, so it starts at the first line
       of the active display and its flush waits for the blank after it. */
    reset_tables();
    wait_beam_line(play_start_line(SCENE_PLAY_LINES, latest_phase));
    f0 = lh_os_system_megadrive_frame_get_count();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_draw_machine_play(&machine, data, size, &screen);
    collect_fills(data, size, &screen, &palette);
    play_exact_scene();
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    flush_tiles_and_map();
    hv2 = lh_os_system_megadrive_vdp_get_hv_counter();
    f2 = lh_os_system_megadrive_frame_get_count();
    frames_play_exact = f1 - f0;
    lines_play_exact = elapsed_scanlines(f0, hv0, f1, hv1);
    cycles_play_exact = cycles_of_lines(lines_play_exact);
    frames_flush_exact = f2 - f1;
    lines_flush_exact = elapsed_scanlines(f1, hv1, f2, hv2);
    cycles_flush_exact = cycles_of_lines(lines_flush_exact);
    frames_frame_exact = f2 - f0;
    lines_frame_exact = elapsed_scanlines(f0, hv0, f2, hv2);
    cycles_frame_exact = cycles_of_lines(lines_frame_exact);

    /* 6. What each half of that flush costs on its own, each from the first
       line of the active display with the budget untouched. */
    wait_beam_line(0U);
    f0 = lh_os_system_megadrive_frame_get_count();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    frames_flush_map_alone = f1 - f0;
    lines_flush_map_alone = elapsed_scanlines(f0, hv0, f1, hv1);

    wait_beam_line(0U);
    f0 = lh_os_system_megadrive_frame_get_count();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    flush_tiles();
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    frames_flush_tiles_alone = f1 - f0;
    lines_flush_tiles_alone = elapsed_scanlines(f0, hv0, f1, hv1);

    /* 7. The same work once more, phase by phase, and the harness around it.
       This is the last pass of the stand, so that the figures it leaves in RAM
       are the ones a debugger reads.

       The guard keeps a different share of each phase — a phase that takes
       many lines is the one that is refused when it runs into the vertical
       blank — so a phase figure is turned into what one cell of it costs, and
       from there into what the whole scene pays: every cell collects and
       paints, every cell looks its tile up, every cell writes its map cell,
       and one build serves each tile the scene needs. The piece lists are
       added whole, from the reading of step 4. */
    reset_tables();
    measure_exact_scene();
    measure_harness();
    const lh_u32_t harness_per_delta =
        (harness_deltas == 0U) ? 0U : (harness_units / harness_deltas);
    cycles_harness_per_delta = cycles_of_h_units(harness_per_delta);
    cycles_collect_paint_cell = cycles_per(
        cycles_without_harness(h_units_collect_paint, deltas_collect_paint, harness_per_delta),
        deltas_collect_paint);
    cycles_lookup_cell = cycles_per(
        cycles_without_harness(h_units_lookup, deltas_lookup, harness_per_delta), deltas_lookup);
    cycles_build_tile = cycles_per(
        cycles_without_harness(h_units_build, deltas_build, harness_per_delta), deltas_build);
    cycles_map_cell_cell =
        cycles_per(cycles_without_harness(h_units_map_cell, deltas_map_cell, harness_per_delta),
                   deltas_map_cell);
    cycles_collect_paint = cycles_collect_paint_cell * LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES;
    cycles_lookup = cycles_lookup_cell * LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES;
    cycles_build = cycles_build_tile * tiles_built;
    cycles_map_cell = cycles_map_cell_cell * LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES;
    cycles_exact_work =
        cycles_collect_paint + cycles_lookup + cycles_build + cycles_map_cell + cycles_build_pieces;
    cycles_worst_cell =
        cycles_without_harness(worst_cell_units, worst_cell_deltas, harness_per_delta);
    cycles_cell_average = cycles_exact_work / LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES;

    /* 8. What the tiles hold, worked out again from the pictures they were
       built from, and what the cells hold, worked out again from their
       pieces. Both read only RAM and run after every measurement. */
    tile_bytes_wrong = count_tile_bytes_wrong();
    count_cells_classified_wrong();

    /* Back in crt0.s, which stops at _halt: a debugger breaks there. */
    return 0;
}
