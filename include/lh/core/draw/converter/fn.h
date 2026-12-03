/**
 * @file fn.h
 * @brief Function type ::lh_draw_converter_fn.
 */

#ifndef LH_DRAW_CONVERTER_FN_H
#define LH_DRAW_CONVERTER_FN_H

#include <lh/core/bool.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_draw_converter_fn
 * @brief Turn a colour of the list into the colour a backend takes.
 *
 * What the result means is agreed between the converter and the backend
 * after it: an index into a palette, a packed 16-bit pixel, a theme's
 * replacement colour. LH does not read it.
 *
 * @param context The converter's own context (a palette, a table).
 * @param color   `0xRRGGBBAA`, as the list stores it.
 * @param out     Receives the backend's colour when the call returns true.
 * @return ::lh_bool_false when the colour is not drawn at all (the
 *         primitive is dropped); ::lh_bool_true otherwise.
 */
typedef lh_bool_t(lh_draw_converter_fn)(lh_ptr context, lh_u32_t color, lh_u32_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_CONVERTER_FN_H */
