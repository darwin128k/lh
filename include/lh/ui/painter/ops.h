/**
 * @file ops.h
 * @brief ::lh_ui_painter_ops_t — operations a UI rendering backend provides.
 */

#ifndef LH_UI_PAINTER_OPS_H
#define LH_UI_PAINTER_OPS_H

#include <lh/ui/painter/cb.h>
#include <lh/ui/painter/ops/fields.h>
#include <lh/ui/rect.h>

typedef struct lh_ui_painter_ops
{
    lh_ui_painter_ops_fields(lh_ui_painter_clip_fn, lh_ui_painter_fill_rect_fn,
                             lh_ui_painter_text_fn, lh_ui_painter_measure_text_fn,
                             lh_ui_painter_image_fn, lh_ui_painter_opacity_fn,
                             lh_ui_painter_image_size_fn, lh_ui_painter_font_metrics_fn,
                             lh_ui_painter_glyph_metrics_fn);
} lh_ui_painter_ops_t;

/** @brief The clip slot. @param self Not ::lh_null. */
lh_ui_painter_clip_cb lh_ui_painter_ops_get_set_clip(const lh_ui_painter_ops_t *self);
/** @brief Set the clip slot. @param self Not ::lh_null. */
void lh_ui_painter_ops_set_set_clip(lh_ui_painter_ops_t *self, lh_ui_painter_clip_cb callback);
/** @brief The fill slot. @param self Not ::lh_null. */
lh_ui_painter_fill_rect_cb lh_ui_painter_ops_get_fill_rect(const lh_ui_painter_ops_t *self);
/** @brief Set the fill slot. @param self Not ::lh_null. */
void lh_ui_painter_ops_set_fill_rect(lh_ui_painter_ops_t *self, lh_ui_painter_fill_rect_cb callback);
/** @brief The text slot. @param self Not ::lh_null. */
lh_ui_painter_text_cb lh_ui_painter_ops_get_draw_text(const lh_ui_painter_ops_t *self);
/** @brief Set the text slot. @param self Not ::lh_null. */
void lh_ui_painter_ops_set_draw_text(lh_ui_painter_ops_t *self, lh_ui_painter_text_cb callback);
/** @brief The optional font measurement slot. @param self Not ::lh_null. */
lh_ui_painter_measure_text_cb lh_ui_painter_ops_get_measure_text(const lh_ui_painter_ops_t *self);
/** @brief Set the optional font measurement slot. @param self Not ::lh_null. */
void lh_ui_painter_ops_set_measure_text(lh_ui_painter_ops_t *self,
                                        lh_ui_painter_measure_text_cb callback);
/** @brief The image slot. @param self Not ::lh_null. */
lh_ui_painter_image_cb lh_ui_painter_ops_get_draw_image(const lh_ui_painter_ops_t *self);
/** @brief Set the image slot. @param self Not ::lh_null. */
void lh_ui_painter_ops_set_draw_image(lh_ui_painter_ops_t *self, lh_ui_painter_image_cb callback);
/** @brief The optional opacity slot. @param self Not ::lh_null. */
lh_ui_painter_opacity_cb lh_ui_painter_ops_get_set_opacity(const lh_ui_painter_ops_t *self);
/** @brief Set the optional opacity slot. @param self Not ::lh_null. */
void lh_ui_painter_ops_set_set_opacity(lh_ui_painter_ops_t *self,
                                       lh_ui_painter_opacity_cb callback);
/** @brief Optional image intrinsic-size slot. @param self Not ::lh_null. */
lh_ui_painter_image_size_cb lh_ui_painter_ops_get_image_size(const lh_ui_painter_ops_t *self);
/** @brief Set the optional image intrinsic-size slot. @param self Not ::lh_null. */
void lh_ui_painter_ops_set_image_size(lh_ui_painter_ops_t *self,
                                      lh_ui_painter_image_size_cb callback);
/** @brief Optional font line metrics slot. @param self Not ::lh_null. */
lh_ui_painter_font_metrics_cb lh_ui_painter_ops_get_font_metrics(const lh_ui_painter_ops_t *self);
/** @brief Set the optional font line metrics slot. @param self Not ::lh_null. */
void lh_ui_painter_ops_set_font_metrics(lh_ui_painter_ops_t *self,
                                        lh_ui_painter_font_metrics_cb callback);
/** @brief Optional glyph metrics slot. @param self Not ::lh_null. */
lh_ui_painter_glyph_metrics_cb lh_ui_painter_ops_get_glyph_metrics(const lh_ui_painter_ops_t *self);
/** @brief Set the optional glyph metrics slot. @param self Not ::lh_null. */
void lh_ui_painter_ops_set_glyph_metrics(lh_ui_painter_ops_t *self,
                                         lh_ui_painter_glyph_metrics_cb callback);

#endif
