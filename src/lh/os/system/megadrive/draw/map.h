/**
 * @file map.h
 * @brief The Mega Drive's drawing backend that draws into a plane's map: a
 *        rectangle of one colour is a cell of the map naming a solid tile.
 *        ::lh_os_system_megadrive_draw_map_t.
 *
 * The VDP has no frame buffer: what the screen shows is a map of cells, each
 * naming a tile in VRAM (lh/os/system/megadrive/screen.h). So a rectangle of
 * one colour is not drawn pixel by pixel: the cells it covers are given the
 * index of the tile of that colour (lh/os/system/megadrive/tileset.h), and the
 * map goes to VRAM by DMA in vertical blank (lh/os/system/megadrive/upload.h).
 * A frame of 1120 cells is 4096 bytes of map — one upload.
 *
 * It fills LH's backend contract (lh/core/draw/backend.h), so the machine
 * plays a list into it as into any other backend:
 *
 *     machine -> converter (palette: colour -> index) -> this backend
 *
 * The machine tells it which region the frame redraws
 * (::lh_os_system_megadrive_draw_map_begin), and the backend keeps that region
 * rounded out to whole cells: the machine cuts a primitive to the region in
 * pixels, and rounding that out again would paint a cell the frame does not
 * redraw.
 *
 * The map is the screen, so the backend keeps it in RAM: the host's buffer,
 * one cell per entry, the plane's own order (a row of 64 cells, 32 rows).
 * A cell is two bytes in the VDP's order — the tile index's high byte, then
 * its low byte — because VRAM is read as it is written, on any machine. A
 * cell is a word, so the buffer is aligned to two bytes, and the cells are
 * written as 16-bit words (lh_bit_pack_be16_aligned).
 *
 * What this backend cannot do, it says — and these limits are the contract, not a
 * gap waiting to be filled: a caller may rely on them, and exact edges off the
 * grid are not planned (`docs/design/megadrive.md`, S4, closed 2026-12-07; the
 * three stands `bench/megadrive/{fidelity,exact,exact_fast}.c` measure why).
 *
 * - a rectangle off the cell grid is rounded out: the cells it covers are
 *   whole cells, so a shape off the grid (a soft shadow, a rounded corner, a
 *   card of 70 pixels) is drawn a whole cell wider. A list drawn on the grid
 *   is drawn exactly;
 * - a cell holds one colour: a fill covers whole cells, never part of one;
 * - nothing is cleared: the map is the screen, so what a frame does not
 *   paint keeps what was there.
 *
 * The solid tiles it names are the tileset's: a plane's map names a tile with
 * eleven bits, so it can name any tile of VRAM
 * (lh/os/system/megadrive/tileset.h).
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_MAP_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_MAP_H

#include <lh/core/draw/backend.h>
#include <lh/os/system/megadrive/draw/map/fields.h>
#include <lh/os/system/megadrive/screen.h>
#include <lh/os/system/megadrive/tileset.h>

/**
 * @def LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS
 * @brief Cells of a plane's map: 64 across, 32 down.
 */
#define LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS                                                      \
    (LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS * LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_ROWS)

/**
 * @struct lh_os_system_megadrive_draw_map
 * @brief The Mega Drive's map backend: the plane's map in RAM.
 */
struct lh_os_system_megadrive_draw_map
{
    /** Members: ::lh_os_system_megadrive_draw_map_fields. */
    lh_os_system_megadrive_draw_map_fields(lh_byte_t, lh_usize_t, lh_u16_t,
                                           lh_os_system_megadrive_tileset_t,
                                           lh_os_system_megadrive_upload_t, lh_math_rect_t);
};

/** @copybrief lh_os_system_megadrive_draw_map */
typedef struct lh_os_system_megadrive_draw_map lh_os_system_megadrive_draw_map_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The plane's map in RAM. */
const lh_byte_t *
lh_os_system_megadrive_draw_map_get_cells(const lh_os_system_megadrive_draw_map_t *self);

/** @brief The plane's map in RAM, to change. */
lh_byte_t *
lh_os_system_megadrive_draw_map_get_cells_mut(lh_os_system_megadrive_draw_map_t *self);

/** @brief Store the plane's map in RAM; not owned. */
lh_void
lh_os_system_megadrive_draw_map_set_cells(lh_os_system_megadrive_draw_map_t *self,
                                          lh_byte_t *cells);

/** @brief How many cells the map holds. */
lh_usize_t
lh_os_system_megadrive_draw_map_get_cell_count(const lh_os_system_megadrive_draw_map_t *self);

/** @brief Store how many cells the map holds. */
lh_void
lh_os_system_megadrive_draw_map_set_cell_count(lh_os_system_megadrive_draw_map_t *self,
                                               lh_usize_t cell_count);

/** @brief Where the plane's map is in VRAM. */
lh_u16_t
lh_os_system_megadrive_draw_map_get_plane_address(const lh_os_system_megadrive_draw_map_t *self);

/** @brief Store where the plane's map is in VRAM. */
lh_void
lh_os_system_megadrive_draw_map_set_plane_address(lh_os_system_megadrive_draw_map_t *self,
                                                  lh_u16_t plane_address);

/** @brief The solid tiles the cells name. */
const lh_os_system_megadrive_tileset_t *
lh_os_system_megadrive_draw_map_get_tileset(const lh_os_system_megadrive_draw_map_t *self);

/** @brief Store the solid tiles the cells name; not owned. */
lh_void
lh_os_system_megadrive_draw_map_set_tileset(lh_os_system_megadrive_draw_map_t *self,
                                            const lh_os_system_megadrive_tileset_t *tileset);

/** @brief How the map goes to VRAM. */
const lh_os_system_megadrive_upload_t *
lh_os_system_megadrive_draw_map_get_upload(const lh_os_system_megadrive_draw_map_t *self);

/** @brief How the map goes to VRAM, to change. */
lh_os_system_megadrive_upload_t *
lh_os_system_megadrive_draw_map_get_upload_mut(lh_os_system_megadrive_draw_map_t *self);

/**
 * @brief The cells the frame redraws, in cells: a column, a row, and how many
 *        of each; the whole screen until `begin` says otherwise.
 */
const lh_math_rect_t *
lh_os_system_megadrive_draw_map_get_damage(const lh_os_system_megadrive_draw_map_t *self);

/** @brief The cells the frame redraws, to change. */
lh_math_rect_t *
lh_os_system_megadrive_draw_map_get_damage_mut(lh_os_system_megadrive_draw_map_t *self);

/**
 * @brief The tile @p tile in the cell @p cell of a plane's map in RAM: the
 *        entry's high byte, then its low byte, as VRAM holds it.
 *
 * @param cells The plane's map in RAM; at least two bytes a cell; aligned to
 *              two bytes.
 * @param cell  The cell, from the start of the map.
 * @param tile  The tile the cell names.
 */
lh_void
lh_os_system_megadrive_draw_map_set_cell(lh_byte_t *cells, lh_usize_t cell, lh_u16_t tile);

/**
 * @brief The tile the cell @p cell of a plane's map in RAM names.
 *
 * @param cells The plane's map in RAM; at least two bytes a cell; aligned to
 *              two bytes.
 * @param cell  The cell, from the start of the map.
 */
lh_u16_t
lh_os_system_megadrive_draw_map_get_cell(const lh_byte_t *cells, lh_usize_t cell);

/**
 * @brief Bytes one flush sends: the whole plane's map, two bytes a cell.
 *
 * What ::lh_os_system_megadrive_draw_map_flush hands to the upload, and the
 * size of the run the VDP receives.
 *
 * @param self The backend's context.
 * @return Twice the number of cells the map holds.
 */
lh_usize_t
lh_os_system_megadrive_draw_map_get_flush_bytes(const lh_os_system_megadrive_draw_map_t *self);

/**
 * @brief The cells of the screen the rectangle @p rect covers: the rectangle
 *        rounded out to whole cells and cut to the screen, counted in cells.
 *
 * What a fill is drawn into, and what `begin` keeps as the frame's damage.
 * Pure: no port, no state, so it is checked on the machine this repository is
 * developed on (test/src/lh/os/system/megadrive/draw_map.cpp).
 *
 * @param rect The rectangle, in pixels, in list coordinates; not null.
 * @param out  Receives the cells: `x` the first column, `y` the first row,
 *             `width` and `height` how many of each; unchanged when nothing of
 *             @p rect is on the screen.
 * @return ::lh_bool_false when @p rect is empty or lies outside the screen;
 *         ::lh_bool_true otherwise.
 */
lh_bool_t
lh_os_system_megadrive_draw_map_try_get_cells(const lh_math_rect_t *rect, lh_math_rect_t *out);

/**
 * @brief Set @p self up to draw into @p cells: the plane's map in RAM, empty
 *        of everything but the backdrop.
 *
 * Every cell is given the tile of the first colour of @p tileset — the
 * transparent one, so the backdrop shows where nothing is drawn.
 *
 * @param self          The backend's context.
 * @param cells         The plane's map in RAM; not owned; at least
 *                      ::LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS cells; aligned
 *                      to two bytes.
 * @param cell_count    How many cells @p cells holds.
 * @param plane_address Where the plane's map is in VRAM.
 * @param tileset       The solid tiles the cells name; not owned.
 * @param budget        Bytes of DMA one vertical blank takes (7168 in H40,
 *                      NTSC).
 */
lh_void
lh_os_system_megadrive_draw_map_init(lh_os_system_megadrive_draw_map_t *self, lh_byte_t *cells,
                                     lh_usize_t cell_count, lh_u16_t plane_address,
                                     const lh_os_system_megadrive_tileset_t *tileset,
                                     lh_usize_t budget);

/**
 * @brief The backend's `begin`: a frame redraws the region @p damage, and
 *        nothing outside the cells that region covers is drawn.
 *
 * The region is rounded out to whole cells and cut to the screen
 * (::lh_os_system_megadrive_draw_map_try_get_cells) and kept as the frame's
 * damage; a region that lies outside the screen draws nothing. Until the first
 * `begin` the damage is the whole screen, so a host that draws rectangles
 * without playing a frame gets what it always got.
 *
 * @param context The backend's context; not null.
 * @param damage  The region the frame redraws, in list coordinates; copied.
 */
lh_void
lh_os_system_megadrive_draw_map_begin(lh_ptr context, const lh_math_rect_t *damage);

/**
 * @brief The backend's `fill_rect`: @p color is a palette index (below 16),
 *        as a converter with a palette gives it.
 *
 * The cells the rectangle covers are given the tile of that colour. The
 * rectangle is rounded out to whole cells, cut to the screen, and cut to the
 * frame's damage (::lh_os_system_megadrive_draw_map_begin): the machine cuts
 * a primitive to the damage in pixels, and rounding that out again would paint
 * a cell the frame does not redraw.
 */
lh_void
lh_os_system_megadrive_draw_map_fill_rect(lh_ptr context, const lh_math_rect_t *rect,
                                          lh_u32_t color);

/**
 * @brief Send the map to VRAM by DMA in vertical blank: the whole plane is
 *        one run of two bytes a cell.
 */
lh_void
lh_os_system_megadrive_draw_map_flush(lh_os_system_megadrive_draw_map_t *self);

/** @brief Fill @p backend with this backend's slots: `begin` and `fill_rect`. */
lh_void
lh_os_system_megadrive_draw_map_init_backend(lh_draw_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_MAP_H */
