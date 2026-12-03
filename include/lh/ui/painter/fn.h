/**
 * @file fn.h
 * @brief Function types implemented by a UI painter backend.
 */

#ifndef LH_UI_PAINTER_FN_H
#define LH_UI_PAINTER_FN_H

#include <lh/core/math/rect.h>

LH_COMPILER_EXTERN_C_BEGIN

typedef void(lh_ui_painter_clip_fn)(void *context, const lh_math_rect_t *clip);

typedef void(lh_ui_painter_fill_rect_fn)(void *context, const lh_math_rect_t *bounds, lh_u32_t rgba);

typedef void(lh_ui_painter_text_fn)(void *context, const lh_math_rect_t *bounds, const char *utf8,
                                    lh_u16_t length, lh_u16_t font, lh_u32_t rgba, lh_u8_t align);
typedef lh_bool_t(lh_ui_painter_measure_text_fn)(void *context, const char *utf8, lh_u16_t length,
                                                 lh_u16_t font, lh_u16_t *width, lh_u16_t *height);
typedef lh_bool_t(lh_ui_painter_font_metrics_fn)(void *context, lh_u16_t font, lh_u16_t *ascent,
                                                 lh_u16_t *descent, lh_u16_t *line_gap);
typedef lh_bool_t(lh_ui_painter_glyph_metrics_fn)(void *context, lh_u16_t font, lh_u32_t codepoint,
                                                  lh_u16_t *advance, lh_s16_t *bearing_x,
                                                  lh_s16_t *bearing_y, lh_u16_t *width,
                                                  lh_u16_t *height);
typedef void(lh_ui_painter_image_fn)(void *context, const lh_math_rect_t *bounds, lh_u16_t image);

typedef lh_bool_t(lh_ui_painter_image_size_fn)(void *context, lh_u16_t image, lh_u16_t *width,
                                               lh_u16_t *height);

typedef void(lh_ui_painter_opacity_fn)(void *context, lh_u8_t opacity);

LH_COMPILER_EXTERN_C_END

#endif
