/**
 * @file painter.h
 * @brief ::lh_ui_painter_t — a backend's UI drawing table bound to its context.
 *
 * Backends may leave unsupported operation slots null; those operations are
 * ignored by the generic painter.
 */

#ifndef LH_UI_PAINTER_H
#define LH_UI_PAINTER_H

#include <lh/ui/painter/ops.h>
#include <lh/ui/painter/fields.h>
#include <lh/ui/painter/capability.h>
#include <lh/ui/painter/text/align.h>

typedef struct lh_ui_painter
{
    lh_ui_painter_fields(const lh_ui_painter_ops_t *, void *);
} lh_ui_painter_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Bound backend operation table. @param self Not ::lh_null. */
const lh_ui_painter_ops_t *
lh_ui_painter_get_ops(const lh_ui_painter_t *self);

/** @brief Bound backend context. @param self Not ::lh_null. */
void *
lh_ui_painter_get_context(const lh_ui_painter_t *self);

/** @brief Store @p ops as the ops of the painter. @param self Not ::lh_null. */
void
lh_ui_painter_set_ops(lh_ui_painter_t *self, const lh_ui_painter_ops_t *ops);

/** @brief Store @p context as the context of the painter. @param self Not ::lh_null. */
void
lh_ui_painter_set_context(lh_ui_painter_t *self, void *context);

/** @brief Bind backend operations and context; both remain caller-owned. */
void
lh_ui_painter_init(lh_ui_painter_t *self, const lh_ui_painter_ops_t *ops, void *context);

/**
 * @brief Return the optional backend operations that are currently connected.
 *
 * The result reflects the live operation table, so it remains accurate if a
 * mutable backend table replaces a callback after painter initialization.
 * Generic helpers such as gradients and shadows are implemented using fill
 * rectangles and do not have separate capability bits.
 */
lh_u16_t
lh_ui_painter_get_capabilities(const lh_ui_painter_t *self);

/** @brief Set the current clip rectangle. @param self Not ::lh_null. */
void
lh_ui_painter_set_clip(lh_ui_painter_t *self, const lh_math_rect_t *clip);

/**
 * @brief Set the composite opacity for subsequent drawing, where 255 is opaque.
 * Backends without an opacity slot ignore the value.
 */
void
lh_ui_painter_set_opacity(lh_ui_painter_t *self, lh_u8_t opacity);

/** @brief Fill a rectangle with packed 0xRRGGBBAA colour. @param self Not ::lh_null. */
void
lh_ui_painter_fill_rect(lh_ui_painter_t *self, const lh_math_rect_t *bounds, lh_u32_t rgba);

/**
 * @brief Draw UTF-8 text using backend font @p font.
 *
 * A line-feed byte (`\n`) starts a new line. @p align positions the complete
 * glyph run with line feeds excluded; each line shares that horizontal start.
 * The first line is vertically centered and later lines advance by one
 * backend line. Line height and glyph metrics belong to the backend font.
 * Automatic wrapping is not implied.
 * @param self Not ::lh_null.
 */
void
lh_ui_painter_draw_text(lh_ui_painter_t *self, const lh_math_rect_t *bounds, const char *utf8,
                        lh_u16_t length, lh_u16_t font, lh_u32_t rgba, lh_ui_text_align_t align);

/**
 * @brief Measure unwrapped text using the backend's font metrics.
 *
 * Width is the widest line and height includes every explicit line feed. An
 * empty string still measures as one font line, which lets text widgets query
 * line height without requiring a sample glyph. The
 * operation is optional; false means the backend cannot measure this font or
 * the result exceeds the output types. Outputs are unchanged on failure.
 */
lh_bool_t
lh_ui_painter_try_measure_text(lh_ui_painter_t *self, const char *utf8, lh_u16_t length,
                               lh_u16_t font, lh_u16_t *width, lh_u16_t *height);

/**
 * @brief Query a font's ascent, descent and extra line gap.
 * @return ::lh_bool_true when all three output values are available.
 */
lh_bool_t
lh_ui_painter_try_get_font_metrics(lh_ui_painter_t *self, lh_u16_t font, lh_u16_t *ascent,
                                   lh_u16_t *descent, lh_u16_t *line_gap);

/**
 * @brief Query one Unicode glyph's bounds relative to its baseline and pen advance.
 * @p bearing_y is the distance from the baseline up to the glyph's top edge.
 * All output parameters are required and remain unchanged on failure.
 * @return ::lh_bool_true when the backend supports these metrics for @p codepoint.
 */
lh_bool_t
lh_ui_painter_try_get_glyph_metrics(lh_ui_painter_t *self, lh_u16_t font, lh_u32_t codepoint,
                                    lh_u16_t *advance, lh_s16_t *bearing_x, lh_s16_t *bearing_y,
                                    lh_u16_t *width, lh_u16_t *height);

/** @brief Draw backend image resource @p image into the rectangle. @param self Not ::lh_null. */
void
lh_ui_painter_draw_image(lh_ui_painter_t *self, const lh_math_rect_t *bounds, lh_u16_t image);

/**
 * @brief Query an image resource's intrinsic size in painter pixels.
 * Outputs are unchanged when the backend cannot resolve the image.
 */
lh_bool_t
lh_ui_painter_try_get_image_size(lh_ui_painter_t *self, lh_u16_t image, lh_u16_t *width,
                                 lh_u16_t *height);

/** @brief Fill a translated copy of @p bounds as a flat shadow. */
void
lh_ui_painter_draw_shadow(lh_ui_painter_t *self, const lh_math_rect_t *bounds, lh_s8_t offset_x,
                          lh_s8_t offset_y, lh_u32_t rgba);

/**
 * @brief Fill with a vertical, stepped gradient made of packed 0xRRGGBBAA colours.
 *
 * The colours run from top to bottom. Bands differ by at most one pixel.
 * With more colours than rows some bands are empty. Adjacent bands with equal
 * colours are submitted as one fill. Zero colours draws nothing.
 * The palette points to at least color_count entries and may be null for zero.
 * On NES use tile-aligned bounds, tile-sized bands and mapped colours.
 */
void
lh_ui_painter_fill_gradient(lh_ui_painter_t *self, const lh_math_rect_t *bounds,
                            const lh_u32_t *palette, lh_u8_t color_count);

/**
 * @brief Measure UTF-8 by summing glyph advances when both metric callbacks are available.
 * Explicit newlines start another line; carriage returns are ignored. This
 * optional path is separate from direct measurement so small targets do not
 * link its decoder unless they call it.
 */
lh_bool_t
lh_ui_painter_try_measure_text_from_glyphs(lh_ui_painter_t *self, const char *utf8, lh_u16_t length,
                                           lh_u16_t font, lh_u16_t *width, lh_u16_t *height);

LH_COMPILER_EXTERN_C_END

#endif
