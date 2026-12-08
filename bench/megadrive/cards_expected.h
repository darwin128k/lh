/**
 * @file cards_expected.h
 * @brief The cells the cards scene leaves in the Mega Drive's plane A after one
 *        frame: the frozen expectation the stands that draw that scene check
 *        their picture against.
 *        ::lh_megadrive_bench_cards_expected.
 *
 * The table was generated once, on the host, by the map backend itself — the
 * same list, the same machine and the same converter — so it is data, not a
 * second implementation of the cell logic. bench/megadrive/compare.c carries
 * the other two tables of its own (the same scene on the 8-pixel grid and one
 * changed label); this one is shared because two stands check the cards scene:
 * `compare.c` plays it as the first of its three phases, and
 * bench/megadrive/heap.c plays it once from memory that comes from
 * `lh_memory_heap_t`. A stand that reached the same picture through different
 * memory has to be held to the same picture, and a second copy of the table
 * would be a second expectation to keep in step.
 *
 * The array is `const`: it lives in the cartridge's ROM and is read, never
 * written. A stand owns nothing here and must not modify it.
 */

#ifndef LH_BENCH_MEGADRIVE_CARDS_EXPECTED_H
#define LH_BENCH_MEGADRIVE_CARDS_EXPECTED_H

#include <lh/os/system/megadrive/screen.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The cells of the screen after the cards scene has been played into
 *        plane A and the map has gone to VRAM, row after row of the 40 x 28
 *        screen: `LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS *
 *        LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS` entries.
 *
 * An entry is what a cell of the plane's map names — the tile index of a solid
 * tile — read the way ::lh_os_system_megadrive_draw_map_get_cell reads it, so
 * the cell of a screen column `c` and row `r` is the entry
 * `r * LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS + c` (the screen's own order, not
 * the plane's: the plane is 64 cells wide and the screen shows its first 40).
 *
 * The array is not owned by the caller and is never modified; it is read-only
 * data in ROM.
 */
extern const lh_u16_t lh_megadrive_bench_cards_expected[LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS *
                                                        LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS];

LH_COMPILER_EXTERN_C_END

#endif /* LH_BENCH_MEGADRIVE_CARDS_EXPECTED_H */
