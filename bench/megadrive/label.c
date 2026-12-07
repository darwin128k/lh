/**
 * @file label.c
 * @brief One changed label through the whole map path, measured phase by
 *        phase: machine -> converter -> map backend -> flush.
 *
 * docs/design/megadrive.md, slice S3b: the play writes only RAM — nothing
 * touches VRAM before the flush — so a play may start in the active display
 * and end inside a blank, and the flush then runs in that blank instead of
 * waiting for the next one. A frame is quantized by the vertical blank, so
 * this stand reports scanlines as well as frames, the way bench/megadrive/
 * blend.c does: the frame counter and the HV counter around each phase, a
 * scanline being 488 cycles of H40 NTSC.
 *
 * The scene is bench/megadrive/compare.c's: the cards scene on the 8-pixel
 * grid, then card 5's title changed — the phase compare.c calls the label. The
 * grid scene is played the way compare.c plays it and reported as a control:
 * a stand that reproduces compare.c's frames for it measures the same path.
 *
 * The label play is measured twice, one inside the other:
 *
 * - `frames_label_play` / `lines_label_play`: the machine plays the list over
 *   the label's region into the map backend, through the palette converter —
 *   the frame enters the backend directly (docs/design/megadrive.md, Q2);
 * - `frames_label_flush` / `lines_label_flush`: the map goes to VRAM — the
 *   whole plane, 4096 bytes — including any wait for a vertical blank;
 * - `frames_label_map` / `lines_label_map`: the two together.
 *
 * Three flushes are measured on their own as well, each with the upload's
 * budget untouched. The first two are called two lines into a blank, from a
 * settled counter read, and differ only in what reads the status port and the
 * budget between that read and the flush: nothing (`frames_flush_after_wait`),
 * or one read of each (`frames_flush_after_read`). The upload asks the HV
 * counter whether the beam is in a blank, and no read of the status port
 * changes that answer, so the two together are a control: they say that
 * reading the status port — which on hardware clears the latched
 * vertical-interrupt flag — costs a flush nothing. The third is called from
 * the first line of the active display and waits for the next blank
 * (`frames_flush_wait`). `vblank_after_wait` and `upload_used_before_flush`
 * say what the second of the three found: whether the beam was still in the
 * blank two lines into it, and what the budget had used.
 *
 * Every counter read that follows a wait for a blank start is taken two lines
 * into the blank (`lh_os_system_megadrive_frame_get_count` needs the level-6
 * interrupt to have run): the interrupt is only raised by the start of a
 * blank, so a count read in its first cycles is one frame behind the beam and
 * every figure taken from it is a frame too long. A play measured here starts
 * in the active display, where the counter is not behind the beam at all.
 *
 * Nothing here changes the map path: the stand only reads the frame counter
 * and the HV counter between the calls the path already makes, and each read
 * costs a handful of cycles. The one state it sets is the upload's budget,
 * untouched again before each of the three flush measurements, so that each of
 * them starts from the same room in a blank; the plays below run with the
 * budget as the path leaves it. The picture is not checked here — compare.c
 * checks the cells against its frozen tables. This stand reports
 * `cells_changed_label`, how many of the screen's cells the label play left
 * different from what was there before it, `label_start_line` (the line of
 * the frame the play was started at) and `flush_start_phase` (the line of the
 * blank the flush was called at).
 *
 * The results stay in RAM for a debugger (label.gdb stops at `_halt`;
 * `volatile`, so link-time optimization keeps what only a debugger reads).
 */

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/converter/backend.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/palette.h>
#include <lh/core/memory/heap.h>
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

/* The scene on the 8-pixel grid, as compare.c plays it: every rectangle on a
   cell line, so the backend draws it exactly. */
#define GRID_CARD_WIDTH 64
#define GRID_CARD_HEIGHT 56
#define GRID_TITLE_HEIGHT 8
#define ICON_SIZE 16

/* Lines the label play takes, measured in this stand: the machine reads the
   list and draws the label's cells — 57 lines from one start line, 58 from
   another (the two readings of the HV counter fall at different places in a
   line).

   The play starts so that it ends before the blank its flush runs in:
   `lh_os_system_megadrive_upload_get_latest_phase` gives the last blank line at
   which the flush still goes at once, and the play starts that many lines
   before it. Fifteen lines are added to the measurement, and both ends of that
   slack are load-bearing:

   - a play that ends late costs a frame: the flush is then called too deep in
     the blank to fit in the lines it has left, and waits for the next one;
   - a play that ends in the blank's first lines cannot be measured, because the
     frame counter lags the beam until the blank has run
     `LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE` lines; and a flush called in
     the V counter's repeat reads up to six lines late, so it can be refused
     although it would have fitted.

   A play that ends a line or two before the blank meets both: the flush is
   called just before the blank starts, waits for it, and runs at its first
   line. No frame is lost, and no reading is ambiguous. */
#define LABEL_PLAY_LINES 72U

/* Lines the whole cards scene takes: it does not fit in a frame, so its play
   starts at the first line of the active display and its flush waits. */
#define GRID_PLAY_LINES 4096U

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
/* The lists, the fills and the bands come from here. */
lh_byte_t heap_buffer[HEAP_BYTES];
/* The screen's cells as the map held them before the label was played. */
lh_u16_t cells_before[LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS * LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS];

volatile lh_u32_t frames_grid_map;
volatile lh_u32_t lines_grid_map;
volatile lh_u32_t frames_label_map;
volatile lh_u32_t lines_label_map;
volatile lh_u32_t frames_label_play;
volatile lh_u32_t lines_label_play;
volatile lh_u32_t frames_label_flush;
volatile lh_u32_t lines_label_flush;
/* Where the label play was started, and where the flush that follows it was
   called: the line of the frame, and the line of the blank. */
volatile lh_u32_t label_start_line;
volatile lh_u32_t flush_start_phase;
/* Whether the beam is in the vertical blank right after the wait the stands
   use, and what the upload's budget had used when the flush that follows that
   read was called. */
volatile lh_u32_t vblank_after_wait;
volatile lh_usize_t upload_used_before_flush;
volatile lh_u32_t frames_flush_after_wait;
volatile lh_u32_t lines_flush_after_wait;
volatile lh_u32_t frames_flush_after_read;
volatile lh_u32_t lines_flush_after_read;
volatile lh_u32_t frames_flush_wait;
volatile lh_u32_t lines_flush_wait;
volatile lh_usize_t cells_changed_label;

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

/* The cards of the scene on the grid: 64 by 56 pixels, every edge on a cell
   line. */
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
   wherever the beam was: a poll that only looks for "no blank" returns at once
   when the beam is already in the active display, which is not the line this
   name promises. The beam's position comes from the HV counter, which no read
   clears, so the wait does not depend on what has read the status port. */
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
    while (lh_math_lt(
        lh_os_system_megadrive_vdp_get_beam_line(lh_os_system_megadrive_vdp_get_hv_counter()),
        line))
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
    if (lh_math_ge(play_lines, latest))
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

/* Keep the screen's cells as the map holds them now. */
lh_void
snapshot_cells(const lh_os_system_megadrive_draw_map_t *map_backend)
{
    const lh_byte_t *cells = lh_os_system_megadrive_draw_map_get_cells(map_backend);
    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            cells_before[row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS + column] =
                lh_os_system_megadrive_draw_map_get_cell(
                    cells, row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS + column);
        }
    }
}

/* How many of the screen's cells the map holds other than what the snapshot
   took: what the play since then changed. */
lh_usize_t
count_cells_changed(const lh_os_system_megadrive_draw_map_t *map_backend)
{
    const lh_byte_t *cells = lh_os_system_megadrive_draw_map_get_cells(map_backend);
    lh_usize_t changed = 0U;
    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            const lh_u16_t cell = lh_os_system_megadrive_draw_map_get_cell(
                cells, row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS + column);
            if (cell != cells_before[row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS + column])
            {
                ++changed;
            }
        }
    }
    return changed;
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

    /* What one flush costs, three times over. A flush goes at once only when
       the beam is in a blank that has the budget and the lines for it, so each
       of the three starts with the budget untouched; the scene plays below
       start from the steady state instead, where the budget stays used.

       Each of the three reads its counters from a settled blank (two lines
       in), so `frames_*` is the frames the flush really took and `lines_*` the
       lines it really took. */
    lh_os_system_megadrive_upload_set_used(
        lh_os_system_megadrive_draw_map_get_upload_mut(&map_backend), 0U);
    lh_os_system_megadrive_vdp_wait_vblank_start();
    lh_os_system_megadrive_vdp_wait_vblank_phase(LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE);
    lh_u32_t f0 = lh_os_system_megadrive_frame_get_count();
    lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_u32_t f1 = lh_os_system_megadrive_frame_get_count();
    frames_flush_after_wait = f1 - f0;
    lines_flush_after_wait = elapsed_scanlines(f0, hv0, f1, hv1);

    /* The same flush again, with one read of the status port and one read of
       the upload's budget between the settled wait and the flush. With a
       settled read the two flushes measure the same thing — a flush called two
       lines into a blank with the budget untouched — and any difference
       between them is the cost of those two reads, not a frame of the frame
       counter's lag. `vblank_after_wait` says where the beam was two lines
       into the blank, and `upload_used_before_flush` what the budget had used
       when the flush was called. */
    lh_os_system_megadrive_upload_set_used(
        lh_os_system_megadrive_draw_map_get_upload_mut(&map_backend), 0U);
    lh_os_system_megadrive_vdp_wait_vblank_start();
    lh_os_system_megadrive_vdp_wait_vblank_phase(LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE);
    vblank_after_wait = lh_cast_static(lh_u32_t, lh_os_system_megadrive_vdp_is_beam_in_vblank(
                                                     lh_os_system_megadrive_vdp_get_hv_counter()));
    upload_used_before_flush = lh_os_system_megadrive_upload_get_used(
        lh_os_system_megadrive_draw_map_get_upload(&map_backend));
    f0 = lh_os_system_megadrive_frame_get_count();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    frames_flush_after_read = f1 - f0;
    lines_flush_after_read = elapsed_scanlines(f0, hv0, f1, hv1);

    /* The same flush from the first line of the active display: it waits for
       the next blank. The frame counter is not read inside a blank here, so it
       needs no settling. */
    lh_os_system_megadrive_upload_set_used(
        lh_os_system_megadrive_draw_map_get_upload_mut(&map_backend), 0U);
    wait_vblank_end();
    f0 = lh_os_system_megadrive_frame_get_count();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    frames_flush_wait = f1 - f0;
    lines_flush_wait = elapsed_scanlines(f0, hv0, f1, hv1);

    /* The last line of a blank at which the flush of the whole plane still
       goes at once: the upload's own rule, not a number this stand keeps. */
    const lh_u32_t latest_phase = lh_os_system_megadrive_upload_get_latest_phase(
        lh_os_system_megadrive_draw_map_get_upload(&map_backend),
        lh_os_system_megadrive_draw_map_get_flush_bytes(&map_backend));

    /* The cards scene on the 8-pixel grid, played the way compare.c plays
       it: the control. It does not fit in a frame, so it starts at the first
       line of the active display and its flush waits. */
    record_grid(&list, -1);
    wait_beam_line(play_start_line(GRID_PLAY_LINES, latest_phase));
    f0 = lh_os_system_megadrive_frame_get_count();
    hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_draw_machine_play(&machine, lh_array_get_begin(&list), lh_array_get_size(&list), &screen);
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    f1 = lh_os_system_megadrive_frame_get_count();
    frames_grid_map = f1 - f0;
    lines_grid_map = elapsed_scanlines(f0, hv0, f1, hv1);

    /* One label changed: card 5's title, re-recorded, only its rectangle
       played — compare.c's label phase, with its two steps measured apart.
       The play is started so that it ends by the last blank line at which the
       flush still goes at once: the play writes only RAM. */
    snapshot_cells(&map_backend);
    lh_array_clear(&list);
    record_grid(&list, 5);
    const lh_math_rect_t label = grid_title_rect(5);
    const lh_u32_t start_line = play_start_line(LABEL_PLAY_LINES, latest_phase);
    label_start_line = start_line;
    wait_beam_line(start_line);

    /* The machine into the map's cells, through the palette converter. */
    const lh_u32_t play_f0 = lh_os_system_megadrive_frame_get_count();
    const lh_u16_t play_hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_draw_machine_play(&machine, lh_array_get_begin(&list), lh_array_get_size(&list), &label);
    const lh_u16_t play_hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    const lh_u32_t play_f1 = lh_os_system_megadrive_frame_get_count();
    frames_label_play = play_f1 - play_f0;
    lines_label_play = elapsed_scanlines(play_f0, play_hv0, play_f1, play_hv1);

    /* The flush: the whole map by DMA, and any wait for a blank. */
    flush_start_phase =
        lh_os_system_megadrive_vdp_get_vblank_phase(lh_os_system_megadrive_vdp_get_hv_counter());
    lh_os_system_megadrive_draw_map_flush(&map_backend);
    const lh_u16_t flush_hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    const lh_u32_t flush_f1 = lh_os_system_megadrive_frame_get_count();
    frames_label_flush = flush_f1 - play_f1;
    lines_label_flush = elapsed_scanlines(play_f1, play_hv1, flush_f1, flush_hv1);

    /* The two together. */
    frames_label_map = flush_f1 - play_f0;
    lines_label_map = elapsed_scanlines(play_f0, play_hv0, flush_f1, flush_hv1);

    cells_changed_label = count_cells_changed(&map_backend);

    /* Back in crt0.s, which stops at _halt: a debugger breaks there. */
    return 0;
}
