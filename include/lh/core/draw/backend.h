/**
 * @file backend.h
 * @brief The contract under the machine: ::lh_draw_backend_t.
 *
 * What playing a display list needs from below, as a table of calls, one
 * slot per primitive. LH does not know who fills it: the reference
 * rasterizer into a memory target, a tile device's own backend, a GPU, a test's
 * recorder, a host's own. The machine (lh/core/draw/machine.h) calls the
 * table; the backend never reads the list.
 *
 * The machine does the placing for every backend: a slot gets rectangles in
 * list coordinates, already moved by the translate and cut by the clips and
 * the damage. A new primitive adds one slot here, next to its command kind
 * (lh/core/draw/command/kind.h).
 *
 * The table holds no context: whoever holds the table (the machine) holds
 * the backend's context beside it and passes it first into every call.
 * Slots start empty (::lh_draw_backend_init); the host fills them.
 */

#ifndef LH_DRAW_BACKEND_H
#define LH_DRAW_BACKEND_H

#include <lh/core/draw/backend/begin/fn.h>
#include <lh/core/draw/backend/blit/fn.h>
#include <lh/core/draw/backend/blit_mask/fn.h>
#include <lh/core/draw/backend/border/fn.h>
#include <lh/core/draw/backend/end/fn.h>
#include <lh/core/draw/backend/fields.h>
#include <lh/core/draw/backend/fill_rect/fn.h>
#include <lh/core/draw/backend/fill_round/fn.h>

/**
 * @struct lh_draw_backend
 * @brief The slots a backend fills to have display lists played on it.
 */
struct lh_draw_backend
{
    /** Members: ::lh_draw_backend_fields. */
    lh_draw_backend_fields(lh_draw_backend_begin_fn, lh_draw_backend_fill_rect_fn,
                           lh_draw_backend_end_fn, lh_draw_backend_blit_fn,
                           lh_draw_backend_blit_mask_fn, lh_draw_backend_fill_round_fn,
                           lh_draw_backend_border_fn);
};

/** @copybrief lh_draw_backend */
typedef struct lh_draw_backend lh_draw_backend_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The `begin` slot of @p self: a frame starts. ::lh_null when unset. */
lh_draw_backend_begin_fn *
lh_draw_backend_get_begin(const lh_draw_backend_t *self);

/** @brief Store the `begin` slot of @p self; ::lh_null clears it. */
lh_void
lh_draw_backend_set_begin(lh_draw_backend_t *self, lh_draw_backend_begin_fn *fn);

/** @brief The `fill_rect` slot of @p self: cover a rectangle. ::lh_null when unset. */
lh_draw_backend_fill_rect_fn *
lh_draw_backend_get_fill_rect(const lh_draw_backend_t *self);

/** @brief Store the `fill_rect` slot of @p self; ::lh_null clears it. */
lh_void
lh_draw_backend_set_fill_rect(lh_draw_backend_t *self, lh_draw_backend_fill_rect_fn *fn);

/** @brief The `blit` slot of @p self: draw an image sub-rectangle. ::lh_null when unset. */
lh_draw_backend_blit_fn *
lh_draw_backend_get_blit(const lh_draw_backend_t *self);

/** @brief Store the `blit` slot of @p self; ::lh_null clears it. */
lh_void
lh_draw_backend_set_blit(lh_draw_backend_t *self, lh_draw_backend_blit_fn *fn);

/** @brief The `blit_mask` slot of @p self: composite a coverage mask. ::lh_null when unset. */
lh_draw_backend_blit_mask_fn *
lh_draw_backend_get_blit_mask(const lh_draw_backend_t *self);

/** @brief Store the `blit_mask` slot of @p self; ::lh_null clears it. */
lh_void
lh_draw_backend_set_blit_mask(lh_draw_backend_t *self, lh_draw_backend_blit_mask_fn *fn);

/** @brief The `fill_round` slot of @p self: fill a rounded rectangle. ::lh_null falls back to
 * `fill_rect`. */
lh_draw_backend_fill_round_fn *
lh_draw_backend_get_fill_round(const lh_draw_backend_t *self);

/** @brief Store the `fill_round` slot of @p self; ::lh_null clears it. */
lh_void
lh_draw_backend_set_fill_round(lh_draw_backend_t *self, lh_draw_backend_fill_round_fn *fn);

/** @brief The `border` slot of @p self: draw a rectangular border. ::lh_null falls back to
 * `fill_rect` strips. */
lh_draw_backend_border_fn *
lh_draw_backend_get_border(const lh_draw_backend_t *self);

/** @brief Store the `border` slot of @p self; ::lh_null clears it. */
lh_void
lh_draw_backend_set_border(lh_draw_backend_t *self, lh_draw_backend_border_fn *fn);

/** @brief The `end` slot of @p self: the frame is over. ::lh_null when unset. */
lh_draw_backend_end_fn *
lh_draw_backend_get_end(const lh_draw_backend_t *self);

/** @brief Store the `end` slot of @p self; ::lh_null clears it. */
lh_void
lh_draw_backend_set_end(lh_draw_backend_t *self, lh_draw_backend_end_fn *fn);

/** @brief Every slot of @p self empty: the backend fills in what it has. */
lh_void
lh_draw_backend_init(lh_draw_backend_t *self);

/**
 * @brief True when every required slot of @p self is set: `fill_rect`.
 *
 * `begin` and `end` are optional, and each one's type says what happens
 * without it.
 *
 * @param self The table; must not be null.
 * @return True when the table can be played on.
 */
lh_bool_t
lh_draw_backend_is_complete(const lh_draw_backend_t *self);

/**
 * @brief A frame starts on @p self: its `begin` slot is called with
 *        @p context and @p damage; nothing happens when the slot is empty.
 *
 * @param self    The table; must not be null.
 * @param context The backend's context, passed first.
 * @param damage  The region the frame redraws, in list coordinates.
 */
lh_void
lh_draw_backend_begin(const lh_draw_backend_t *self, lh_ptr context, const lh_math_rect_t *damage);

/**
 * @brief Cover @p rect with @p color on @p self: its `fill_rect` slot.
 *
 * The fast form: the slot is not checked. @p self must be complete
 * (::lh_draw_backend_is_complete).
 *
 * @param self    The table; must not be null.
 * @param context The backend's context, passed first.
 * @param rect    Rectangle in list coordinates, already placed and cut.
 * @param color   The colour as the backend takes it.
 */
lh_void
lh_draw_backend_fill_rect(const lh_draw_backend_t *self, lh_ptr context, const lh_math_rect_t *rect,
                          lh_u32_t color);

/**
 * @brief Draw @p src of @p image into @p dst; nothing happens when unset.
 */
lh_void
lh_draw_backend_blit(const lh_draw_backend_t *self, lh_ptr context, const lh_draw_image_t *image,
                     const lh_math_rect_t *src, const lh_math_rect_t *dst);

/**
 * @brief Composite @p src of @p mask with @p color into @p dst; nothing happens when unset.
 */
lh_void
lh_draw_backend_blit_mask(const lh_draw_backend_t *self, lh_ptr context, const lh_draw_mask_t *mask,
                          const lh_math_rect_t *src, const lh_math_rect_t *dst, lh_u32_t color);

/**
 * @brief Fill a rounded rectangle @p rect with @p radius and @p color clipped to @p clip;
 *        falls back to `fill_rect(clip, color)` when `fill_round` is unset.
 */
lh_void
lh_draw_backend_fill_round(const lh_draw_backend_t *self, lh_ptr context,
                           const lh_math_rect_t *rect, const lh_math_rect_t *clip, lh_u16_t radius,
                           lh_u32_t color);

/**
 * @brief Draw a rectangular border inside @p rect of @p thickness pixels in @p color,
 *        clipped to @p clip; falls back to up to four `fill_rect` strips when `border` is unset.
 */
lh_void
lh_draw_backend_border(const lh_draw_backend_t *self, lh_ptr context, const lh_math_rect_t *rect,
                       const lh_math_rect_t *clip, lh_u16_t thickness, lh_u32_t color);

/**
 * @brief The frame is over on @p self: its `end` slot is called with
 *        @p context; nothing happens when the slot is empty.
 *
 * @param self    The table; must not be null.
 * @param context The backend's context, passed first.
 */
lh_void
lh_draw_backend_end(const lh_draw_backend_t *self, lh_ptr context);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_BACKEND_H */
