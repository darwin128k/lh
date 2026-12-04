/**
 * @file backend.h
 * @brief The converter as a backend of the machine.
 *
 * Fills an ::lh_draw_backend_t with the converter's own calls, so the
 * machine (lh/core/draw/machine.h) plays a list into the converter, which
 * passes every primitive on to its next backend with the colour turned. The
 * context of the table is the ::lh_draw_converter_t.
 */

#ifndef LH_DRAW_CONVERTER_BACKEND_H
#define LH_DRAW_CONVERTER_BACKEND_H

#include <lh/core/draw/converter.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The `begin` slot over a converter: the next backend's `begin`, if
 *        it has one.
 *
 * Matches ::lh_draw_backend_begin_fn. A next backend that is not complete
 * (::lh_draw_backend_is_complete: no `fill_rect`) is a checked failure: the
 * machine checks only the converter, the backend it plays into.
 *
 * @param context The ::lh_draw_converter_t; must not be null.
 * @param damage  The region the frame redraws.
 */
lh_void
lh_draw_converter_backend_begin(lh_ptr context, const lh_math_rect_t *damage);

/**
 * @brief The `fill_rect` slot over a converter: turn @p color
 *        (::lh_draw_converter_try_convert) and fill @p rect on the next
 *        backend, or drop it when the colour is not drawn.
 *
 * Matches ::lh_draw_backend_fill_rect_fn.
 *
 * @param context The ::lh_draw_converter_t; must not be null.
 * @param rect    Rectangle to fill.
 * @param color   `0xRRGGBBAA`.
 */
lh_void
lh_draw_converter_backend_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color);

/**
 * @brief The `end` slot over a converter: the next backend's `end`, if it
 *        has one.
 *
 * Matches ::lh_draw_backend_end_fn.
 *
 * @param context The ::lh_draw_converter_t; must not be null.
 */
lh_void
lh_draw_converter_backend_end(lh_ptr context);

/**
 * @brief Fill @p backend with the converter's slots: `begin`, `fill_rect`
 *        and `end`.
 *
 * Pass the ::lh_draw_converter_t as the context when binding the machine
 * (::lh_draw_machine_init).
 */
lh_void
lh_draw_converter_backend_init(lh_draw_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_CONVERTER_BACKEND_H */
