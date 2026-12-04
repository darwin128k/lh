/**
 * @file fill.h
 * @brief One fill as the machine hands it to a backend: ::lh_draw_fill_t.
 *
 * The machine reads a command, places it (translate), cuts it (clips, the
 * damage) and calls `fill_rect` with the rectangle that is left and the
 * colour. A fill is that call kept as a value: a rectangle in screen
 * coordinates and a colour, with nothing of the list's state left to apply.
 *
 * Kept in an array (lh/core/draw/fill/backend.h), the fills of a frame are
 * the frame played once; drawing it again over pieces
 * (::lh_draw_pieces_try_play_fills) needs neither the list nor the machine.
 *
 * A fill owns nothing and needs no deinit.
 */

#ifndef LH_DRAW_FILL_H
#define LH_DRAW_FILL_H

#include <lh/core/draw/fill/fields.h>
#include <lh/core/math/rect.h>

/**
 * @struct lh_draw_fill
 * @brief A rectangle and the colour it is filled with.
 */
struct lh_draw_fill
{
    /** Members: ::lh_draw_fill_fields. */
    lh_draw_fill_fields(lh_math_rect_t, lh_u32_t);
};

/** @copybrief lh_draw_fill */
typedef struct lh_draw_fill lh_draw_fill_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Where the fill covers, in screen coordinates. */
const lh_math_rect_t *
lh_draw_fill_get_rect(const lh_draw_fill_t *self);

/** @brief Where the fill covers, to change. */
lh_math_rect_t *
lh_draw_fill_get_rect_mut(lh_draw_fill_t *self);

/** @brief The colour the fill covers with. */
lh_u32_t
lh_draw_fill_get_color(const lh_draw_fill_t *self);

/** @brief Store the colour the fill covers with. */
lh_void
lh_draw_fill_set_color(lh_draw_fill_t *self, lh_u32_t color);

/**
 * @brief Make @p self the fill of @p rect with @p color.
 *
 * @param self  The fill.
 * @param rect  Copied; must not be null.
 * @param color As the backend takes it.
 */
lh_void
lh_draw_fill_init(lh_draw_fill_t *self, const lh_math_rect_t *rect, lh_u32_t color);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_FILL_H */
