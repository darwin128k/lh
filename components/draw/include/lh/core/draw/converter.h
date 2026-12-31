/**
 * @file converter.h
 * @brief A colour converter between the machine and a backend:
 *        ::lh_draw_converter_t.
 *
 * The list keeps its colours as `0xRRGGBBAA` and the machine hands them on
 * as they are. A device that takes something else (indices into a palette, a
 * 16-bit pixel) gets a converter in front of its backend:
 *
 *     machine -> converter -> backend
 *
 * The converter is itself a backend (lh/core/draw/converter/backend.h): it
 * turns the colour of every primitive with its `convert` call and passes the
 * primitive on to the next backend, or drops it when `convert` says it is
 * not drawn. `begin` and `end` pass through unchanged. Neither the machine
 * nor the next backend knows it is there, and a backend that takes RGBA
 * needs none.
 *
 * The converter owns nothing: the call, its context, the next table and its
 * context are the host's, and must outlive it. It needs no deinit.
 */

#ifndef LH_DRAW_CONVERTER_H
#define LH_DRAW_CONVERTER_H

#include <lh/core/draw/backend.h>
#include <lh/core/draw/converter/fields.h>
#include <lh/core/draw/converter/fn.h>

/**
 * @struct lh_draw_converter
 * @brief A `convert` call and the backend it feeds.
 */
struct lh_draw_converter
{
    /** Members: ::lh_draw_converter_fields. */
    lh_draw_converter_fields(lh_draw_converter_fn, lh_ptr, lh_draw_backend_t);
};

/** @copybrief lh_draw_converter */
typedef struct lh_draw_converter lh_draw_converter_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The call that turns a colour. */
lh_draw_converter_fn *
lh_draw_converter_get_convert(const lh_draw_converter_t *self);

/** @brief Store the call that turns a colour. */
lh_void
lh_draw_converter_set_convert(lh_draw_converter_t *self, lh_draw_converter_fn *convert);

/** @brief The context passed first into `convert`. */
lh_ptr
lh_draw_converter_get_context(const lh_draw_converter_t *self);

/** @brief Store the context passed first into `convert`. */
lh_void
lh_draw_converter_set_context(lh_draw_converter_t *self, lh_ptr context);

/** @brief The backend the converted primitives go on to. */
const lh_draw_backend_t *
lh_draw_converter_get_next(const lh_draw_converter_t *self);

/** @brief Store the backend the converted primitives go on to. */
lh_void
lh_draw_converter_set_next(lh_draw_converter_t *self, const lh_draw_backend_t *next);

/** @brief The context passed first into every slot of the next backend. */
lh_ptr
lh_draw_converter_get_next_context(const lh_draw_converter_t *self);

/** @brief Store the context passed first into every slot of the next backend. */
lh_void
lh_draw_converter_set_next_context(lh_draw_converter_t *self, lh_ptr next_context);

/**
 * @brief Set up a link: colours go through @p convert, primitives on to
 *        @p next.
 *
 * @param self         Converter to set up.
 * @param convert      The call that turns a colour; must not be null.
 * @param context      Passed first into @p convert.
 * @param next         A complete backend (::lh_draw_backend_is_complete).
 * @param next_context Passed first into every slot of @p next.
 */
lh_void
lh_draw_converter_init(lh_draw_converter_t *self, lh_draw_converter_fn *convert, lh_ptr context,
                       const lh_draw_backend_t *next, lh_ptr next_context);

/**
 * @brief Turn @p color with the converter's call.
 *
 * @param self  The converter.
 * @param color `0xRRGGBBAA`.
 * @param out   Receives the backend's colour.
 * @return ::lh_bool_false when the colour is not drawn (@p out is then as
 *         the call left it); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_converter_try_convert(const lh_draw_converter_t *self, lh_u32_t color, lh_u32_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_CONVERTER_H */
