/**
 * @file cards.c
 * @brief The first bench scene on the Mega Drive: a wall of 12 cards drawn by
 *        LH's machine, piece by piece, and then one label changed.
 *
 * docs/design/drawing.md, section 9: the first full frame within 10 frames,
 * a changed label within one. The chain is the one every backend gets:
 *
 *     canvas -> display list -> pieces -> machine -> converter (palette)
 *            -> Mega Drive backend (tiles in RAM, DMA in vertical blank)
 *
 * The piece is LH_MEGADRIVE_PIECE_WIDTH x LH_MEGADRIVE_PIECE_HEIGHT pixels
 * (CMake options, cmake/platform/megadrive/megadrive.cmake). The cards are
 * plain rectangles: the list has no rounded corners or text yet, so a card is
 * a shadow, a body, a title bar and an icon.
 *
 * The results stay in RAM for a debugger (cards.gdb stops at `_halt`;
 * `volatile`, so link-time optimization keeps what only a debugger reads):
 * `frames_full` and `frames_label` (vertical blanks each play took: the list
 * played once into its fills, the fills drawn piece by piece,
 * lh/core/draw/pieces.h), `frames_full_list` (the full frame the other way:
 * the list played again for every piece), `list_size` (bytes of the display
 * list), `fill_count` (its fills), `piece_bytes` (the buffer), and where the
 * full frame's time goes: `frames_machine`, `frames_clear`, `frames_fill`
 * (RUNS plays each, without DMA).
 */

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/converter/backend.h>
#include <lh/core/draw/fill/backend.h>
#include <lh/core/draw/palette.h>
#include <lh/core/draw/pieces.h>
#include <lh/os/system/megadrive/cram.h>
#include <lh/os/system/megadrive/draw.h>
#include <lh/os/system/megadrive/frame.h>
#include <lh/os/system/megadrive/screen.h>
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
#define QUEUE_PIECES 64U
#define ARENA_BYTES 8192U

#define CARD_COLUMNS 4
#define CARD_ROWS 3
#define CARD_GAP 8
#define CARD_WIDTH ((SCREEN_WIDTH - (CARD_COLUMNS + 1) * CARD_GAP) / CARD_COLUMNS)
#define CARD_HEIGHT ((SCREEN_HEIGHT - (CARD_ROWS + 1) * CARD_GAP) / CARD_ROWS)
#define TITLE_HEIGHT 12
#define ICON_SIZE 16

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

lh_u16_t piece_buffer[BUFFER_BYTES / 2];
lh_math_rect_t queue[QUEUE_PIECES];
lh_byte_t arena[ARENA_BYTES];
lh_usize_t arena_used;

volatile lh_u32_t frames_full;
volatile lh_u32_t frames_label;
volatile lh_u32_t frames_full_list;
volatile lh_usize_t fill_count;

/* Where the full frame's time goes: the same play RUNS times, the machine
   and converter into the fills alone, then also the fills drawn through a
   backend cut down to the clear of every piece, then to the tile fills (no
   clear), never sent by DMA. */
#define RUNS 5
volatile lh_u32_t frames_machine;
volatile lh_u32_t frames_clear;
volatile lh_u32_t frames_fill;

/* One fill of the whole screen straight into the tiles, RUNS times (only
   with a piece of the whole screen). */
volatile lh_u32_t frames_screen_fill;
volatile lh_usize_t list_size;
volatile lh_usize_t piece_bytes;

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
    const lh_usize_t at = (lh_usize_t)((lh_byte_t *)ptr - arena);
    if (at + old_size != arena_used || at + new_size > ARENA_BYTES)
    {
        return lh_null;
    }
    arena_used = at + new_size;
    return ptr;
}

/* Called for each part of the screen's tiles read back from VRAM once the
   first full frame is drawn: a debugger that breaks here finds bytes
   [part * DMA_BUDGET, + DMA_BUDGET) of them in `piece_buffer`. */
__attribute__((noinline)) lh_void
picture_ready(lh_usize_t part)
{
    (lh_void) part;
    __asm__ volatile("" ::: "memory");
}

/* Read the screen's tiles back from VRAM, a budget at a time (the buffer
   holds at least that), for a debugger to see what DMA put there. */
lh_void
read_back(lh_void)
{
    const lh_usize_t parts = LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES *
                             LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE / DMA_BUDGET;
    for (lh_usize_t part = 0U; part < parts; ++part)
    {
        lh_os_system_megadrive_vdp_write_command(lh_os_system_megadrive_vdp_get_vram_read_command(
            lh_cast_static(lh_u16_t, part * DMA_BUDGET)));
        for (lh_usize_t i = 0U; i < DMA_BUDGET / 2U; ++i)
        {
            piece_buffer[i] = lh_os_system_megadrive_vdp_read_data();
        }
        picture_ready(part);
    }
}

/* A fill that draws nothing: the backend contract needs one. */
lh_void
fill_nothing(lh_ptr context, const lh_math_rect_t *r, lh_u32_t color)
{
    (lh_void) context;
    (lh_void) r;
    (lh_void) color;
}

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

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
    lh_os_system_megadrive_screen_map(0xC000U, ORDER);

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

/* The fills of one frame, and room for the indices of one row of pieces. */
#define FILLS 64U

int
main(lh_void)
{
    set_up_screen();
    lh_os_system_megadrive_frame_enable();
    piece_bytes = PIECE_BYTES;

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
       fills are drawn piece by piece into the Mega Drive's backend. */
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

    lh_os_system_megadrive_draw_t screen_backend;
    lh_os_system_megadrive_draw_init(&screen_backend, (lh_byte_t *)piece_buffer, BUFFER_BYTES,
                                     DMA_BUDGET, queue, QUEUE_PIECES, ORDER);
    /* The list paints its own background: no piece needs clearing. */
    lh_os_system_megadrive_draw_set_clears(&screen_backend, lh_bool_false);
    lh_draw_backend_t md_backend;
    lh_os_system_megadrive_draw_init_backend(&md_backend);

    const lh_math_rect_t screen = rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    lh_math_size_t cell;
    lh_math_size_init(&cell, 8, 8);
    lh_math_size_t piece;
    lh_math_size_init(&piece, LH_MEGADRIVE_PIECE_WIDTH, LH_MEGADRIVE_PIECE_HEIGHT);

    /* The first full frame. */
    record(&list, -1);
    list_size = lh_array_get_size(&list);
    lh_math_rect_t region;
    lh_draw_pieces_try_get_region(&screen, &screen, &cell, &region);
    lh_os_system_megadrive_vdp_wait_vblank_start();
    lh_u32_t start = lh_os_system_megadrive_frame_get_count();
    lh_draw_machine_play(&machine, lh_array_get_begin(&list), list_size, &region);
    lh_draw_pieces_play_fills(&md_backend, &screen_backend, lh_array_get_begin(&fills),
                              lh_array_get_size(&fills), &region, &piece, &band);
    lh_os_system_megadrive_draw_flush(&screen_backend);
    frames_full = lh_os_system_megadrive_frame_get_count() - start;
    fill_count = lh_array_get_size(&fills);
    read_back();

    /* The same frame the other way: the list played again for every piece,
       through the palette straight into the Mega Drive's backend. */
    lh_draw_converter_set_next(&converter, &md_backend);
    lh_draw_converter_set_next_context(&converter, &screen_backend);
    lh_os_system_megadrive_vdp_wait_vblank_start();
    start = lh_os_system_megadrive_frame_get_count();
    lh_draw_pieces_play(&machine, lh_array_get_begin(&list), list_size, &screen, &screen, &cell,
                        &piece);
    lh_os_system_megadrive_draw_flush(&screen_backend);
    frames_full_list = lh_os_system_megadrive_frame_get_count() - start;
    lh_draw_converter_set_next(&converter, &fill_backend);
    lh_draw_converter_set_next_context(&converter, &fills);

    /* One label changed: card 5's title, re-recorded, only its rectangle
       played. */
    lh_array_clear(&list);
    record(&list, 5);
    const lh_math_rect_t label = title_rect(5);
    lh_os_system_megadrive_vdp_wait_vblank_start();
    start = lh_os_system_megadrive_frame_get_count();
    lh_draw_pieces_try_get_region(&screen, &label, &cell, &region);
    lh_draw_machine_play(&machine, lh_array_get_begin(&list), lh_array_get_size(&list), &region);
    lh_draw_pieces_play_fills(&md_backend, &screen_backend, lh_array_get_begin(&fills),
                              lh_array_get_size(&fills), &region, &piece, &band);
    lh_os_system_megadrive_draw_flush(&screen_backend);
    frames_label = lh_os_system_megadrive_frame_get_count() - start;

    lh_draw_pieces_try_get_region(&screen, &screen, &cell, &region);
    volatile lh_u32_t *parts[3] = {&frames_machine, &frames_clear, &frames_fill};
    for (int part = 0; part < 3; ++part)
    {
        lh_draw_backend_init(&md_backend);
        lh_draw_backend_set_begin(&md_backend, lh_os_system_megadrive_draw_begin);
        lh_draw_backend_set_fill_rect(&md_backend, fill_nothing);
        lh_os_system_megadrive_draw_set_clears(&screen_backend, part == 1);
        if (part >= 2)
        {
            lh_draw_backend_set_fill_rect(&md_backend, lh_os_system_megadrive_draw_fill_rect);
        }
        lh_os_system_megadrive_vdp_wait_vblank_start();
        start = lh_os_system_megadrive_frame_get_count();
        for (int run = 0; run < RUNS; ++run)
        {
            lh_draw_machine_play(&machine, lh_array_get_begin(&list), lh_array_get_size(&list),
                                 &region);
            if (part >= 1)
            {
                lh_draw_pieces_play_fills(&md_backend, &screen_backend, lh_array_get_begin(&fills),
                                          lh_array_get_size(&fills), &region, &piece, &band);
            }
        }
        *parts[part] = lh_os_system_megadrive_frame_get_count() - start;
    }

    if (PIECE_BYTES >= SCREEN_WIDTH * SCREEN_HEIGHT / 2)
    {
        lh_os_system_megadrive_tiles_t *tiles =
            lh_os_system_megadrive_draw_get_tiles_mut(&screen_backend);
        lh_os_system_megadrive_tiles_init(tiles, (lh_byte_t *)piece_buffer, &screen, ORDER);
        lh_os_system_megadrive_vdp_wait_vblank_start();
        start = lh_os_system_megadrive_frame_get_count();
        for (int run = 0; run < RUNS; ++run)
        {
            lh_os_system_megadrive_tiles_fill_rect(tiles, &screen, 3U);
        }
        frames_screen_fill = lh_os_system_megadrive_frame_get_count() - start;
    }

    /* Back in crt0.s, which stops at _halt: a debugger breaks there. */
    return 0;
}
