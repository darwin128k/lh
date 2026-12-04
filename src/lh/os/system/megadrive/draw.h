/**
 * @file draw.h
 * @brief The Mega Drive's drawing backend: a display list's pieces drawn
 *        into 4-bit tiles in RAM and sent to VRAM by DMA in vertical blank:
 *        ::lh_os_system_megadrive_draw_t.
 *
 * It fills LH's backend contract (lh/core/draw/backend.h), so the machine
 * plays a list into it as into any other backend:
 *
 *     machine -> converter (palette: colour -> index) -> this backend
 *
 * - `begin` takes the piece (lh/core/draw/pieces.h: on the 8 by 8 cell grid)
 *   and clears it in the buffer to index 0;
 * - `fill_rect` writes the colour, by then a palette index, into the tiles;
 * - `end` sends the piece to the tiles the screen shows for it
 *   (lh/os/system/megadrive/screen.h), one row of tiles at a time, each in
 *   vertical blank: a row that does not fit in what is left of the current
 *   blank's budget waits for the next blank.
 *
 * The host owns everything: the buffer (word-aligned, as large as the
 * largest piece), the budget, the VDP set up for the screen map. The piece
 * size is the host's choice; a whole row of the screen (320 by 8, 1280
 * bytes) is the smallest buffer that keeps a DMA per row.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_H

#include <lh/core/draw/backend.h>
#include <lh/os/system/megadrive/draw/fields.h>
#include <lh/os/system/megadrive/tiles.h>

/**
 * @struct lh_os_system_megadrive_draw
 * @brief The Mega Drive's drawing backend's context.
 */
struct lh_os_system_megadrive_draw
{
    /** Members: ::lh_os_system_megadrive_draw_fields. */
    lh_os_system_megadrive_draw_fields(lh_byte_t, lh_usize_t, lh_os_system_megadrive_tiles_t);
};

/** @copybrief lh_os_system_megadrive_draw */
typedef struct lh_os_system_megadrive_draw lh_os_system_megadrive_draw_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The piece's tiles in RAM. */
lh_byte_t *
lh_os_system_megadrive_draw_get_buffer_mut(lh_os_system_megadrive_draw_t *self);

/** @brief Store the piece's buffer; word-aligned, not owned. */
lh_void
lh_os_system_megadrive_draw_set_buffer(lh_os_system_megadrive_draw_t *self, lh_byte_t *buffer);

/** @brief Bytes of the buffer. */
lh_usize_t
lh_os_system_megadrive_draw_get_capacity(const lh_os_system_megadrive_draw_t *self);

/** @brief Store the bytes of the buffer. */
lh_void
lh_os_system_megadrive_draw_set_capacity(lh_os_system_megadrive_draw_t *self, lh_usize_t capacity);

/** @brief Bytes of DMA one vertical blank takes. */
lh_usize_t
lh_os_system_megadrive_draw_get_budget(const lh_os_system_megadrive_draw_t *self);

/** @brief Store the bytes of DMA one vertical blank takes. */
lh_void
lh_os_system_megadrive_draw_set_budget(lh_os_system_megadrive_draw_t *self, lh_usize_t budget);

/** @brief Bytes sent in the current blank so far. */
lh_usize_t
lh_os_system_megadrive_draw_get_used(const lh_os_system_megadrive_draw_t *self);

/** @brief Store the bytes sent in the current blank so far. */
lh_void
lh_os_system_megadrive_draw_set_used(lh_os_system_megadrive_draw_t *self, lh_usize_t used);

/** @brief The piece being drawn. */
lh_os_system_megadrive_tiles_t *
lh_os_system_megadrive_draw_get_tiles_mut(lh_os_system_megadrive_draw_t *self);

/**
 * @brief Set @p self up to draw pieces into @p buffer.
 *
 * @param self     The backend's context.
 * @param buffer   Word-aligned RAM for the largest piece's tiles; not owned.
 * @param capacity Bytes of @p buffer.
 * @param budget   Bytes of DMA one vertical blank takes (7168 in H40, NTSC).
 */
lh_void
lh_os_system_megadrive_draw_init(lh_os_system_megadrive_draw_t *self, lh_byte_t *buffer,
                                 lh_usize_t capacity, lh_usize_t budget);

/**
 * @brief Make room in vertical blank for @p bytes of DMA: wait for the next
 *        blank when the beam is not in one, or when the current one has less
 *        than @p bytes of its budget left; then count them as used.
 *
 * Waiting starts a new blank's budget. Without waiting, a blank the beam
 * reached on its own is counted as the last one waited for: the budget left
 * may be smaller than counted, never larger.
 */
lh_void
lh_os_system_megadrive_draw_reserve(lh_os_system_megadrive_draw_t *self, lh_usize_t bytes);

/**
 * @brief The backend's `begin`: point the tiles at the buffer over
 *        @p damage (the piece) and clear them to index 0.
 *
 * A piece larger than the buffer is a checked failure.
 *
 * @param context An ::lh_os_system_megadrive_draw_t.
 * @param damage  The piece, on the 8 by 8 grid, inside the screen.
 */
lh_void
lh_os_system_megadrive_draw_begin(lh_ptr context, const lh_math_rect_t *damage);

/**
 * @brief The backend's `fill_rect`: @p color is a palette index (below 16),
 *        as a converter with a palette gives it.
 */
lh_void
lh_os_system_megadrive_draw_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color);

/**
 * @brief Send row @p row of the piece's tiles to the tiles the screen shows
 *        there, in vertical blank.
 */
lh_void
lh_os_system_megadrive_draw_upload_row(lh_os_system_megadrive_draw_t *self, lh_usize_t row);

/** @brief The backend's `end`: send the piece to VRAM, row by row of tiles. */
lh_void
lh_os_system_megadrive_draw_end(lh_ptr context);

/** @brief Fill @p backend with this backend's three slots. */
lh_void
lh_os_system_megadrive_draw_init_backend(lh_draw_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_H */
