/**
 * @file scene.h
 * @brief The scene the Mega Drive bench stands share: its geometry, the two
 *        display lists it is recorded into, and the screen set-up that shows
 *        them.
 *
 * Six stands draw the same picture — a background, then twelve cards, each
 * with a shadow, a title and an icon — and each of them carried its own copy
 * of the rectangles, of the two recorders and of the VDP set-up that shows the
 * result. They are one entity here: the geometry is fixed once, the recorders
 * take the colours the stand uses, and the set-up takes the palette the stand
 * shows.
 *
 * The scene is laid out twice over the same screen. The cards scene puts the
 * cards at 70 x 64 pixels, so their edges are off the 8-pixel cell grid and
 * the map backend has to round them out to whole cells; the grid scene puts
 * the same twelve cards at 64 x 56 pixels, with the shadow a whole cell down
 * and to the right, the title a cell high and the icon a cell in, so every
 * edge is on a cell line and the backend draws it exactly. Both are recorded
 * into an ::lh_array_t the caller owns.
 *
 * Nothing here is state: no global of its own, no allocation, nothing kept
 * between calls. A stand hands its own `colors` and `titles` arrays, so the
 * palette a stand measures with is the palette its scene was recorded with,
 * and a stand that only wants one of the two layouts takes only that one.
 */

#ifndef LH_BENCH_MEGADRIVE_SCENE_H
#define LH_BENCH_MEGADRIVE_SCENE_H

#include <lh/core/array.h>
#include <lh/core/math/rect.h>

/* The screen the scene is laid out on, in pixels: H40, NTSC. */
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 224

/* The cards: four across, three down, a gap of 8 pixels between them and
   around them, so a card is 70 x 64 pixels and its edges are off the cell
   grid. */
#define CARD_COLUMNS 4
#define CARD_ROWS 3
#define CARD_GAP 8
#define CARD_WIDTH ((SCREEN_WIDTH - (CARD_COLUMNS + 1) * CARD_GAP) / CARD_COLUMNS)
#define CARD_HEIGHT ((SCREEN_HEIGHT - (CARD_ROWS + 1) * CARD_GAP) / CARD_ROWS)
/* The title strip at the top of a card, and the icon under it. */
#define TITLE_HEIGHT 12
#define ICON_SIZE 16

/* The same scene on the 8-pixel grid: every rectangle on a cell line, so the
   map backend draws it exactly. */
#define GRID_CARD_WIDTH 64
#define GRID_CARD_HEIGHT 56
#define GRID_TITLE_HEIGHT 8

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The rectangle at @p x, @p y of @p w by @p h pixels.
 *
 * ::lh_math_rect_init by value: a stand that lays a rectangle out by hand
 * writes one call instead of a local and an init.
 *
 * @param x Left edge, in pixels.
 * @param y Top edge, in pixels.
 * @param w Width, in pixels.
 * @param h Height, in pixels.
 * @return The rectangle; it holds nothing of the caller's.
 */
lh_math_rect_t
lh_megadrive_bench_scene_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w,
                              lh_math_scalar_t h);

/**
 * @brief The rectangle of card @p index of the cards scene: 70 by 64 pixels,
 *        its edges off the cell grid.
 *
 * Cards are numbered row after row, `0` being the top-left one:
 * `column = index % CARD_COLUMNS`, `row = index / CARD_COLUMNS`.
 *
 * @param index The card, from `0` to `CARD_COLUMNS * CARD_ROWS - 1`.
 * @return The card's rectangle, with the gap around it.
 */
lh_math_rect_t
lh_megadrive_bench_scene_card_rect(int index);

/**
 * @brief The rectangle of card @p index's title strip: the top of the card,
 *        ::TITLE_HEIGHT pixels high.
 *
 * @param index The card, from `0` to `CARD_COLUMNS * CARD_ROWS - 1`.
 * @return The title's rectangle, at the card's own origin.
 */
lh_math_rect_t
lh_megadrive_bench_scene_title_rect(int index);

/**
 * @brief The rectangle of card @p index of the grid scene: 64 by 56 pixels,
 *        every edge on a cell line.
 *
 * Cards are numbered as in ::lh_megadrive_bench_scene_card_rect; only the size
 * of a card differs.
 *
 * @param index The card, from `0` to `CARD_COLUMNS * CARD_ROWS - 1`.
 * @return The card's rectangle, with the gap around it.
 */
lh_math_rect_t
lh_megadrive_bench_scene_grid_card_rect(int index);

/**
 * @brief The rectangle of grid card @p index's title strip: the top of the
 *        card, ::GRID_TITLE_HEIGHT pixels high.
 *
 * @param index The card, from `0` to `CARD_COLUMNS * CARD_ROWS - 1`.
 * @return The title's rectangle, at the card's own origin.
 */
lh_math_rect_t
lh_megadrive_bench_scene_grid_title_rect(int index);

/**
 * @brief Record the cards scene into @p list: the background as one chunk,
 *        then one chunk per card — its shadow, the card, the title and the
 *        icon — moved down by @p shift pixels when @p shift is not `0`.
 *
 * The list bench/megadrive/compare.c plays and bench/megadrive/fidelity.c and
 * bench/megadrive/exact.c count. Card @p changed takes the next title colour,
 * which is what a stand that repaints one label records; a @p changed no card
 * has — `-1` — leaves every title where it is. The title colours are taken in
 * turn, so a card's title is `titles[index % 3]` when nothing is changed.
 *
 * @p shift is what a scrolled list does, the way bench/src/lh/core/draw/
 * frame.cpp records it: a chunk that translates by `(0, shift)` before the
 * cards and one that translates back after them, the cards' own chunks
 * unchanged. The canvas measures each chunk's ink with the translate applied,
 * so a card's ink is where it lands, and the machine's skip test — a chunk
 * whose ink misses the damage — is right for the moved picture. A @p shift of
 * `0` records no translate at all and no extra chunk: the list is then the one
 * it has always been, byte for byte.
 *
 * The chunks are appended to what @p list already holds, so a stand that
 * records again clears the list first. The list's allocator has to have room
 * for the result: the stands reserve 1024 bytes, and a shifted list takes two
 * chunks more.
 *
 * @param list    The list to record into; not owned; must have room for what
 *                is recorded.
 * @param colors  The palette's colours, `0xRRGGBBAA`, at least 8 entries; not
 *                owned. The background is `colors[0]`, the shadow `colors[1]`,
 *                the card `colors[2]` and the icon `colors[6 + index % 2]`.
 * @param titles  The title colours, at least 3 entries; not owned.
 * @param changed The card whose title takes the next colour, or `-1`.
 * @param shift   Pixels every card moves down by; `0` for the un-scrolled
 *                scene.
 */
lh_void
lh_megadrive_bench_scene_record_cards(lh_array_t *list, const lh_u32_t *colors,
                                      const lh_u32_t *titles, int changed, lh_math_scalar_t shift);

/**
 * @brief Record the grid scene into @p list: the same twelve cards on the
 *        8-pixel grid, the shadow a whole cell down and to the right, the
 *        title a cell high, the icon a cell in.
 *
 * What ::lh_megadrive_bench_scene_record_cards records, laid out so that the
 * map backend draws every rectangle exactly; the arguments and what they mean
 * are the same, including @p changed.
 *
 * @param list    The list to record into; not owned; must have room for what
 *                is recorded.
 * @param colors  The palette's colours, `0xRRGGBBAA`, at least 8 entries; not
 *                owned.
 * @param titles  The title colours, at least 3 entries; not owned.
 * @param changed The card whose title takes the next colour, or `-1`.
 */
lh_void
lh_megadrive_bench_scene_record_grid(lh_array_t *list, const lh_u32_t *colors,
                                     const lh_u32_t *titles, int changed);

/**
 * @brief Set the VDP up for the scene: Mode 5, 320 x 224, display, DMA and the
 *        vertical blank interrupt on, and @p colors in CRAM line 0.
 *
 * Reads the status port once, writes the VDP's registers — plane A at 0xC000,
 * plane B at 0xE000, window at 0xF000, sprites at 0xD800, H scroll at 0xFC00,
 * 64 x 32 planes, backdrop colour 0, auto-increment 2 — writes @p colors into
 * CRAM line 0, puts a blank tile past the screen's cells and fills plane B
 * with it, and clears the sprite table and both scrolls. Plane A is left as it
 * was: what it shows is the list a stand plays into it.
 *
 * A stand calls this before ::lh_os_system_megadrive_frame_enable, which turns
 * the vertical blank interrupt on for the frame counter
 * (lh/os/system/megadrive/frame.h).
 *
 * @param colors The palette's colours, `0xRRGGBBAA`;
 *               ::LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS entries; not owned.
 */
lh_void
lh_megadrive_bench_scene_set_up_screen(const lh_u32_t *colors);

LH_COMPILER_EXTERN_C_END

#endif /* LH_BENCH_MEGADRIVE_SCENE_H */
