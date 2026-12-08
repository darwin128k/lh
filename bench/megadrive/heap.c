/**
 * @file heap.c
 * @brief What a whole frame of the cards scene costs when every buffer it needs
 *        comes from one ::lh_memory_heap_t over one static arena: the room each
 *        item takes, what the canvas's recording allocates, what the frame costs
 *        and whether the picture is still the one bench/megadrive/compare.c
 *        checks.
 *
 * docs/design/megadrive.md, slice S7. The question the slice asks is whether the
 * room of section 2 — 64 KB of RAM, 64 KB of VRAM, no frame buffer — is enough
 * for a real screen, and this stand answers it with a frame whose memory is
 * taken the way a program's memory is taken: from a heap, not from arrays the
 * linker placed. The plane's map in RAM, the tileset's buffer, the frame host
 * itself and the display list's array all come from one
 * ::lh_memory_heap_t over one arena, and nothing a frame needs is a static array
 * of its own. The only static buffer in the stand is the arena.
 *
 * What is reported, all of it left in RAM for a debugger (heap.gdb stops at
 * `_halt`; `volatile`, so link-time optimization keeps what only a debugger
 * reads):
 *
 * - the room: `arena_bytes`, and the heap's `heap_total`, `heap_used` and
 *   `heap_free` once the frame is set up. What the stand takes outside the arena
 *   — its other statics and the stack — is not in RAM: it is read from the
 *   linker (`m68k-elf-size`, the map file), because it is the linker's answer
 *   and not the program's;
 * - each item: `item_bytes_map`, `item_bytes_tileset`, `item_bytes_host` and
 *   `item_bytes_list`, each the growth of the heap's used size across that one
 *   allocation, so a block's header and its rounding are part of the number.
 *   `items_bytes` is their sum, `payload_bytes` is what the four asked for, and
 *   `heap_overhead` is what the heap charges for holding them
 *   (`heap_used - payload_bytes`);
 * - the recording: `allocations` and `reallocations`, counted by this stand's own
 *   allocator callbacks (::counting_alloc, ::counting_realloc) which do nothing
 *   but count and delegate to ::lh_memory_heap_allocator_alloc and
 *   ::lh_memory_heap_allocator_realloc — the heap itself is not touched — and
 *   `list_size`, the bytes the recorded list ends at;
 * - the frame: `frames_play` / `lines_play`, `frames_flush` / `lines_flush` and
 *   `frames_frame` / `lines_frame`, measured the way bench/megadrive/fidelity.c
 *   and bench/megadrive/scroll.c measure theirs;
 * - the picture: `cells_differing`, how many of the screen's 1120 cells, read
 *   back from VRAM after the flush, differ from
 *   ::lh_megadrive_bench_cards_expected — the frozen table bench/megadrive/
 *   compare.c checks its own cards phase against. A frame that is cheap because
 *   it draws something else is not a result;
 * - the stack: `stack_paint_bytes`, how much of the free stack was painted,
 *   `stack_low_water_bytes`, how deep into it the stand really went, and
 *   `stack_room_bytes`, how much of it was never touched. The linker does not
 *   size a stack — `crt0.s` starts it at the top of RAM and it grows down — so
 *   the room above `.bss' that the arena's size was chosen against is measured
 *   here instead of assumed. ::paint_stack paints it with a pattern before
 *   anything else runs on it, and ::read_stack_low_water reads it back at the
 *   very end.
 *
 * The list is recorded into an array that starts empty and grows the way the
 * canvas grows it: the stands that reserve 1024 bytes up front hide what the
 * recording really allocates, and that is one of the numbers this slice asks
 * for. The array is the last thing taken from the heap, so its growth is the
 * growth of the last block and the heap can grow it in place.
 *
 * The play of the whole scene does not fit in a frame, so it starts at the first
 * line of the active display and its flush waits for the blank after it — the
 * same shape bench/megadrive/fidelity.c measures, so the two stands' numbers can
 * be put next to each other.
 */

#include <lh/core/attribute/no_inline.h>
#include <lh/core/bit/endian.h>
#include <lh/core/memory/heap.h>
#include <lh/core/memory/std.h>
#include <lh/core/memory/word.h>
#include <lh/os/system/megadrive/cram.h>
#include <lh/os/system/megadrive/frame.h>
#include <lh/os/system/megadrive/frame/host.h>
#include <lh/os/system/megadrive/tiles.h>
#include <lh/os/system/megadrive/vdp.h>

#include "beam.h"
#include "cards_expected.h"
#include "scene.h"

#define DMA_BUDGET 7168U

/* The arena the heap manages: the one static buffer of the stand, and every
   buffer a frame needs comes out of it. The machine's RAM is 64 KB and the
   linker put an arena of 64 KB there with the stand's other statics and refused
   it — `.bss' will not fit in region `ram', overflowed by 166 bytes — so the
   arena is 56 KB: the stand's other statics are those 166 bytes and the 8,026
   bytes above `.bss' are left to the stack, which the linker does not size:
   crt0.s starts it at the top of RAM and it grows down. */
#define ARENA_BYTES 57344U

/* The free stack, painted so that what it really uses can be read back: the
   linker does not size a stack, and the room above `.bss' is what the arena
   was sized against. */
#define STACK_PAINT_BYTE 0xA5U
#define STACK_PAINT_WORD 0xA5A5A5A5U
/* Bytes left untouched at each end of the painted range: below the address the
   paint is measured from, for the frames of the painting call itself, and above
   the arena, so that a paint can never reach it. */
#define STACK_PAINT_MARGIN 256U

/* The plane's map: where the map path draws. */
#define PLANE_ADDRESS 0xC000U
/* The solid tiles: the first tiles of VRAM, so a cell of the map can name
   them. */
#define TILESET_ADDRESS 0x0000U

/* Lines a whole scene takes: it does not fit in a frame, so its play starts at
   the first line of the active display and its flush waits. */
#define SCENE_PLAY_LINES 4096U

/* Bytes of the plane's map in RAM: two bytes a cell
   (lh/os/system/megadrive/draw/map.h). */
#define MAP_BYTES (LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS * 2U)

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

/* The one static buffer of the stand: the heap's arena. */
lh_byte_t arena[ARENA_BYTES];

/* The room. */
volatile lh_usize_t arena_bytes;
volatile lh_usize_t heap_total;
volatile lh_usize_t heap_used;
volatile lh_usize_t heap_free;

/* What each item took from the heap, and what the heap charges for holding
   them. */
volatile lh_usize_t item_bytes_map;
volatile lh_usize_t item_bytes_tileset;
volatile lh_usize_t item_bytes_host;
volatile lh_usize_t item_bytes_list;
volatile lh_usize_t items_bytes;
volatile lh_usize_t payload_bytes;
volatile lh_usize_t heap_overhead;

/* What the recording did, and how many tiles the room that is left would
   hold. */
volatile lh_usize_t allocations;
volatile lh_usize_t reallocations;
volatile lh_usize_t list_size;
volatile lh_usize_t list_capacity;
volatile lh_usize_t tiles_room;

/* What the frame costs: the play, the flush, and the two together. */
volatile lh_u32_t frames_play;
volatile lh_u32_t lines_play;
volatile lh_u32_t frames_flush;
volatile lh_u32_t lines_flush;
volatile lh_u32_t frames_frame;
volatile lh_u32_t lines_frame;

/* What the picture is against the expectation, and where the first cell that
   differs is. */
volatile lh_usize_t cells_differing;
volatile lh_usize_t diag_column;
volatile lh_usize_t diag_row;
volatile lh_u16_t diag_cell;
volatile lh_u16_t diag_expected;

/* The stack: how much of the free stack was painted, how deep into it the stand
   really went (the low-water mark, counted down from the top of the painted
   range), and how much of it was never touched. */
volatile lh_usize_t stack_paint_bytes;
volatile lh_usize_t stack_low_water_bytes;
volatile lh_usize_t stack_room_bytes;

/* The painted range itself, for ::read_stack_low_water. */
lh_byte_t *stack_paint_bottom;
lh_byte_t *stack_paint_top;

/**
 * @brief Paint the free stack below this call's own frame with a pattern, so
 *        that how deep the stand's stack really goes can be read back at the end.
 *
 * The linker does not size a stack: `crt0.s` starts it at the top of RAM and it
 * grows down, so what lies between the arena and the running frame is room
 * nobody measured. This paints it with ::STACK_PAINT_BYTE through
 * ::lh_memory_std_set, from just above the arena up to just below the address
 * of one of this call's own locals — the stack can only grow down from there, so
 * whatever is written below that address during the run is a frame the stand
 * took, and what still holds the pattern is room it never used.
 *
 * Both ends are rounded to a word, so that ::read_stack_low_water can walk the
 * range with ::lh_memory_word_load. The low end is bounded at run time by
 * `arena + sizeof(arena)` plus ::STACK_PAINT_MARGIN, so the paint can never
 * reach the arena however the linker placed the statics, and a range that the
 * two bounds leave empty paints nothing and reports `0`.
 *
 * Called as a call of its own — ::LH_ATTRIBUTE_NO_INLINE, and not inlined into
 * `main` — so that its local is in a frame below `main`'s: inlined, it could sit
 * anywhere in `main`'s frame and the paint would run over it.
 */
LH_ATTRIBUTE_NO_INLINE
lh_void
paint_stack(lh_void)
{
    lh_byte_t marker;

    stack_paint_top = lh_ptr_align_down(lh_byte_t, &marker - STACK_PAINT_MARGIN, sizeof(lh_u32_t));
    stack_paint_bottom =
        lh_ptr_align_up(lh_byte_t, arena + sizeof(arena) + STACK_PAINT_MARGIN, sizeof(lh_u32_t));

    if (lh_ptr_to_uaddr(stack_paint_top) <= lh_ptr_to_uaddr(stack_paint_bottom))
    {
        stack_paint_bytes = 0U;
        return;
    }

    stack_paint_bytes = lh_ptr_udiff(stack_paint_top, stack_paint_bottom);
    lh_memory_std_set(stack_paint_bottom, STACK_PAINT_BYTE, stack_paint_bytes);
}

/**
 * @brief Read the painted stack back and report how deep it went.
 *
 * Walks upward from the lowest painted address to the first word that no longer
 * holds ::STACK_PAINT_WORD: that word is the deepest the stack reached, and
 * everything below it is room the stand never used. Reported as
 * `stack_low_water_bytes` (the distance from the top of the painted range down
 * to it — the depth the stack went to) and `stack_room_bytes` (the distance
 * from it down to the bottom of the painted range — the room that is left).
 *
 * Reads only; nothing is written, so it may be called at the very end of the
 * run, after everything that took a frame has returned. ::LH_ATTRIBUTE_NO_INLINE
 * keeps it out of `main`'s body, so that what `main` compiles to around the
 * frames it measures does not change with it.
 */
LH_ATTRIBUTE_NO_INLINE
lh_void
read_stack_low_water(lh_void)
{
    lh_byte_t *at = stack_paint_bottom;

    while (at < stack_paint_top &&
           lh_memory_word_load(at) == lh_cast_static(lh_usize_t, STACK_PAINT_WORD))
    {
        at += sizeof(lh_u32_t);
    }

    stack_low_water_bytes = lh_ptr_udiff(stack_paint_top, at);
    stack_room_bytes = lh_ptr_udiff(at, stack_paint_bottom);
}

/**
 * @brief The list's allocation callback: ::lh_memory_heap_allocator_alloc, and
 *        one more allocation counted.
 *
 * The stand's own callback, so the heap is not changed for a measurement: it
 * counts the call in `allocations` and hands the work to the heap's own adapter.
 *
 * @param self The allocator's context, the ::lh_memory_heap_t; not owned.
 * @param size Bytes of payload the caller asks for.
 * @return The payload ::lh_memory_heap_allocator_alloc answers: the block, or
 *         ::lh_null when the heap has no room for it.
 */
lh_ptr
counting_alloc(lh_self_ptr self, lh_usize_t size)
{
    ++allocations;
    return lh_memory_heap_allocator_alloc(self, size);
}

/**
 * @brief The list's deallocation callback: ::lh_memory_heap_allocator_dealloc.
 *
 * Nothing is counted: the recording this stand measures releases nothing.
 *
 * @param self The allocator's context, the ::lh_memory_heap_t; not owned.
 * @param ptr  The payload to release, or ::lh_null.
 */
lh_void
counting_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    lh_memory_heap_allocator_dealloc(self, ptr);
}

/**
 * @brief The list's reallocation callback: ::lh_memory_heap_allocator_realloc,
 *        and one more reallocation counted.
 *
 * The array grows by resizing its block, so this is the callback the canvas's
 * growth goes through once the array has a block.
 *
 * @param self     The allocator's context, the ::lh_memory_heap_t; not owned.
 * @param ptr      The block to resize, or ::lh_null for a first allocation.
 * @param old_size Bytes the block held; ignored by the heap, which keeps the
 *                 size in the block's header.
 * @param new_size Bytes the caller asks for.
 * @return The payload ::lh_memory_heap_allocator_realloc answers: the resized
 *         block, or ::lh_null when it could not be resized.
 */
lh_ptr
counting_realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size, lh_usize_t new_size)
{
    ++reallocations;
    return lh_memory_heap_allocator_realloc(self, ptr, old_size, new_size);
}

/**
 * @brief Take @p size bytes from @p heap and keep what that cost the heap.
 *
 * The cost is the growth of the heap's used size across the allocation
 * (::lh_memory_heap_get_used_size), so the block's header and the rounding of
 * its size are part of the number — what an item really takes from an arena.
 *
 * @param heap  The heap to take from; not owned; must have room for @p size.
 * @param size  Bytes of payload asked for.
 * @param taken Receives the bytes the heap's used size grew by; not null.
 * @return The payload, owned by the caller until it is released to @p heap;
 *         never ::lh_null, because ::lh_memory_heap_alloc is the checked form.
 */
lh_byte_t *
take_block(lh_memory_heap_t *heap, lh_usize_t size, volatile lh_usize_t *taken)
{
    const lh_usize_t before = lh_memory_heap_get_used_size(heap);
    lh_byte_t *block = lh_ptr_rcast(lh_byte_t, lh_memory_heap_alloc(heap, size));
    *taken = lh_memory_heap_get_used_size(heap) - before;
    return block;
}

/**
 * @brief Read the plane's map back from VRAM into the map the host draws into:
 *        the same bytes it holds, so a check is of what the DMA put there.
 *
 * A cell is one word, so the map is read a cell at a time — what
 * bench/megadrive/compare.c does. The cells are the map backend's own buffer,
 * reached through its level-1 getter.
 *
 * @param host The frame host whose map is read back; not owned.
 */
lh_void
read_back_map(lh_os_system_megadrive_frame_host_t *host)
{
    lh_byte_t *cells = lh_os_system_megadrive_draw_map_get_cells_mut(
        lh_os_system_megadrive_frame_host_get_map_mut(host));
    lh_os_system_megadrive_vdp_write_command(
        lh_os_system_megadrive_vdp_get_vram_read_command(PLANE_ADDRESS));
    for (lh_usize_t cell = 0U; cell < LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS; ++cell)
    {
        const lh_u16_t word = lh_os_system_megadrive_vdp_read_data();
        lh_bit_pack_be16(word, cells + cell * 2U);
    }
}

/**
 * @brief How many of the screen's cells, read back from VRAM, differ from
 *        ::lh_megadrive_bench_cards_expected: `0` when the frame drew what it
 *        should.
 *
 * The first cell that differs is left in `diag_column`, `diag_row`,
 * `diag_cell` and `diag_expected`, where to look when one does.
 *
 * @param cells The plane's map in RAM, two bytes a cell, aligned to two bytes;
 *              not owned.
 * @return How many of the screen's cells differ from the expectation.
 */
lh_usize_t
count_differing(const lh_byte_t *cells)
{
    lh_usize_t differing = 0U;
    for (lh_usize_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS; ++row)
    {
        for (lh_usize_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS; ++column)
        {
            const lh_usize_t at = row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS + column;
            const lh_u16_t cell = lh_os_system_megadrive_draw_map_get_cell(
                cells, row * LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS + column);
            if (cell != lh_megadrive_bench_cards_expected[at])
            {
                ++differing;
                if (differing == 1U)
                {
                    diag_column = column;
                    diag_row = row;
                    diag_cell = cell;
                    diag_expected = lh_megadrive_bench_cards_expected[at];
                }
            }
        }
    }
    return differing;
}

int
main(lh_void)
{
    /* The free stack, painted before anything else runs on it: the vertical
       blank interrupt is enabled a moment later and takes its frames on the same
       stack, so its depth is inside the number for every frame it takes while
       the stand's own work is running. */
    paint_stack();

    lh_megadrive_bench_scene_set_up_screen(colors);
    lh_os_system_megadrive_frame_enable();

    /* One heap over one arena: everything a frame needs comes from here. */
    lh_memory_heap_t heap;
    lh_memory_heap_init(&heap, arena, sizeof(arena));
    arena_bytes = sizeof(arena);

    /* The list's allocator: the heap, through callbacks that count. The
       allocator's context is the heap, which outlives every block the array
       takes. */
    lh_memory_allocator_t allocator;
    lh_memory_allocator_init(&allocator, counting_alloc, counting_dealloc);
    lh_memory_allocator_set_realloc_cb(&allocator, counting_realloc);
    lh_memory_allocator_set_context(&allocator, &heap);

    /* The plane's map in RAM, and the tiles its cells name. */
    lh_byte_t *cells = take_block(&heap, MAP_BYTES, &item_bytes_map);
    lh_byte_t *tiles = take_block(&heap, LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE, &item_bytes_tileset);

    /* The frame host, taken from the heap like everything else: it stays where
       it is set up, which is all the chain inside it asks for. */
    lh_os_system_megadrive_frame_host_t *host = lh_ptr_rcast(
        lh_os_system_megadrive_frame_host_t,
        take_block(&heap, sizeof(lh_os_system_megadrive_frame_host_t), &item_bytes_host));

    lh_os_system_megadrive_tileset_t tileset;
    lh_os_system_megadrive_tileset_init(&tileset, tiles, LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE,
                                        TILESET_ADDRESS, DMA_BUDGET);
    lh_os_system_megadrive_tileset_build(&tileset);
    lh_os_system_megadrive_tileset_send(&tileset);

    /* The frame host owns the whole chain: the map backend, the table of its
       slots, the palette, the converter, the table of the converter's slots
       and the machine. The frame enters the map backend directly: machine ->
       converter (palette: colour -> index) -> map backend. */
    lh_os_system_megadrive_frame_host_init(host, cells, LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS,
                                           PLANE_ADDRESS, &tileset, colors,
                                           LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS, DMA_BUDGET);

    /* The list, recorded into an array that starts empty: the canvas grows it,
       and the counters say how it grew. Nothing else goes through this
       allocator, so the counts are the recording's own. */
    lh_array_t list;
    lh_array_init_by(&list, 1U, &allocator);
    const lh_usize_t used_before_list = lh_memory_heap_get_used_size(&heap);
    lh_megadrive_bench_scene_record_cards(&list, colors, titles, -1, 0);
    item_bytes_list = lh_memory_heap_get_used_size(&heap) - used_before_list;
    list_size = lh_array_get_size(&list);
    list_capacity = lh_array_get_capacity(&list) * lh_array_get_type_size(&list);

    /* The room, once the frame is set up: what the heap holds, what the four
       items took, what they asked for, and what the heap charges for holding
       them. */
    heap_total = lh_memory_heap_get_total_size(&heap);
    heap_used = lh_memory_heap_get_used_size(&heap);
    heap_free = lh_memory_heap_get_free_size(&heap);
    items_bytes = item_bytes_map + item_bytes_tileset + item_bytes_host + item_bytes_list;
    payload_bytes = MAP_BYTES + LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE +
                    sizeof(lh_os_system_megadrive_frame_host_t) + list_capacity;
    heap_overhead = heap_used - payload_bytes;
    /* What the room that is left would hold: tiles of 32 bytes, the unit a
       screen of tiles is counted in (docs/design/megadrive.md, section 2). */
    tiles_room = heap_free / LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE;

    /* The frame, measured the way bench/megadrive/fidelity.c measures its own
       cards frame: the play and the flush apart, and the two together. The
       play does not fit in a frame, so it starts at the first line of the
       active display and its flush waits for the blank after it. */
    const lh_math_rect_t screen = lh_megadrive_bench_scene_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    const lh_u32_t latest_phase = lh_os_system_megadrive_upload_get_latest_phase(
        lh_os_system_megadrive_draw_map_get_upload(lh_os_system_megadrive_frame_host_get_map(host)),
        lh_os_system_megadrive_frame_host_get_flush_bytes(host));
    lh_megadrive_bench_beam_wait_beam_line(
        lh_megadrive_bench_beam_play_start_line(SCENE_PLAY_LINES, latest_phase));
    const lh_u32_t play_f0 = lh_os_system_megadrive_frame_get_count();
    const lh_u16_t play_hv0 = lh_os_system_megadrive_vdp_get_hv_counter();
    lh_os_system_megadrive_frame_host_play(host, lh_array_get_begin(&list),
                                           lh_array_get_size(&list), &screen);
    const lh_u16_t play_hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    const lh_u32_t play_f1 = lh_os_system_megadrive_frame_get_count();
    lh_os_system_megadrive_frame_host_flush(host);
    const lh_u16_t flush_hv1 = lh_os_system_megadrive_vdp_get_hv_counter();
    const lh_u32_t flush_f1 = lh_os_system_megadrive_frame_get_count();
    frames_play = play_f1 - play_f0;
    lines_play = lh_megadrive_bench_beam_elapsed_scanlines(play_f0, play_hv0, play_f1, play_hv1);
    frames_flush = flush_f1 - play_f1;
    lines_flush = lh_megadrive_bench_beam_elapsed_scanlines(play_f1, play_hv1, flush_f1, flush_hv1);
    frames_frame = flush_f1 - play_f0;
    lines_frame = lh_megadrive_bench_beam_elapsed_scanlines(play_f0, play_hv0, flush_f1, flush_hv1);

    /* The picture: the map as VRAM holds it, against the frozen expectation. */
    read_back_map(host);
    cells_differing = count_differing(
        lh_os_system_megadrive_draw_map_get_cells(lh_os_system_megadrive_frame_host_get_map(host)));

    /* What the stack really used, read back from the paint: everything that
       took a frame has returned by now, so the deepest word that is no longer
       the pattern is the low-water mark of the whole run. */
    read_stack_low_water();

    /* Back in crt0.s, which stops at _halt: a debugger breaks there. */
    return 0;
}
