/**
 * @file adapter.h
 * @brief Optional glyph-metric measurement adapter for a UI painter.
 *
 * The adapter forwards drawing to a borrowed painter and supplies its optional
 * whole-text measurement operation from glyph advances when the source has no
 * whole-text measurement callback. Link this adapter only in applications
 * that need that fallback; it can pull in the UTF-8 decoder.
 */

#ifndef LH_UI_PAINTER_METRICS_ADAPTER_H
#define LH_UI_PAINTER_METRICS_ADAPTER_H

#include <lh/ui/painter.h>
#include <lh/ui/painter/metrics/adapter/fields.h>

typedef struct lh_ui_painter_metrics_adapter
{
    lh_ui_painter_metrics_adapter_fields(lh_ui_painter_t, lh_ui_painter_ops_t, lh_ui_painter_t *);
} lh_ui_painter_metrics_adapter_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Get the current borrowed source painter. @param self Not ::lh_null. */
lh_ui_painter_t *
lh_ui_painter_metrics_adapter_get_source(const lh_ui_painter_metrics_adapter_t *self);

/** @brief Get the forwarded operation table. @param self Not ::lh_null. */
const lh_ui_painter_ops_t *
lh_ui_painter_metrics_adapter_get_ops(const lh_ui_painter_metrics_adapter_t *self);

/** @brief The painter of the painter metrics adapter, to change in place. @param self Not
 * ::lh_null. */
lh_ui_painter_t *
lh_ui_painter_metrics_adapter_get_painter_mut(lh_ui_painter_metrics_adapter_t *self);

/** @brief Store @p ops as the ops of the painter metrics adapter. @param self Not ::lh_null. */
void
lh_ui_painter_metrics_adapter_set_ops(lh_ui_painter_metrics_adapter_t *self,
                                      lh_ui_painter_ops_t ops);

/** @brief Store @p source as the source of the painter metrics adapter. @param self Not ::lh_null.
 */
void
lh_ui_painter_metrics_adapter_set_source(lh_ui_painter_metrics_adapter_t *self,
                                         lh_ui_painter_t *source);

/**
 * @brief Slot `set_clip`: passed to the source painter.
 * @param context The adapter. @param clip The clip.
 */
void
lh_ui_painter_metrics_adapter_on_set_clip(void *context, const lh_math_rect_t *clip);

/**
 * @brief Slot `fill_rect`: passed to the source painter.
 * @param context The adapter. @param bounds The rectangle. @param rgba The colour.
 */
void
lh_ui_painter_metrics_adapter_on_fill_rect(void *context, const lh_math_rect_t *bounds,
                                           lh_u32_t rgba);

/**
 * @brief Slot `draw_text`: passed to the source painter.
 * @param context The adapter. @param bounds The box. @param utf8 The text.
 * @param length Its bytes. @param font The font. @param rgba The colour.
 * @param align The alignment.
 */
void
lh_ui_painter_metrics_adapter_on_draw_text(void *context, const lh_math_rect_t *bounds,
                                           const char *utf8, lh_u16_t length, lh_u16_t font,
                                           lh_u32_t rgba, lh_u8_t align);

/**
 * @brief Slot `measure_text`: the source painter's measurement when it has one, the
 *        sum of glyph advances (::lh_ui_painter_try_measure_text_from_glyphs) when it
 *        has only metrics.
 * @param context The adapter. @param utf8 The text. @param length Its bytes.
 * @param font The font. @param width Receives the width. @param height Receives the
 * height.
 * @return ::lh_bool_true when measured.
 */
lh_bool_t
lh_ui_painter_metrics_adapter_on_measure_text(void *context, const char *utf8, lh_u16_t length,
                                              lh_u16_t font, lh_u16_t *width, lh_u16_t *height);

/**
 * @brief Slot `draw_image`: passed to the source painter.
 * @param context The adapter. @param bounds The box. @param image The image.
 */
void
lh_ui_painter_metrics_adapter_on_draw_image(void *context, const lh_math_rect_t *bounds,
                                            lh_u16_t image);

/**
 * @brief Slot `set_opacity`: passed to the source painter.
 * @param context The adapter. @param opacity 0..255.
 */
void
lh_ui_painter_metrics_adapter_on_set_opacity(void *context, lh_u8_t opacity);

/**
 * @brief Slot `get_image_size`: passed to the source painter.
 * @param context The adapter. @param image The image. @param width Receives the
 * width. @param height Receives the height.
 * @return What the source returns.
 */
lh_bool_t
lh_ui_painter_metrics_adapter_on_get_image_size(void *context, lh_u16_t image, lh_u16_t *width,
                                                lh_u16_t *height);

/**
 * @brief Slot `get_font_metrics`: passed to the source painter.
 * @param context The adapter. @param font The font. @param ascent Receives the
 * ascent. @param descent Receives the descent. @param line_gap Receives the gap.
 * @return What the source returns.
 */
lh_bool_t
lh_ui_painter_metrics_adapter_on_get_font_metrics(void *context, lh_u16_t font, lh_u16_t *ascent,
                                                  lh_u16_t *descent, lh_u16_t *line_gap);

/**
 * @brief Slot `get_glyph_metrics`: passed to the source painter.
 * @param context The adapter. @param font The font. @param codepoint The character.
 * @param advance Receives the advance. @param bearing_x Receives the left bearing.
 * @param bearing_y Receives the top bearing. @param width Receives the ink width.
 * @param height Receives the ink height.
 * @return What the source returns.
 */
lh_bool_t
lh_ui_painter_metrics_adapter_on_get_glyph_metrics(void *context, lh_u16_t font, lh_u32_t codepoint,
                                                   lh_u16_t *advance, lh_s16_t *bearing_x,
                                                   lh_s16_t *bearing_y, lh_u16_t *width,
                                                   lh_u16_t *height);

/** @brief Replace the non-null operation table and rebind the adapted painter. */
void
lh_ui_painter_metrics_adapter_change_ops(lh_ui_painter_metrics_adapter_t *self,
                                         const lh_ui_painter_ops_t *ops);

/**
 * @brief Build the adapter's operation table from the source painter's: the source's
 *        slots where it has them, the adapter's measurement where the source has
 *        metrics and no measurement, and bind the adapted painter to it.
 * @param self The adapter.
 */
void
lh_ui_painter_metrics_adapter_bind_ops(lh_ui_painter_metrics_adapter_t *self);

/**
 * @brief Replace the borrowed source and rebuild the forwarded operation table.
 * The new source is not ::lh_null and must not be this adapter's own painter.
 * Pass the same source again after changing its mutable operation table.
 */
void
lh_ui_painter_metrics_adapter_change_source(lh_ui_painter_metrics_adapter_t *self,
                                            lh_ui_painter_t *source);

/**
 * @brief Initialize over a distinct source painter that remains alive while the adapter is used.
 * @param self Not ::lh_null.
 * @param source Not ::lh_null and not this adapter's own painter.
 */
void
lh_ui_painter_metrics_adapter_init(lh_ui_painter_metrics_adapter_t *self, lh_ui_painter_t *source);

LH_COMPILER_EXTERN_C_END

#endif
