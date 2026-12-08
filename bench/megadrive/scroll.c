/**
 * @file scroll.c
 * @brief The second bench scene of docs/design/drawing.md section 9 on the
 *        Mega Drive: the cards scene scrolled by 8 pixels, measured against
 *        the un-scrolled frame, with the damage the scroll leaves computed by
 *        the stand itself.
 *
 * docs/design/megadrive.md, slice S6. Scrolling is the case where damage and
 * "what changed" become real, and the damage journal of docs/design/drawing.md
 * section 4 is not in the core yet, so the stand computes the journal and
 * reports its shape. Two lists are recorded by the scene entity's own
 * recorder (::lh_megadrive_bench_scene_record_cards — the stand carries no
 * copy of the card loop): the cards scene as it stands, and the same scene
 * recorded with a translate of 8 pixels around the cards, the cards' own
 * chunks unchanged. Eight pixels is one row of the map's 8 x 8 cells, so the
 * scrolled picture is the un-scrolled picture moved down by one cell row.
 *
 * The journal is taken from the lists themselves, not from the scene's
 * geometry: the stand walks each list with the reader
 * (lh/core/draw/reader.h) and keeps the ink of every chunk that draws — the
 * canvas measured that ink with the translate applied, which is what makes the
 * machine's skip test right for the moved picture. A chunk whose ink is the
 * same in both lists did not move (the background); a chunk whose ink differs
 * contributes the union of its old and its new ink, and the rectangles that
 * share area are merged the way a journal merges touching rectangles
 * (docs/design/drawing.md section 4). What is reported is the shape of that
 * journal: how many rectangles it comes to, how many cells they cover, and
 * whether that is more than half the screen — a journal that is full, or that
 * covers more than about half the screen, becomes one rectangle for the whole
 * frame.
 *
 * The machine takes one damage rectangle per play
 * (::lh_draw_machine_try_play), so a journal of several rectangles cannot be
 * handed to a single play. The stand therefore measures what one play can do —
 * the single rectangle that bounds the union, which is the damage the scroll
 * needs — and says what the journal behind it looks like. Four frames are
 * measured, each the way bench/megadrive/label.c and bench/megadrive/
 * fidelity.c measure theirs, the play and the flush apart and the two
 * together:
 *
 * - the un-scrolled frame over the whole screen: the reference;
 * - the scrolled frame over the union damage: what the scroll costs when the
 *   host plays only what changed;
 * - the scrolled frame over the whole screen: the control, what the same
 *   scroll costs when the whole frame is redrawn;
 * - the scroll by copy: the same scrolled picture reached without re-playing
 *   the scrolled list over what changed.
 *
 * The fourth frame is the scroll done by copy. The plane's map in RAM is the
 * picture, so a scroll of exactly one cell row is a move of its rows: every row
 * but the last is moved one row down by one call of the memory kernel
 * (::lh_memory_std_move), the play redraws only the strip the scroll exposes —
 * the screen's first row of cells, `320 x 8` pixels — and the flush sends the
 * whole map the way it always does. The picture it leaves has to be the
 * picture of the scrolled frame over the whole screen, cell for cell:
 * `cells_differing_copy` is that check, and `0` is its only good answer.
 *
 * The frame is run twice. The first run checks it and says how long its copy
 * and its play take, the two measured apart so that the snapshots between them
 * are in neither; that length is what the second run's start line is computed
 * from, so the play ends inside the blank the flush goes at once in. The second
 * run is the measurement: the copy, the play, the flush and the three together.
 * The reset both runs begin with — the un-scrolled picture put back in RAM and
 * in VRAM — is not part of any of them and is not timed.
 *
 * The picture is checked every time, the way bench/megadrive/compare.c checks
 * its own: the plane's map is read back from VRAM after each flush, so a flush
 * that does not arrive shows up as differing cells. `cells_differing_scroll` is
 * how many of the screen's 1120 cells the scroll changes — the frame at shift 0
 * against the frame at shift 8 — and `cells_differing_damage` is how many cells
 * the play over the union damage left different from the play over the whole
 * screen, which has to be `0`: a faster frame that draws something else is not
 * a result.
 *
 * A play of the whole scene does not fit in a frame, so it starts at the first
 * line of the active display and its flush waits for the blank after it. The
 * copy frame's copy and play are far shorter than a frame, so its second run
 * starts at the line that puts its end inside the blank
 * (::lh_megadrive_bench_beam_play_start_line) and its flush goes at once.
 * Every counter read that follows a wait for a blank start is taken two lines
 * into the blank (::lh_os_system_megadrive_frame_get_count needs the level-6
 * interrupt to have run); a play measured here starts in the active display,
 * where the counter is not behind the beam at all.
 *
 * The results stay in RAM for a debugger (scroll.gdb stops at `_halt`;
 * `volatile`, so link-time optimization keeps what only a debugger reads).
 */

#include <lh/core/bit/endian.h>
#include <lh/core/memory/heap.h>
#include <lh/core/memory/std.h>
#include <lh/os/system/megadrive/cram.h>
#include <lh/os/system/megadrive/frame.h>
#include <lh/os/system/megadrive/frame/host.h>
#include <lh/os/system/megadrive/vdp.h>

#include "beam.h"
#include "scene.h"

#define DMA_BUDGET 7168U
#define HEAP_BYTES 8192U

/* The plane's map: where the map path draws. */
#define PLANE_ADDRESS 0xC000U
/* The solid tiles: the first tiles of VRAM, so a cell of the map can name
   them. */
#define TILESET_ADDRESS 0x0000U

/* Pixels the scene is scrolled by: one row of the map's 8 x 8 cells. */
#define SCROLL_PIXELS 8

/* Lines a whole scene takes: it does not fit in a frame, so its play starts at
   the first line of the active display and its flush waits. */
#define SCENE_PLAY_LINES 4096U

/* The cells of the screen: 40 across, 28 down. */
#define SCREEN_CELLS (LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS * LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS)

/* The copy of the copy frame: a row of the plane's map is two bytes a cell,
   and every row but the last is moved one row down. */
#define COPY_ROW_BYTES (LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS * 2U)
#define COPY_BYTES (COPY_ROW_BYTES * (LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_ROWS - 1U))

/* Lines the copy frame's start line is asked for beyond the length its copy
   and its play were measured at. The flush takes its own sample of the beam
   three or four lines after the play ended — it asks for the blank's identity,
   for what the blank has left and for the run twice over — and the V counter
   repeats itself at lines 229..234 of the frame, which
   ::lh_os_system_megadrive_vdp_get_beam_line reads as 235..240. A play that
   ends after line 226 therefore leaves the flush reading past blank line 11,
   the last line a run of the whole map is taken at
   (::lh_os_system_megadrive_upload_get_latest_phase answers 11), and the flush
   waits for the next blank: measured, a play that ends at line 227 costs a
   frame. Ten lines put the end of the copy and the play at line 225, one line
   into the blank, and the flush then goes at once. */
#define COPY_FRAME_LINES_MARGIN 10U

/* Room for the inks of the chunks that draw, and for the journal's
   rectangles. A chunk beyond it is counted in `inks_overflow` / `journal_`
   `overflow` and its rectangle is dropped, never dropped in silence. */
#define CHUNK_CAPACITY 16U
#define JOURNAL_CAPACITY 16U

/* Where ::measure_frame leaves its readings. The first six are what it has
   always left; the next two are the copy of a frame that scrolls by copy, the
   next one the line its play started at, and the last two where its step left
   the frame, which is where the play starts. */
#define READING_FRAMES_PLAY 0U
#define READING_LINES_PLAY 1U
#define READING_FRAMES_FLUSH 2U
#define READING_LINES_FLUSH 3U
#define READING_FRAMES_MAP 4U
#define READING_LINES_MAP 5U
#define READING_FRAMES_COPY 6U
#define READING_LINES_COPY 7U
#define READING_START_LINE 8U
#define READING_STEP_FRAMES 9U
#define READING_STEP_HV 10U
#define READINGS 11U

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

/* The map path's plane's map in RAM, and the map read back from VRAM into
   it. */
lh_u16_t map_cells[LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS];
/* The solid tiles of the tileset. */
lh_u32_t solid_tiles[LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE / 4U];
/* The two lists come from here. */
lh_byte_t heap_buffer[HEAP_BYTES];

/* The screen's cells as each of the three frames left them. */
lh_u16_t cells_plain[SCREEN_CELLS];
lh_u16_t cells_union[SCREEN_CELLS];
lh_u16_t cells_full[SCREEN_CELLS];

/* The screen's cells of the copy frame: as the copy left them, as the strip's
   play left them, and as the map read back from VRAM holds them. */
lh_u16_t cells_copy_before[SCREEN_CELLS];
lh_u16_t cells_copy_after[SCREEN_CELLS];
lh_u16_t cells_copy[SCREEN_CELLS];

/* The ink of every chunk that draws, in each of the two lists, in the order
   the lists hold them. */
lh_math_rect_t inks_plain[CHUNK_CAPACITY];
lh_math_rect_t inks_scrolled[CHUNK_CAPACITY];
/* The journal: one rectangle per chunk that moved, merged afterwards. */
lh_math_rect_t journal[JOURNAL_CAPACITY];

/* The shape of the two lists. */
volatile lh_usize_t list_bytes_plain;
volatile lh_usize_t list_bytes_scrolled;
volatile lh_usize_t chunks_plain;
volatile lh_usize_t chunks_scrolled;
volatile lh_usize_t commands_plain;
volatile lh_usize_t commands_scrolled;
/* How many chunks draw in each list, and how many inks did not fit. */
volatile lh_usize_t inks_plain_count;
volatile lh_usize_t inks_scrolled_count;
volatile lh_usize_t inks_overflow;

/* The journal the scroll leaves. */
volatile lh_usize_t moved_chunks;
volatile lh_usize_t journal_rects;
volatile lh_usize_t journal_cells;
volatile lh_usize_t journal_exceeds_half;
volatile lh_usize_t journal_overflow;
/* The single rectangle that bounds the union: the damage one play takes. */
volatile lh_math_scalar_t union_damage_x;
volatile lh_math_scalar_t union_damage_y;
volatile lh_math_scalar_t union_damage_width;
volatile lh_math_scalar_t union_damage_height;

/* The un-scrolled frame over the whole screen. */
volatile lh_u32_t frames_plain_play;
volatile lh_u32_t lines_plain_play;
volatile lh_u32_t frames_plain_flush;
volatile lh_u32_t lines_plain_flush;
volatile lh_u32_t frames_plain_map;
volatile lh_u32_t lines_plain_map;

/* The scrolled frame over the union damage. */
volatile lh_u32_t frames_union_play;
volatile lh_u32_t lines_union_play;
volatile lh_u32_t frames_union_flush;
volatile lh_u32_t lines_union_flush;
volatile lh_u32_t frames_union_map;
volatile lh_u32_t lines_union_map;

/* The scrolled frame over the whole screen: the control. */
volatile lh_u32_t frames_full_play;
volatile lh_u32_t lines_full_play;
volatile lh_u32_t frames_full_flush;
volatile lh_u32_t lines_full_flush;
volatile lh_u32_t frames_full_map;
volatile lh_u32_t lines_full_map;

/* What the scroll changes, and what the union damage left out. */
volatile lh_usize_t cells_differing_scroll;
volatile lh_usize_t cells_differing_damage;
/* Bytes one flush sends. */
volatile lh_usize_t flush_bytes;

/* The strip the copy frame's play redraws: the damage one play takes. */
volatile lh_math_scalar_t strip_damage_x;
volatile lh_math_scalar_t strip_damage_y;
volatile lh_math_scalar_t strip_damage_width;
volatile lh_math_scalar_t strip_damage_height;

/* The copy frame: its copy, its play, its flush, and the three together. */
volatile lh_u32_t frames_copy_copy;
volatile lh_u32_t lines_copy_copy;
volatile lh_u32_t frames_copy_play;
volatile lh_u32_t lines_copy_play;
volatile lh_u32_t frames_copy_flush;
volatile lh_u32_t lines_copy_flush;
volatile lh_u32_t frames_copy_whole;
volatile lh_u32_t lines_copy_whole;
/* The scanlines the copy and the play took when the frame was checked, and
   the line of the frame its measurement starts at. */
volatile lh_u32_t copy_frame_lines;
volatile lh_u32_t copy_start_line;
/* Bytes the copy moved, and bytes the copy frame's flush sends. */
volatile lh_usize_t copy_bytes;
volatile lh_usize_t flush_bytes_copy;
/* What the copy frame's picture is against the full play of the scrolled
   list, and what its play wrote outside the strip. */
volatile lh_usize_t cells_differing_copy;
volatile lh_usize_t cells_written_outside_strip;

/* Read the plane's map back from VRAM into the map the map path drew: the
   same bytes it holds, so a check is of what the DMA put there. A cell is one
   word, so the map is read a cell at a time — what bench/megadrive/compare.c
   does. */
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

/* Keep the screen's cells as the map holds them now, row after row of the
   40 x 28 screen. */
lh_void
snapshot_cells(const lh_os_system_megadrive_draw_map_t *map_backend, lh_u16_t *out)
{
    const lh_byte_t *cells = lh_os_system_megadrive_draw_map_get_cells(map_backend);
    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            out[row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS + column] =
                lh_os_system_megadrive_draw_map_get_cell(
                    cells, row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS + column);
        }
    }
}

/* How many of the screen's cells @p a and @p b hold differently; both are
   snapshots of the same screen (::snapshot_cells). */
lh_usize_t
count_cells_differing(const lh_u16_t *a, const lh_u16_t *b)
{
    lh_usize_t differing = 0U;
    for (lh_usize_t at = 0U; at < SCREEN_CELLS; ++at)
    {
        if (a[at] != b[at])
        {
            ++differing;
        }
    }
    return differing;
}

/* How many of the screen's cells @p after holds differently from @p before
   outside the cells of @p cells — what a play that is given a damage of those
   cells wrote where it was told not to. Both are snapshots of the same screen
   (::snapshot_cells), and @p cells is a rectangle in cells, the way
   ::lh_os_system_megadrive_draw_map_try_get_cells answers it.
 *
 * @param before The screen's cells before the play; not owned.
 * @param after  The screen's cells after the play; not owned.
 * @param cells  The cells the play was allowed to write.
 * @return How many cells outside @p cells differ; `0` when the play kept to
 *         its damage.
 */
lh_usize_t
count_cells_differing_outside(const lh_u16_t *before, const lh_u16_t *after,
                              const lh_math_rect_t *cells)
{
    lh_usize_t differing = 0U;
    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            lh_math_point_t at;
            lh_math_point_init(&at, lh_cast_static(lh_math_scalar_t, column),
                               lh_cast_static(lh_math_scalar_t, row));
            if (lh_math_rect_contains_point(cells, at))
            {
                continue;
            }
            const lh_usize_t index = row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS + column;
            if (before[index] != after[index])
            {
                ++differing;
            }
        }
    }
    return differing;
}

/* Walk the stored list with the reader alone, the way bench/megadrive/probe.c
   walks it: count its chunks and their commands, and keep the ink of every
   chunk that draws something — a chunk whose ink is empty records a translate
   or a clip and no fill at all.
 *
 * @param data     The stored list; not owned.
 * @param size     Bytes of the list.
 * @param inks     Receives the ink of each chunk that draws, in list order;
 *                 room for ::CHUNK_CAPACITY rectangles.
 * @param chunks   Receives how many chunks the list holds, state chunks
 *                 included.
 * @param commands Receives how many commands the list holds.
 * @return How many inks were kept; a chunk that draws beyond
 *         ::CHUNK_CAPACITY is counted in `inks_overflow` and its ink dropped.
 */
lh_usize_t
collect_inks(const lh_byte_t *data, lh_usize_t size, lh_math_rect_t *inks, lh_usize_t *chunks,
             lh_usize_t *commands)
{
    lh_draw_reader_t reader;
    lh_draw_reader_init(&reader, data, size);
    lh_draw_chunk_header_t header;
    lh_usize_t kept = 0U;
    lh_usize_t chunk_count = 0U;
    lh_usize_t command_count = 0U;
    while (lh_draw_reader_try_read_chunk(&reader, &header))
    {
        const lh_math_rect_t *ink = lh_draw_chunk_header_get_ink(&header);
        if (!lh_math_rect_is_empty(ink))
        {
            if (kept >= CHUNK_CAPACITY)
            {
                ++inks_overflow;
            }
            else
            {
                lh_math_rect_copy(ink, &inks[kept]);
                ++kept;
            }
        }
        ++chunk_count;
        lh_draw_command_t command;
        while (lh_draw_reader_try_read_command(&reader, &command))
        {
            ++command_count;
        }
    }
    *chunks = chunk_count;
    *commands = command_count;
    return kept;
}

/* Merge every two rectangles of @p rects that share area, until none does: what
   a damage journal does to the rectangles it is given
   (docs/design/drawing.md, section 4). Two rectangles that only touch along an
   edge are left apart — ::lh_math_rect_intersects is the test, and it asks for
   shared area.
 *
 * @param rects The rectangles; they are merged in place, and the ones left
 *              are the first @p count of them.
 * @param count How many rectangles @p rects holds.
 * @return How many rectangles are left.
 */
lh_usize_t
merge_touching(lh_math_rect_t *rects, lh_usize_t count)
{
    lh_bool_t merged = lh_bool_true;
    while (merged)
    {
        merged = lh_bool_false;
        for (lh_usize_t i = 0U; i < count; ++i)
        {
            for (lh_usize_t j = i + 1U; j < count; ++j)
            {
                if (!lh_math_rect_intersects(&rects[i], &rects[j]))
                {
                    continue;
                }
                lh_math_rect_union(&rects[i], &rects[j], &rects[i]);
                lh_math_rect_copy(&rects[count - 1U], &rects[j]);
                --count;
                merged = lh_bool_true;
                break;
            }
            if (merged)
            {
                break;
            }
        }
    }
    return count;
}

/* What a frame does before it plays, when it does anything: ::measure_frame
   calls it between the wait for the start line and the play. */
typedef lh_void (*lh_megadrive_bench_frame_step_fn)(lh_os_system_megadrive_frame_host_t *host,
                                                    lh_u16_t *probe, lh_u32_t *out);

/* Move the plane's map's rows one cell row down, inside the map the host
   draws into: every row but the last is moved one row down by one call of the
   memory kernel, which takes overlapping ranges the way a copy of the original
   bytes to a place apart would.
 *
 * The cells are the map backend's own buffer, read through its level-1 getter
 * and written through its mutable one; the stand never names them itself. The
 * first row keeps what it held, and the play that follows paints it.
 *
 * @param map The map backend; its cells are moved in place.
 * @return How many bytes were moved: every row of the plane's map but its
 *         last, two bytes a cell.
 */
lh_usize_t
copy_map_rows_down(lh_os_system_megadrive_draw_map_t *map)
{
    const lh_ptr source = lh_os_system_megadrive_draw_map_get_cells(map);
    lh_ptr target = lh_ptr_add_by_offset(
        lh_void, lh_os_system_megadrive_draw_map_get_cells_mut(map), COPY_ROW_BYTES);
    lh_memory_std_move(target, source, COPY_BYTES);
    return COPY_BYTES;
}

/* What a frame that scrolls by copy does before it plays: the map's rows are
   moved down (::copy_map_rows_down), and the screen's cells are kept in
   @p probe when there is one, so that what the play writes outside the strip
   can be counted afterwards.
 *
 * The copy is timed on its own, and the snapshot is taken after its counters,
 * so the copy's reading holds the move alone. `copy_bytes` keeps how many bytes
 * were moved.
 *
 * @param host  The frame host; its map is drawn into.
 * @param probe The screen's cells to keep as the copy left them, or ::lh_null.
 * @param out   Receives the copy's readings: ::READING_FRAMES_COPY,
 *              ::READING_LINES_COPY, and where the copy left the frame,
 *              ::READING_STEP_FRAMES and ::READING_STEP_HV.
 */
lh_void
copy_step(lh_os_system_megadrive_frame_host_t *host, lh_u16_t *probe, lh_u32_t *out)
{
    const lh_u32_t copy_f0 = lh_os_system_megadrive_frame_get_count();
    const lh_u16_t copy_hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    copy_bytes = copy_map_rows_down(lh_os_system_megadrive_frame_host_get_map_mut(host));
    const lh_u16_t copy_hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    const lh_u32_t copy_f1 = lh_os_system_megadrive_frame_get_count();
    out[READING_FRAMES_COPY] = copy_f1 - copy_f0;
    out[READING_LINES_COPY] =
        lh_megadrive_bench_beam_elapsed_scanlines(copy_f0, copy_hv0, copy_f1, copy_hv1);
    if (!lh_ptr_is_null(probe))
    {
        snapshot_cells(lh_os_system_megadrive_frame_host_get_map(host), probe);
    }
    /* Where the play starts: after the snapshot, so that the play's own reading
       holds the play alone. */
    out[READING_STEP_FRAMES] = lh_os_system_megadrive_frame_get_count();
    out[READING_STEP_HV] = lh_os_system_megadrive_vdp_get_hv_counter();
}

/* One frame through the host, measured the way bench/megadrive/label.c and
   bench/megadrive/fidelity.c measure theirs: the play and the flush apart, and
   the two together. The beam is put at the line the play has to start at so
   that it ends by the last blank line at which the flush still goes at once
   (::lh_os_system_megadrive_upload_get_latest_phase); a play that does not fit
   starts at the first line of the active display and its flush waits.
 *
 * A frame that scrolls by copy has something to do before it plays, and @p step
 * is what it does: it is called between the wait for the start line and the
 * play, it keeps its own counters in @p out, and it may keep the screen's cells
 * in @p probe before the play starts. A frame that has nothing to do before it
 * plays passes ::lh_null for both, and then its play starts where the frame
 * starts.
 *
 * @param host       The frame host; its map is drawn into and sent.
 * @param list       The list to play; not owned.
 * @param damage     The region the frame redraws, in list coordinates.
 * @param play_lines Lines the frame takes before its flush.
 * @param step       What the frame does before it plays, or ::lh_null.
 * @param probe      Cells the step keeps before the play, or ::lh_null.
 * @param out        Receives ::READINGS readings, in the order
 *                   ::READING_FRAMES_PLAY, ::READING_LINES_PLAY,
 *                   ::READING_FRAMES_FLUSH, ::READING_LINES_FLUSH,
 *                   ::READING_FRAMES_MAP, ::READING_LINES_MAP,
 *                   ::READING_FRAMES_COPY, ::READING_LINES_COPY,
 *                   ::READING_START_LINE, ::READING_STEP_FRAMES,
 *                   ::READING_STEP_HV.
 */
lh_void
measure_frame(lh_os_system_megadrive_frame_host_t *host, const lh_array_t *list,
              const lh_math_rect_t *damage, lh_u32_t play_lines,
              lh_megadrive_bench_frame_step_fn step, lh_u16_t *probe, lh_u32_t *out)
{
    const lh_u32_t latest_phase = lh_os_system_megadrive_upload_get_latest_phase(
        lh_os_system_megadrive_draw_map_get_upload(lh_os_system_megadrive_frame_host_get_map(host)),
        lh_os_system_megadrive_frame_host_get_flush_bytes(host));
    const lh_u32_t start_line = lh_megadrive_bench_beam_play_start_line(play_lines, latest_phase);
    out[READING_START_LINE] = start_line;
    lh_megadrive_bench_beam_wait_beam_line(start_line);

    /* The frame starts here, and a frame that has nothing to do before it
       plays plays at once. */
    const lh_u32_t frame_f0 = lh_os_system_megadrive_frame_get_count();
    const lh_u16_t frame_hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_u32_t play_f0 = frame_f0;
    lh_u16_t play_hv0 = frame_hv0;
    if (!lh_ptr_is_null(step))
    {
        step(host, probe, out);
        play_f0 = out[READING_STEP_FRAMES];
        play_hv0 = out[READING_STEP_HV];
    }

    /* The machine into the map's cells, through the palette converter. */
    lh_os_system_megadrive_frame_host_play(host, lh_array_get_begin(list), lh_array_get_size(list),
                                           damage);
    const lh_u16_t play_hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    const lh_u32_t play_f1 = lh_os_system_megadrive_frame_get_count();

    /* The flush: the whole map by DMA, and any wait for a blank. */
    lh_os_system_megadrive_frame_host_flush(host);
    const lh_u16_t flush_hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    const lh_u32_t flush_f1 = lh_os_system_megadrive_frame_get_count();

    out[READING_FRAMES_PLAY] = play_f1 - play_f0;
    out[READING_LINES_PLAY] =
        lh_megadrive_bench_beam_elapsed_scanlines(play_f0, play_hv0, play_f1, play_hv1);
    out[READING_FRAMES_FLUSH] = flush_f1 - play_f1;
    out[READING_LINES_FLUSH] =
        lh_megadrive_bench_beam_elapsed_scanlines(play_f1, play_hv1, flush_f1, flush_hv1);
    out[READING_FRAMES_MAP] = flush_f1 - frame_f0;
    out[READING_LINES_MAP] =
        lh_megadrive_bench_beam_elapsed_scanlines(frame_f0, frame_hv0, flush_f1, flush_hv1);
}

int
main(lh_void)
{
    lh_megadrive_bench_scene_set_up_screen(colors);
    lh_os_system_megadrive_frame_enable();

    lh_memory_heap_t heap;
    lh_memory_heap_init(&heap, heap_buffer, sizeof(heap_buffer));
    lh_memory_allocator_t allocator;
    lh_memory_heap_init_allocator(&heap, &allocator);

    /* The two lists: the scene as it stands, and the same scene scrolled by
       8 pixels — one cell row. */
    lh_array_t list_plain;
    lh_array_init_by(&list_plain, 1U, &allocator);
    lh_array_reserve(&list_plain, 1024U);
    lh_megadrive_bench_scene_record_cards(&list_plain, colors, titles, -1, 0);
    lh_array_t list_scrolled;
    lh_array_init_by(&list_scrolled, 1U, &allocator);
    lh_array_reserve(&list_scrolled, 1024U);
    lh_megadrive_bench_scene_record_cards(&list_scrolled, colors, titles, -1, SCROLL_PIXELS);

    /* The map path: the solid tiles the cells name, and the plane's map in
       RAM. */
    lh_os_system_megadrive_tileset_t tileset;
    lh_os_system_megadrive_tileset_init(&tileset, (lh_byte_t *)solid_tiles,
                                        LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE, TILESET_ADDRESS,
                                        DMA_BUDGET);
    lh_os_system_megadrive_tileset_build(&tileset);
    lh_os_system_megadrive_tileset_send(&tileset);
    /* The frame host owns the whole chain: the map backend, the table of its
       slots, the palette, the converter, the table of the converter's slots
       and the machine. The frame enters the map backend directly: machine ->
       converter (palette: colour -> index) -> map backend. */
    lh_os_system_megadrive_frame_host_t host;
    lh_os_system_megadrive_frame_host_init(
        &host, (lh_byte_t *)map_cells, LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS, PLANE_ADDRESS,
        &tileset, colors, LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS, DMA_BUDGET);

    const lh_math_rect_t screen = lh_megadrive_bench_scene_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

    /* The shape of the two lists, and the inks of the chunks that draw. */
    list_bytes_plain = lh_array_get_size(&list_plain);
    list_bytes_scrolled = lh_array_get_size(&list_scrolled);
    lh_usize_t chunks = 0U;
    lh_usize_t commands = 0U;
    inks_plain_count = collect_inks(lh_array_get_begin(&list_plain), list_bytes_plain, inks_plain,
                                    &chunks, &commands);
    chunks_plain = chunks;
    commands_plain = commands;
    inks_scrolled_count = collect_inks(lh_array_get_begin(&list_scrolled), list_bytes_scrolled,
                                       inks_scrolled, &chunks, &commands);
    chunks_scrolled = chunks;
    commands_scrolled = commands;

    /* The journal: a chunk whose ink is the same in both lists did not move; a
       chunk whose ink differs contributes the union of its old and its new
       ink. */
    const lh_usize_t pairs = lh_math_min(inks_plain_count, inks_scrolled_count);
    lh_usize_t moved = 0U;
    for (lh_usize_t i = 0U; i < pairs; ++i)
    {
        if (lh_math_rect_equals(&inks_plain[i], &inks_scrolled[i]))
        {
            continue;
        }
        if (moved >= JOURNAL_CAPACITY)
        {
            ++journal_overflow;
            continue;
        }
        lh_math_rect_union(&inks_plain[i], &inks_scrolled[i], &journal[moved]);
        ++moved;
    }
    moved_chunks = moved;
    journal_rects = merge_touching(journal, moved);

    /* What the journal covers, in cells: every rectangle rounded out to whole
       cells and cut to the screen, the way the map backend rounds a damage
       (::lh_os_system_megadrive_draw_map_try_get_cells). The rectangles do not
       share a cell, so the sum is the area the journal really is. */
    lh_usize_t cells = 0U;
    for (lh_usize_t i = 0U; i < journal_rects; ++i)
    {
        lh_math_rect_t journal_cells_rect;
        if (lh_os_system_megadrive_draw_map_try_get_cells(&journal[i], &journal_cells_rect))
        {
            cells += lh_cast_static(lh_usize_t, lh_math_rect_get_width(&journal_cells_rect) *
                                                    lh_math_rect_get_height(&journal_cells_rect));
        }
    }
    journal_cells = cells;
    journal_exceeds_half = lh_cast_static(lh_usize_t, cells > SCREEN_CELLS / 2U);

    /* The single rectangle that bounds the union: what one play can take as
       its damage. */
    lh_math_rect_t union_damage;
    lh_math_rect_init_empty(&union_damage);
    for (lh_usize_t i = 0U; i < journal_rects; ++i)
    {
        lh_math_rect_union(&union_damage, &journal[i], &union_damage);
    }
    union_damage_x = lh_math_rect_get_x(&union_damage);
    union_damage_y = lh_math_rect_get_y(&union_damage);
    union_damage_width = lh_math_rect_get_width(&union_damage);
    union_damage_height = lh_math_rect_get_height(&union_damage);

    /* The un-scrolled frame over the whole screen: the reference. */
    lh_u32_t readings[READINGS];
    measure_frame(&host, &list_plain, &screen, SCENE_PLAY_LINES, lh_null, lh_null, readings);
    frames_plain_play = readings[READING_FRAMES_PLAY];
    lines_plain_play = readings[READING_LINES_PLAY];
    frames_plain_flush = readings[READING_FRAMES_FLUSH];
    lines_plain_flush = readings[READING_LINES_FLUSH];
    frames_plain_map = readings[READING_FRAMES_MAP];
    lines_plain_map = readings[READING_LINES_MAP];
    read_back_map();
    snapshot_cells(lh_os_system_megadrive_frame_host_get_map(&host), cells_plain);

    /* The scrolled frame over the union damage: the play writes only what the
       scroll changed, on top of the picture the reference left. */
    measure_frame(&host, &list_scrolled, &union_damage, SCENE_PLAY_LINES, lh_null, lh_null,
                  readings);
    frames_union_play = readings[READING_FRAMES_PLAY];
    lines_union_play = readings[READING_LINES_PLAY];
    frames_union_flush = readings[READING_FRAMES_FLUSH];
    lines_union_flush = readings[READING_LINES_FLUSH];
    frames_union_map = readings[READING_FRAMES_MAP];
    lines_union_map = readings[READING_LINES_MAP];
    read_back_map();
    snapshot_cells(lh_os_system_megadrive_frame_host_get_map(&host), cells_union);

    /* The same scrolled frame over the whole screen: the control. */
    measure_frame(&host, &list_scrolled, &screen, SCENE_PLAY_LINES, lh_null, lh_null, readings);
    frames_full_play = readings[READING_FRAMES_PLAY];
    lines_full_play = readings[READING_LINES_PLAY];
    frames_full_flush = readings[READING_FRAMES_FLUSH];
    lines_full_flush = readings[READING_LINES_FLUSH];
    frames_full_map = readings[READING_FRAMES_MAP];
    lines_full_map = readings[READING_LINES_MAP];
    read_back_map();
    snapshot_cells(lh_os_system_megadrive_frame_host_get_map(&host), cells_full);

    /* What the scroll changes, and what the union damage left out: `0`. */
    cells_differing_scroll = count_cells_differing(cells_plain, cells_full);
    cells_differing_damage = count_cells_differing(cells_union, cells_full);
    flush_bytes = lh_os_system_megadrive_frame_host_get_flush_bytes(&host);

    /* The copy frame: the scroll by copy. Its play redraws only the strip the
       scroll exposes — the screen's first row of cells. The frame is run
       twice: the first run checks it and says how long its copy and its play
       take, and the second run measures it from the line that puts the end of
       the two inside the blank its flush goes at once in. The un-scrolled
       frame over the whole screen is what both runs start from, and it is not
       part of either. */
    const lh_math_rect_t strip = lh_megadrive_bench_scene_rect(0, 0, SCREEN_WIDTH, SCROLL_PIXELS);
    strip_damage_x = lh_math_rect_get_x(&strip);
    strip_damage_y = lh_math_rect_get_y(&strip);
    strip_damage_width = lh_math_rect_get_width(&strip);
    strip_damage_height = lh_math_rect_get_height(&strip);
    lh_math_rect_t strip_cells;
    lh_math_rect_init_empty(&strip_cells);
    lh_os_system_megadrive_draw_map_try_get_cells(&strip, &strip_cells);

    measure_frame(&host, &list_plain, &screen, SCENE_PLAY_LINES, lh_null, lh_null, readings);
    lh_u32_t check_readings[READINGS];
    measure_frame(&host, &list_scrolled, &strip, SCENE_PLAY_LINES, copy_step, cells_copy_before,
                  check_readings);
    snapshot_cells(lh_os_system_megadrive_frame_host_get_map(&host), cells_copy_after);
    cells_written_outside_strip =
        count_cells_differing_outside(cells_copy_before, cells_copy_after, &strip_cells);
    copy_frame_lines = check_readings[READING_LINES_COPY] + check_readings[READING_LINES_PLAY];

    /* The frame itself, started at the line that puts the end of its copy and
       its play inside the blank its flush goes at once in. */
    measure_frame(&host, &list_plain, &screen, SCENE_PLAY_LINES, lh_null, lh_null, readings);
    lh_u32_t copy_readings[READINGS];
    measure_frame(&host, &list_scrolled, &strip, copy_frame_lines + COPY_FRAME_LINES_MARGIN,
                  copy_step, lh_null, copy_readings);
    frames_copy_copy = copy_readings[READING_FRAMES_COPY];
    lines_copy_copy = copy_readings[READING_LINES_COPY];
    frames_copy_play = copy_readings[READING_FRAMES_PLAY];
    lines_copy_play = copy_readings[READING_LINES_PLAY];
    frames_copy_flush = copy_readings[READING_FRAMES_FLUSH];
    lines_copy_flush = copy_readings[READING_LINES_FLUSH];
    frames_copy_whole = copy_readings[READING_FRAMES_MAP];
    lines_copy_whole = copy_readings[READING_LINES_MAP];
    copy_start_line = copy_readings[READING_START_LINE];
    read_back_map();
    snapshot_cells(lh_os_system_megadrive_frame_host_get_map(&host), cells_copy);
    cells_differing_copy = count_cells_differing(cells_copy, cells_full);
    flush_bytes_copy = lh_os_system_megadrive_frame_host_get_flush_bytes(&host);

    /* Back in crt0.s, which stops at _halt: a debugger breaks there. */
    return 0;
}
