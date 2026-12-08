/**
 * @file probe.c
 * @brief What the play of bench/megadrive/label.c pays for, and how long it
 *        really lasts: the shape of the list the stand plays, the cycles of
 *        every brick the machine walks it with, and the play measured inside
 *        one active-display window and without the frame counter.
 *
 * docs/design/megadrive.md, slice S3b: the frame enters the map backend
 * directly (Q2) — machine -> converter -> map backend — so the record and the
 * cells phases of S3 are one play, and this stand measures that play. It
 * answers five questions:
 *
 * - **What does the list look like?** The stand records the same scene as
 *   label.c, then walks the stored bytes with the reader alone and counts the
 *   chunks, the commands, and how many of each the machine really reads for the
 *   label's damage (a chunk whose ink misses the damage is skipped by its
 *   header). The first two inks are reported, so a wrong header is visible.
 * - **What does one step of the walk cost?** Every brick of the play is called
 *   through a `volatile` pointer to the function, many times, inside one
 *   active-display window, and the elapsed cycles are divided by the number of
 *   calls (docs/design/drawing.md, step 8). A window runs from the first line
 *   of the active display to the next blank; a measurement that wrapped it is
 *   reported as wrapped and is not a number.
 * - **How long does the play last?** The frame counter is kept by the
 *   level-6 interrupt, which the start of a blank only raises: a count read in
 *   the first cycles of a blank is one frame behind the beam. A play that
 *   starts at a blank start and is read that way is a frame too long. The play
 *   is therefore measured inside one window, from the HV counter alone, and
 *   the whole play with its flush is counted twice: once the way label.c
 *   counted it before S3b (the count read at once after the wait, inside the
 *   lag), and once from a count read after the interrupt has had two lines of
 *   the blank to run.
 * - **What does the length of a play depend on?** The same play is measured a
 *   second time from the line label.c starts its play at. That stand reports 57
 *   lines for it and this one 71: not the beam, and not the state the map is
 *   in — the compiler made the two plays differently, because the measurements
 *   here take the addresses of the bricks of the play and keep them out of
 *   line. Started late, the play runs into the blank that follows the active
 *   display and the level-6 interrupt runs inside it; the difference between
 *   the two windows is what crossing the start of a blank costs.
 * - **What does the memory kernel's own move cost?** The scroll done by copy
 *   (bench/megadrive/scroll.c) is one call of ::lh_memory_std_move per frame —
 *   3,968 bytes, one cell row down inside a word-aligned plane map, so the
 *   kernel's backward overlapping word path. That shape is measured here, and
 *   its mirror — the same size moved one cell row up, the forward overlapping
 *   path — next to it, so that a change to one cannot silently make the other
 *   slower. A 512-byte backward move is measured many times as well, for the
 *   per-word figure a single call of the big one rounds away.
 *
 * A scanline is 488 cycles of H40 NTSC; inside a line the H counter counts in
 * units of two pixels, 171 a line, so the cycles of a window are its lines times
 * 488 plus the H part.
 *
 * Nothing here changes the bricks: the stand only calls them. The results stay
 * in RAM for a debugger (probe.gdb stops at `_halt`).
 */

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/converter/backend.h>
#include <lh/core/draw/fill.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/palette.h>
#include <lh/core/draw/reader.h>
#include <lh/core/memory/heap.h>
#include <lh/core/memory/std.h>
#include <lh/os/system/megadrive/cram.h>
#include <lh/os/system/megadrive/draw/map.h>
#include <lh/os/system/megadrive/frame.h>
#include <lh/os/system/megadrive/tiles.h>
#include <lh/os/system/megadrive/tileset.h>
#include <lh/os/system/megadrive/vdp.h>

#include "beam.h"
#include "scene.h"

#define DMA_BUDGET 7168U
#define HEAP_BYTES 12288U

/* The plane's map: where the map path draws. */
#define PLANE_ADDRESS 0xC000U
/* The solid tiles: the first tiles of VRAM. */
#define TILESET_ADDRESS 0x0000U

/* A scanline of H40 NTSC, in 68000 cycles. */
#define CYCLES_PER_LINE 488U
/* H counter units in one line: the counter steps every two pixels. */
#define H_UNITS_PER_LINE 171U

/* How many times each brick is called inside one measuring window. */
#define REPS_HEADER 2U
#define REPS_COMMAND 1U
#define REPS_SMALL 32U
#define REPS_COPY 64U
/* The copy from a source one byte off a word boundary runs the kernel's byte
   loop, which costs about 1,790 cycles a call: 64 of them need about 234
   lines and the window is the 224 lines of the active display, so the block
   wrapped and its figure was not a number. Sixteen fit with room to spare
   (about 59 lines) and the per-copy figure is the same measurement, divided
   by the repetitions the block really made. */
#define REPS_COPY_OFF_ONE 16U

/* How many times the machine's own command step is called inside one window.
   One call measures, cuts and fills, which is about four thousand cycles, so
   ::REPS_SMALL of them need more than the 224 lines a window holds. */
#define REPS_RUN_COMMAND 8U

/* The memory kernel's own move, at the shape bench/megadrive/scroll.c uses for
   a scroll done by copy: one cell row of the plane's map moved one row down
   inside a map that is word-aligned, so the kernel's backward overlapping word
   path. A cell row of the plane's map is 64 cells of two bytes. */
#define MOVE_ROW_BYTES 128U
#define MOVE_BYTES 3968U
/* One 3,968-byte move costs more than a hundred lines of the 224 a window
   holds, so each of the two big ones is measured once and its figure is the
   whole call, the harness included — a small one next to it. */
#define REPS_MOVE 1U
/* The small backward move gives the per-word figure that a single call of the
   big one rounds away. Eight of 512 bytes is about 135 lines of the 224 a
   window holds; sixteen of them is about 271, which runs past the whole frame
   and ends nine lines ahead of where it started — a window
   ::window_wrapped cannot see, so its figure would be the last nine lines
   divided by sixteen. */
#define MOVE_SMALL_BYTES 512U
#define REPS_MOVE_SMALL 8U

/* The line of the frame bench/megadrive/label.c starts its label play at, as
   that stand reported it (`label_start_line`). The play below is measured from
   that line as well, to tell what its length depends on. */
#define LABEL_START_LINE 163U

/* One brick and one copy, measured through the same harness: what the harness
   itself costs per call, and what the memory kernel costs for one fill at the
   three alignments a list can hand it. */
volatile lh_u32_t cycles_per_call;
volatile lh_u32_t wrapped_call;
volatile lh_u32_t cycles_copy_aligned;
volatile lh_u32_t cycles_copy_off_two;
volatile lh_u32_t cycles_copy_off_one;
volatile lh_u32_t wrapped_copy_aligned;
volatile lh_u32_t wrapped_copy_off_two;
volatile lh_u32_t wrapped_copy_off_one;

/* The memory kernel's own move, at the scroll's shape and at the shape that
   is its mirror: 3,968 bytes backward and overlapping by one cell row, the
   same size forward and overlapping, and 512 bytes backward many times. */
volatile lh_u32_t cycles_move_backward;
volatile lh_u32_t cycles_move_forward;
volatile lh_u32_t cycles_move_backward_small;
volatile lh_u32_t wrapped_move_backward;
volatile lh_u32_t wrapped_move_forward;
volatile lh_u32_t wrapped_move_backward_small;

/* The 16 colours of CRAM line 0, 0xRRGGBBAA; colour 0 is also the backdrop. */
const lh_u32_t colors[LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS] = {
    0x202840FFU, 0x000000FFU, 0xE0E0E0FFU, 0x2060C0FFU, 0xC04020FFU, 0x20A040FFU,
    0xE0C020FFU, 0x8040C0FFU, 0x606060FFU, 0xFFFFFFFFU, 0x40C0E0FFU, 0xE08040FFU,
    0x404040FFU, 0xA0A0A0FFU, 0x800000FFU, 0x004080FFU,
};

const lh_u32_t titles[3] = {0x2060C0FFU, 0xC04020FFU, 0x20A040FFU};

/* The map path's plane's map in RAM, and the solid tiles of the tileset. */
lh_u16_t map_cells[LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS];
lh_u32_t solid_tiles[LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE / 4U];
lh_byte_t heap_buffer[HEAP_BYTES];

/* Two buffers for the memory kernel's own measurement: one source and one
   target, each walked to the alignment the measurement asks for. */
lh_byte_t copy_source[64];
lh_byte_t copy_target[64];

/* The map the move measurements walk: a cell row more than the move itself, so
   that the target row and the source rows are both inside it. Word-typed so
   that the linker cannot leave it two bytes off a word boundary. */
lh_u32_t move_words[(MOVE_BYTES + MOVE_ROW_BYTES) / 4U];

/* The first byte of @p base whose address is @p offset_in_word past a word
   boundary: the alignment a list's bytes really have, whatever the linker gave
   the buffer. */
lh_byte_t *
aligned_at(lh_byte_t *base, lh_usize_t offset_in_word)
{
    const lh_usize_t address = lh_ptr_to_uaddr(base);
    return base + ((4U - (address & 3U)) & 3U) + offset_in_word;
}

/* The shape of the list the stand plays. */
volatile lh_usize_t list_bytes;
volatile lh_usize_t list_chunks;
volatile lh_usize_t list_commands;
volatile lh_usize_t drawn_chunks;
volatile lh_usize_t drawn_commands;
volatile lh_s32_t damage_x;
volatile lh_s32_t damage_y;
volatile lh_s32_t damage_w;
volatile lh_s32_t damage_h;
volatile lh_s32_t ink0_x;
volatile lh_s32_t ink0_y;
volatile lh_s32_t ink0_w;
volatile lh_s32_t ink0_h;
volatile lh_s32_t ink1_x;
volatile lh_s32_t ink1_y;
volatile lh_s32_t ink1_w;
volatile lh_s32_t ink1_h;
volatile lh_u32_t chunk_flags_or;

/* Cycles of one call, each brick of the play. */
volatile lh_u32_t cycles_per_header;
volatile lh_u32_t cycles_per_command;
volatile lh_u32_t cycles_per_measure;
volatile lh_u32_t cycles_per_intersection;
volatile lh_u32_t cycles_per_intersects;
volatile lh_u32_t cycles_per_convert;
volatile lh_u32_t cycles_per_map_fill;
volatile lh_u32_t cycles_per_converter_fill;
volatile lh_u32_t cycles_per_run_command;
volatile lh_u32_t wrapped_header;
volatile lh_u32_t wrapped_command;
volatile lh_u32_t wrapped_measure;
volatile lh_u32_t wrapped_intersection;
volatile lh_u32_t wrapped_intersects;
volatile lh_u32_t wrapped_convert;
volatile lh_u32_t wrapped_map_fill;
volatile lh_u32_t wrapped_converter_fill;
volatile lh_u32_t wrapped_run_command;

/* The play of the label inside one window, HV counter alone. */
volatile lh_u32_t cycles_play_window;
volatile lh_u32_t lines_play_window;
volatile lh_u32_t wrapped_play_window;

/* The same play measured once more, from the line bench/megadrive/label.c starts
   its play at: the two stands report this play at different lengths — 57 lines
   in label.c, 71 here — and this window shows what a play that crosses the
   start of a blank pays on top of the play itself. */
volatile lh_u32_t cycles_play_window_label_line;
volatile lh_u32_t lines_play_window_label_line;
volatile lh_u32_t wrapped_play_window_label_line;

/* The whole play, counted the way label.c counted it before S3b and from a
   settled read. */
volatile lh_u32_t frames_play_as_stand;
volatile lh_u32_t lines_play_as_stand;
volatile lh_u32_t frames_play_settled;
volatile lh_u32_t lines_play_settled;
volatile lh_u32_t end_phase;

/* The same scene as one chunk, for the shape the design does not prescribe. */
volatile lh_usize_t one_chunk_chunks;
volatile lh_usize_t one_chunk_commands;
volatile lh_usize_t one_chunk_drawn_commands;
volatile lh_u32_t cycles_play_one_chunk;
volatile lh_u32_t lines_play_one_chunk;
volatile lh_u32_t wrapped_play_one_chunk;

/* Mode 5, 320x224, display on, vertical blank interrupt on. */
const lh_u8_t vdp_registers[] = {0x04, 0x74, 0x30, 0x3C, 0x07, 0x6C, 0x00, 0x00, 0x00, 0x00,
                                 0xFF, 0x00, 0x81, 0x3F, 0x00, 0x02, 0x01, 0x00, 0x00};

/* The same scene as one chunk: the shape the design does not prescribe, kept
   here only to measure what the per-card shape buys. */
lh_void
record_grid_one_chunk(lh_array_t *list, int changed)
{
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, list);
    const lh_math_rect_t screen = lh_megadrive_bench_scene_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &screen, colors[0]);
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
        lh_draw_canvas_fill_rect(&canvas, &shadow, colors[1]);
        lh_draw_canvas_fill_rect(&canvas, &card, colors[2]);
        lh_draw_canvas_fill_rect(&canvas, &title, titles[shade]);
        lh_draw_canvas_fill_rect(&canvas, &icon, colors[6 + i % 2]);
    }
    lh_draw_canvas_end_chunk(&canvas);
}

/* Cycles from the start of a frame's blank to where the beam is. */
lh_u32_t
hv_to_cycles(lh_u16_t hv)
{
    return lh_os_system_megadrive_vdp_get_vblank_phase(hv) * CYCLES_PER_LINE +
           (lh_cast_static(lh_u32_t, hv & 0xFFU) * CYCLES_PER_LINE) / H_UNITS_PER_LINE;
}

/* Wait until the blank has run two lines: the interrupt that keeps the frame
   counter has had time to run, so a count read now is not a frame behind. */
lh_void
wait_blank_settled(lh_void)
{
    while (lh_os_system_megadrive_vdp_get_vblank_phase(
               lh_os_system_megadrive_vdp_get_hv_counter()) < 2U)
    {
    }
}

/* Lines between two readings of the HV counter, across one blank at most. A
   window that starts in the active display and ends in the blank that follows
   it is one window: the phase alone would fall back and call it wrapped. */
lh_u32_t
elapsed_lines(lh_u16_t hv0, lh_u16_t hv1)
{
    const lh_u32_t p0 = lh_os_system_megadrive_vdp_get_vblank_phase(hv0);
    const lh_u32_t p1 = lh_os_system_megadrive_vdp_get_vblank_phase(hv1);
    if (p1 >= p0)
    {
        return p1 - p0;
    }
    return LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME - p0 + p1;
}

/* Cycles between two readings of the HV counter: the lines of
   ::elapsed_lines, and the place inside the line. */
lh_u32_t
elapsed_cycles(lh_u16_t hv0, lh_u16_t hv1)
{
    return elapsed_lines(hv0, hv1) * CYCLES_PER_LINE +
           (lh_cast_static(lh_u32_t, hv1 & 0xFFU) * CYCLES_PER_LINE) / H_UNITS_PER_LINE -
           (lh_cast_static(lh_u32_t, hv0 & 0xFFU) * CYCLES_PER_LINE) / H_UNITS_PER_LINE;
}

/* True when a window ran a whole frame or more, so that what it measured cannot
   be told from a shorter run. A window that only crossed into the blank that
   follows the active display is not wrapped: ::elapsed_lines reads it as it is.
   The check the stands used before — the phase falling back — misses a window
   that ran past a whole frame, whose phase is ahead again. */
lh_bool_t
frame_wrapped(lh_u16_t hv0, lh_u16_t hv1)
{
    return lh_cast_static(lh_bool_t,
                          elapsed_lines(hv0, hv1) >= LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME);
}

/* True when a window that must stay inside the active display left it: the beam
   ended in the blank that follows the display, which the phase falling back
   shows, or ran past a whole frame, which only ::frame_wrapped shows. */
lh_bool_t
window_wrapped(lh_u16_t hv0, lh_u16_t hv1)
{
    if (lh_os_system_megadrive_vdp_get_vblank_phase(hv1) <
        lh_os_system_megadrive_vdp_get_vblank_phase(hv0))
    {
        return lh_bool_true;
    }
    return frame_wrapped(hv0, hv1);
}

/* Walk the stored list with the reader alone and count what it holds, and what
   the machine would read for @p damage. */
lh_void
measure_list_shape(const lh_byte_t *data, lh_usize_t size, const lh_math_rect_t *damage)
{
    lh_draw_reader_t reader;
    lh_draw_reader_init(&reader, data, size);
    lh_draw_chunk_header_t header;
    lh_usize_t chunks = 0U;
    lh_usize_t commands = 0U;
    lh_usize_t drawn = 0U;
    lh_usize_t drawn_command_count = 0U;
    lh_u32_t flags = 0U;
    while (lh_draw_reader_try_read_chunk(&reader, &header))
    {
        const lh_math_rect_t *ink = lh_draw_chunk_header_get_ink(&header);
        if (chunks == 0U)
        {
            ink0_x = lh_math_rect_get_x(ink);
            ink0_y = lh_math_rect_get_y(ink);
            ink0_w = lh_math_rect_get_width(ink);
            ink0_h = lh_math_rect_get_height(ink);
        }
        if (chunks == 1U)
        {
            ink1_x = lh_math_rect_get_x(ink);
            ink1_y = lh_math_rect_get_y(ink);
            ink1_w = lh_math_rect_get_width(ink);
            ink1_h = lh_math_rect_get_height(ink);
        }
        flags = lh_bit_or(flags, lh_cast_static(lh_u32_t, lh_draw_chunk_header_get_flags(&header)));
        const lh_bool_t draws = lh_math_rect_intersects(ink, damage);
        if (draws)
        {
            ++drawn;
        }
        ++chunks;
        lh_draw_command_t command;
        while (lh_draw_reader_try_read_command(&reader, &command))
        {
            ++commands;
            if (draws)
            {
                ++drawn_command_count;
            }
        }
    }
    list_bytes = size;
    list_chunks = chunks;
    list_commands = commands;
    drawn_chunks = drawn;
    drawn_commands = drawn_command_count;
    chunk_flags_or = flags;
}

int
main(lh_void)
{
    (lh_void) lh_os_system_megadrive_vdp_get_status();
    for (lh_u8_t i = 0U; i < sizeof(vdp_registers); ++i)
    {
        lh_os_system_megadrive_vdp_set_register(i, vdp_registers[i]);
    }
    lh_os_system_megadrive_frame_enable();

    lh_memory_heap_t heap;
    lh_memory_heap_init(&heap, heap_buffer, sizeof(heap_buffer));
    lh_memory_allocator_t allocator;
    lh_memory_heap_init_allocator(&heap, &allocator);
    lh_array_t list;
    lh_array_init_by(&list, 1U, &allocator);
    lh_array_reserve(&list, 1024U);
    lh_array_t one_chunk;
    lh_array_init_by(&one_chunk, 1U, &allocator);
    lh_array_reserve(&one_chunk, 1024U);

    /* The map path, as label.c sets it up. */
    lh_os_system_megadrive_tileset_t tileset;
    lh_os_system_megadrive_tileset_init(&tileset, (lh_byte_t *)solid_tiles,
                                        LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE, TILESET_ADDRESS,
                                        DMA_BUDGET);
    lh_os_system_megadrive_tileset_build(&tileset);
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

    const lh_math_rect_t screen = lh_megadrive_bench_scene_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

    lh_megadrive_bench_scene_record_grid(&list, colors, titles, 5);
    /* The damage of the play is the label's rectangle itself: the map backend
       rounds it out to whole cells (::lh_os_system_megadrive_draw_map_begin). */
    const lh_math_rect_t label = lh_megadrive_bench_scene_grid_title_rect(5);
    damage_x = lh_math_rect_get_x(&label);
    damage_y = lh_math_rect_get_y(&label);
    damage_w = lh_math_rect_get_width(&label);
    damage_h = lh_math_rect_get_height(&label);

    const lh_byte_t *data = lh_array_get_begin(&list);
    const lh_usize_t size = lh_array_get_size(&list);

    measure_list_shape(data, size, &label);

    /* 0. The harness itself: the cheapest brick there is, through the same
       `volatile` pointer and the same loop. A brick's figure below includes
       this; what is left after taking it away is the brick. */
    {
        lh_bool_t (*volatile is_empty)(const lh_math_rect_t *) = lh_math_rect_is_empty;
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_SMALL; ++r)
        {
            (lh_void) is_empty(&screen);
        }
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_call = 1U;
        }
        cycles_per_call = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_SMALL;
    }

    /* The memory kernel on one fill — 20 bytes — from a source on a word
       boundary, two bytes off it and one byte off it, into a word-aligned
       target. A list's bytes are not aligned; the recorder's fills are not
       either, and the kernel's cost is what the record phase pays for them.
       The off-one path runs the kernel's byte loop and costs about three
       times what the aligned path does, so it is repeated
       ::REPS_COPY_OFF_ONE times, not ::REPS_COPY: see that macro. */
    {
        lh_ptr (*volatile copy)(lh_ptr, const lh_ptr, lh_usize_t) = lh_memory_std_copy;
        const lh_usize_t bytes = sizeof(lh_draw_fill_t);
        lh_byte_t *const target = aligned_at(copy_target, 0U);
        lh_byte_t *const source_aligned = aligned_at(copy_source, 0U);
        lh_byte_t *const source_off_two = aligned_at(copy_source, 2U);
        lh_byte_t *const source_off_one = aligned_at(copy_source, 1U);

        lh_megadrive_bench_beam_wait_vblank_end();
        lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_COPY; ++r)
        {
            (lh_void) copy(target, source_aligned, bytes);
        }
        lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_copy_aligned = 1U;
        }
        cycles_copy_aligned = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_COPY;

        lh_megadrive_bench_beam_wait_vblank_end();
        hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_COPY; ++r)
        {
            (lh_void) copy(target, source_off_two, bytes);
        }
        hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_copy_off_two = 1U;
        }
        cycles_copy_off_two = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_COPY;

        lh_megadrive_bench_beam_wait_vblank_end();
        hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_COPY_OFF_ONE; ++r)
        {
            (lh_void) copy(target, source_off_one, bytes);
        }
        hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_copy_off_one = 1U;
        }
        cycles_copy_off_one = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_COPY_OFF_ONE;
    }

    /* 1. One chunk header. */
    {
        lh_bool_t (*volatile read_chunk)(lh_draw_reader_t *, lh_draw_chunk_header_t *) =
            lh_draw_reader_try_read_chunk;
        lh_draw_chunk_header_t header;
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_HEADER; ++r)
        {
            lh_draw_reader_t reader;
            lh_draw_reader_init(&reader, data, size);
            while (read_chunk(&reader, &header))
            {
            }
        }
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_header = 1U;
        }
        cycles_per_header = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) /
                            (REPS_HEADER * lh_cast_static(lh_u32_t, list_chunks));
    }

    /* 2. One command of a chunk, the headers read as well. */
    {
        lh_bool_t (*volatile read_command)(lh_draw_reader_t *, lh_draw_command_t *) =
            lh_draw_reader_try_read_command;
        lh_bool_t (*volatile read_chunk)(lh_draw_reader_t *, lh_draw_chunk_header_t *) =
            lh_draw_reader_try_read_chunk;
        lh_draw_command_t command;
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_COMMAND; ++r)
        {
            lh_draw_reader_t reader;
            lh_draw_reader_init(&reader, data, size);
            lh_draw_chunk_header_t header;
            while (read_chunk(&reader, &header))
            {
                while (read_command(&reader, &command))
                {
                }
            }
        }
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_command = 1U;
        }
        cycles_per_command = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) /
                             (REPS_COMMAND * lh_cast_static(lh_u32_t, list_commands));
    }

    /* 3. Placing a rectangle: the state of a machine at rest. */
    {
        lh_bool_t (*volatile measure)(const lh_draw_state_t *, const lh_math_rect_t *,
                                      lh_math_rect_t *) = lh_draw_state_try_measure;
        lh_draw_state_t state;
        lh_draw_state_init(&state);
        lh_math_rect_t placed;
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_SMALL; ++r)
        {
            (lh_void) measure(&state, &screen, &placed);
        }
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_measure = 1U;
        }
        cycles_per_measure = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_SMALL;
    }

    /* 4. Cutting a rectangle against the damage. */
    {
        lh_bool_t (*volatile cut)(const lh_math_rect_t *, const lh_math_rect_t *,
                                  lh_math_rect_t *) = lh_math_rect_try_get_intersection;
        lh_math_rect_t visible;
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_SMALL; ++r)
        {
            (lh_void) cut(&screen, &label, &visible);
        }
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_intersection = 1U;
        }
        cycles_per_intersection = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_SMALL;
    }

    /* 5. Does a chunk's ink meet the damage. */
    {
        lh_bool_t (*volatile meets)(const lh_math_rect_t *, const lh_math_rect_t *) =
            lh_math_rect_intersects;
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_SMALL; ++r)
        {
            (lh_void) meets(&screen, &label);
        }
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_intersects = 1U;
        }
        cycles_per_intersects = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_SMALL;
    }

    /* 6. The palette converter. */
    {
        lh_bool_t (*volatile convert)(lh_ptr, lh_u32_t, lh_u32_t *) = lh_draw_palette_try_convert;
        lh_u32_t out;
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_SMALL; ++r)
        {
            (lh_void) convert(&palette, colors[2], &out);
        }
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_convert = 1U;
        }
        cycles_per_convert = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_SMALL;
    }

    /* 7. One fill into the map backend: the cells a rectangle covers. */
    {
        lh_void (*volatile fill_rect)(lh_ptr, const lh_math_rect_t *, lh_u32_t) =
            lh_os_system_megadrive_draw_map_fill_rect;
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_SMALL; ++r)
        {
            fill_rect(&map_backend, &label, 2U);
        }
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_map_fill = 1U;
        }
        cycles_per_map_fill = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_SMALL;
    }

    /* 8. One fill through the converter's backend slot: convert, then hand to
       the map backend. */
    {
        lh_void (*volatile fill_rect)(lh_ptr, const lh_math_rect_t *, lh_u32_t) =
            lh_draw_converter_backend_fill_rect;
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_SMALL; ++r)
        {
            fill_rect(&converter, &label, colors[2]);
        }
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_converter_fill = 1U;
        }
        cycles_per_converter_fill = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_SMALL;
    }

    /* 9. One fill command run by the machine: measure, cut by the damage, hand
       to the map backend. One call costs about four thousand cycles, so the
       block is repeated ::REPS_RUN_COMMAND times: ::REPS_SMALL of them need more
       than the 224 lines a window holds, and a window that runs past a whole
       frame reads back as a short one. */
    {
        lh_bool_t (*volatile run)(lh_draw_machine_t *, const lh_draw_command_t *) =
            lh_draw_machine_try_run_command;
        lh_draw_command_t command;
        lh_draw_command_init_fill_rect(&command, &screen, colors[2]);
        lh_draw_machine_set_damage(&machine, &label);
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_RUN_COMMAND; ++r)
        {
            (lh_void) run(&machine, &command);
        }
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_run_command = 1U;
        }
        cycles_per_run_command = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_RUN_COMMAND;
    }

    /* 10. The play alone, inside one window: the HV counter alone, no frame
       counter, so no frame of the counter's lag can be in it. */
    {
        lh_bool_t (*volatile play)(lh_draw_machine_t *, const lh_byte_t *, lh_usize_t,
                                   const lh_math_rect_t *) = lh_draw_machine_try_play;
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        (lh_void) play(&machine, data, size, &label);
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_play_window = 1U;
        }
        cycles_play_window = hv_to_cycles(hv1) - hv_to_cycles(hv0);
        lines_play_window = lh_os_system_megadrive_vdp_get_vblank_phase(hv1) -
                            lh_os_system_megadrive_vdp_get_vblank_phase(hv0);
    }

    /* 10a. The same play from the line label.c starts its play at. Two stands
       report this play at different lengths — 57 lines in label.c, 71 here,
       which is not the beam and not the state the map is in, but what the
       compiler made of the play: in label.c the whole chain is inlined into
       `lh_draw_machine_play`, here the bricks are called out of line because
       the measurements above take their addresses. Started late, the play runs
       into the blank that follows the active display, and the level-6
       interrupt that keeps the frame counter runs inside it: the difference
       between this window and the one above is what crossing the start of a
       blank costs. */
    {
        lh_bool_t (*volatile play)(lh_draw_machine_t *, const lh_byte_t *, lh_usize_t,
                                   const lh_math_rect_t *) = lh_draw_machine_try_play;
        lh_megadrive_bench_beam_wait_beam_line(LABEL_START_LINE);
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        (lh_void) play(&machine, data, size, &label);
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        wrapped_play_window_label_line = lh_cast_static(lh_u32_t, frame_wrapped(hv0, hv1));
        cycles_play_window_label_line = elapsed_cycles(hv0, hv1);
        lines_play_window_label_line = elapsed_lines(hv0, hv1);
    }

    /* 11. The whole play with the flush, counted twice: the way label.c counted
       it before S3b (the count read at once after the wait, inside the lag),
       and from a count read once the blank has run two lines. */
    {
        lh_os_system_megadrive_vdp_wait_vblank_start();
        lh_u32_t f0 = lh_os_system_megadrive_frame_get_count();
        lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        lh_draw_machine_play(&machine, data, size, &label);
        lh_os_system_megadrive_draw_map_flush(&map_backend);
        lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        lh_u32_t f1 = lh_os_system_megadrive_frame_get_count();
        frames_play_as_stand = f1 - f0;
        lines_play_as_stand = lh_megadrive_bench_beam_elapsed_scanlines(f0, hv0, f1, hv1);
        end_phase = lh_os_system_megadrive_vdp_get_vblank_phase(hv1);

        lh_os_system_megadrive_vdp_wait_vblank_start();
        lh_os_system_megadrive_vdp_wait_vblank_phase(LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE);
        f0 = lh_os_system_megadrive_frame_get_count();
        hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        lh_draw_machine_play(&machine, data, size, &label);
        lh_os_system_megadrive_draw_map_flush(&map_backend);
        hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        f1 = lh_os_system_megadrive_frame_get_count();
        frames_play_settled = f1 - f0;
        lines_play_settled = lh_megadrive_bench_beam_elapsed_scanlines(f0, hv0, f1, hv1);
    }

    /* 12. The same scene recorded as one chunk: what the per-card shape buys,
       measured the same way as the play above. */
    {
        record_grid_one_chunk(&one_chunk, 5);
        const lh_byte_t *one_data = lh_array_get_begin(&one_chunk);
        const lh_usize_t one_size = lh_array_get_size(&one_chunk);

        lh_draw_reader_t reader;
        lh_draw_reader_init(&reader, one_data, one_size);
        lh_draw_chunk_header_t header;
        lh_usize_t chunks = 0U;
        lh_usize_t commands = 0U;
        lh_usize_t drawn_command_count = 0U;
        while (lh_draw_reader_try_read_chunk(&reader, &header))
        {
            const lh_bool_t draws =
                lh_math_rect_intersects(lh_draw_chunk_header_get_ink(&header), &label);
            ++chunks;
            lh_draw_command_t command;
            while (lh_draw_reader_try_read_command(&reader, &command))
            {
                ++commands;
                if (draws)
                {
                    ++drawn_command_count;
                }
            }
        }
        one_chunk_chunks = chunks;
        one_chunk_commands = commands;
        one_chunk_drawn_commands = drawn_command_count;

        lh_bool_t (*volatile play)(lh_draw_machine_t *, const lh_byte_t *, lh_usize_t,
                                   const lh_math_rect_t *) = lh_draw_machine_try_play;
        lh_megadrive_bench_beam_wait_vblank_end();
        const lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        (lh_void) play(&machine, one_data, one_size, &label);
        const lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_play_one_chunk = 1U;
        }
        cycles_play_one_chunk = hv_to_cycles(hv1) - hv_to_cycles(hv0);
        lines_play_one_chunk = lh_os_system_megadrive_vdp_get_vblank_phase(hv1) -
                               lh_os_system_megadrive_vdp_get_vblank_phase(hv0);
    }

    /* 13. The memory kernel's own move, at the shape the scroll by copy uses:
       3,968 bytes moved one cell row down inside a word-aligned map, so the
       backward overlapping word path. The forward overlapping shape — the same
       size moved one cell row up — is measured next to it, so that a change to
       the backward path cannot silently make the other shape slower. Each big
       move is one call, because one call of it takes more than a hundred lines
       of the 224 a window holds; the 512-byte backward move is repeated, for
       the per-word figure a single call of the big one rounds away. */
    {
        lh_ptr (*volatile move)(lh_ptr, const lh_ptr, lh_usize_t) = lh_memory_std_move;
        lh_byte_t *const map = aligned_at((lh_byte_t *)move_words, 0U);

        lh_megadrive_bench_beam_wait_vblank_end();
        lh_u16_t hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_MOVE; ++r)
        {
            (lh_void) move(map + MOVE_ROW_BYTES, map, MOVE_BYTES);
        }
        lh_u16_t hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_move_backward = 1U;
        }
        cycles_move_backward = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_MOVE;

        lh_megadrive_bench_beam_wait_vblank_end();
        hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_MOVE; ++r)
        {
            (lh_void) move(map, map + MOVE_ROW_BYTES, MOVE_BYTES);
        }
        hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_move_forward = 1U;
        }
        cycles_move_forward = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_MOVE;

        lh_megadrive_bench_beam_wait_vblank_end();
        hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
        for (lh_u32_t r = 0U; r < REPS_MOVE_SMALL; ++r)
        {
            (lh_void) move(map + MOVE_ROW_BYTES, map, MOVE_SMALL_BYTES);
        }
        hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
        if (window_wrapped(hv0, hv1))
        {
            wrapped_move_backward_small = 1U;
        }
        cycles_move_backward_small = (hv_to_cycles(hv1) - hv_to_cycles(hv0)) / REPS_MOVE_SMALL;
    }

    return 0;
}
