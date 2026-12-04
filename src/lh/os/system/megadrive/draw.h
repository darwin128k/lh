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
 *   and places it in the buffer after the pieces already waiting; when it
 *   does not fit, they are sent first. With `clears` on, it is cleared to
 *   index 0 (a list that paints its own background turns that off);
 * - `fill_rect` writes the colour, by then a palette index, into its tiles;
 * - `end` puts the piece in the queue.
 *
 * ::lh_os_system_megadrive_draw_flush sends the queue: line by line of tiles
 * (lh/os/system/megadrive/tiles.h), each line one run of VRAM
 * (lh/os/system/megadrive/screen.h, the tiles in the same order), runs that
 * follow each other in RAM and in VRAM sent as one; every DMA in vertical blank within the budget
 * of a blank, waiting for the next blank when the budget is spent. So the size of a piece (what the
 * CPU draws at a time) and the size of an upload (what one blank takes) are separate: small pieces
 * do not wait for a blank each. The host flushes after a play (lh_draw_pieces_play); the pieces of
 * one play fill the queue in order.
 *
 * The order of the tiles (lh/os/system/megadrive/tiles/order.h) is the
 * host's, picked for the shape of its pieces and used for the screen map
 * too: by rows a piece as wide as the screen goes up in one DMA, by columns
 * a piece as tall as the screen does. A piece of any other shape goes up a
 * line at a time.
 *
 * The host owns everything: the buffer (word-aligned, at least the largest
 * piece; about one blank's budget lets a blank take a whole queue), the
 * areas, the budget, the VDP set up for the screen map in the same order.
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
    lh_os_system_megadrive_draw_fields(lh_byte_t, lh_usize_t, lh_bool_t, lh_math_rect_t,
                                       lh_os_system_megadrive_tiles_order_t,
                                       lh_os_system_megadrive_tiles_t);
};

/** @copybrief lh_os_system_megadrive_draw */
typedef struct lh_os_system_megadrive_draw lh_os_system_megadrive_draw_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The RAM of the waiting pieces' tiles. */
lh_byte_t *
lh_os_system_megadrive_draw_get_buffer_mut(lh_os_system_megadrive_draw_t *self);

/** @brief Store the RAM of the waiting pieces' tiles; word-aligned, not owned. */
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

/** @brief Whether a piece is cleared to index 0 before it is drawn. */
lh_bool_t
lh_os_system_megadrive_draw_is_clearing(const lh_os_system_megadrive_draw_t *self);

/**
 * @brief Store whether a piece is cleared to index 0 before it is drawn: off
 *        when the list paints every pixel of the damage itself.
 */
lh_void
lh_os_system_megadrive_draw_set_clears(lh_os_system_megadrive_draw_t *self, lh_bool_t clears);

/** @brief The areas of the waiting pieces. */
lh_math_rect_t *
lh_os_system_megadrive_draw_get_areas_mut(lh_os_system_megadrive_draw_t *self);

/** @brief Store the areas of the waiting pieces; not owned. */
lh_void
lh_os_system_megadrive_draw_set_areas(lh_os_system_megadrive_draw_t *self, lh_math_rect_t *areas);

/** @brief How many areas the queue holds. */
lh_usize_t
lh_os_system_megadrive_draw_get_area_capacity(const lh_os_system_megadrive_draw_t *self);

/** @brief Store how many areas the queue holds. */
lh_void
lh_os_system_megadrive_draw_set_area_capacity(lh_os_system_megadrive_draw_t *self,
                                              lh_usize_t area_capacity);

/** @brief Pieces waiting for DMA. */
lh_usize_t
lh_os_system_megadrive_draw_get_queued(const lh_os_system_megadrive_draw_t *self);

/** @brief Store the count of pieces waiting for DMA. */
lh_void
lh_os_system_megadrive_draw_set_queued(lh_os_system_megadrive_draw_t *self, lh_usize_t queued);

/** @brief Bytes of the buffer the waiting pieces take. */
lh_usize_t
lh_os_system_megadrive_draw_get_filled(const lh_os_system_megadrive_draw_t *self);

/** @brief Store the bytes of the buffer the waiting pieces take. */
lh_void
lh_os_system_megadrive_draw_set_filled(lh_os_system_megadrive_draw_t *self, lh_usize_t filled);

/** @brief The order of the tiles, in the buffer and on the screen. */
lh_os_system_megadrive_tiles_order_t
lh_os_system_megadrive_draw_get_order(const lh_os_system_megadrive_draw_t *self);

/** @brief Store the order of the tiles, in the buffer and on the screen. */
lh_void
lh_os_system_megadrive_draw_set_order(lh_os_system_megadrive_draw_t *self,
                                      lh_os_system_megadrive_tiles_order_t order);

/** @brief The piece being drawn. */
lh_os_system_megadrive_tiles_t *
lh_os_system_megadrive_draw_get_tiles_mut(lh_os_system_megadrive_draw_t *self);

/**
 * @brief Set @p self up to draw pieces into @p buffer: an empty queue,
 *        clearing on.
 *
 * @param self          The backend's context.
 * @param buffer        Word-aligned RAM for the waiting pieces' tiles; not owned.
 * @param capacity      Bytes of @p buffer, at least the largest piece.
 * @param budget        Bytes of DMA one vertical blank takes (7168 in H40, NTSC).
 * @param areas         Room for @p area_capacity areas; not owned.
 * @param area_capacity How many pieces may wait, at least 1.
 * @param order         The order of the tiles: the one the screen is mapped in.
 */
lh_void
lh_os_system_megadrive_draw_init(lh_os_system_megadrive_draw_t *self, lh_byte_t *buffer,
                                 lh_usize_t capacity, lh_usize_t budget, lh_math_rect_t *areas,
                                 lh_usize_t area_capacity,
                                 lh_os_system_megadrive_tiles_order_t order);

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
 * @brief The backend's `fill_rect`: @p color is a palette index (below 16),
 *        as a converter with a palette gives it.
 */
lh_void
lh_os_system_megadrive_draw_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color);

/** @brief The backend's `end`: put the piece in the queue. */
lh_void
lh_os_system_megadrive_draw_end(lh_ptr context);

/**
 * @brief Send @p bytes from @p source to VRAM @p address by DMA in vertical
 *        blank, in parts of at most the budget.
 *
 * @param self    The backend's context.
 * @param source  Word-aligned RAM.
 * @param address The VRAM address.
 * @param bytes   Even.
 */
lh_void
lh_os_system_megadrive_draw_send(lh_os_system_megadrive_draw_t *self, const lh_byte_t *source,
                                 lh_usize_t address, lh_usize_t bytes);

/**
 * @brief Send every waiting piece to the tiles the screen shows for it and
 *        empty the queue: runs that follow each other in RAM and in VRAM go
 *        as one.
 */
lh_void
lh_os_system_megadrive_draw_flush(lh_os_system_megadrive_draw_t *self);

/**
 * @brief The backend's `begin`: place the piece @p damage after the waiting
 *        ones (sending them first when it does not fit) and clear it when
 *        clearing is on.
 *
 * A piece larger than the buffer is a checked failure.
 *
 * @param context An ::lh_os_system_megadrive_draw_t.
 * @param damage  The piece, on the 8 by 8 grid, inside the screen.
 */
lh_void
lh_os_system_megadrive_draw_begin(lh_ptr context, const lh_math_rect_t *damage);

/** @brief Fill @p backend with this backend's three slots. */
lh_void
lh_os_system_megadrive_draw_init_backend(lh_draw_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_H */
