/**
 * @file cb.h
 * @brief Function-pointer macros for the painter backend functions.
 */

#ifndef LH_UI_PAINTER_CB_H
#define LH_UI_PAINTER_CB_H

#include <lh/ui/painter/fn.h>

/** @def lh_ui_painter_clip_cb @brief Pointer to ::lh_ui_painter_clip_fn. */
#define lh_ui_painter_clip_cb lh_ui_painter_clip_fn *
/** @def lh_ui_painter_fill_rect_cb @brief Pointer to ::lh_ui_painter_fill_rect_fn. */
#define lh_ui_painter_fill_rect_cb lh_ui_painter_fill_rect_fn *
/** @def lh_ui_painter_text_cb @brief Pointer to ::lh_ui_painter_text_fn. */
#define lh_ui_painter_text_cb lh_ui_painter_text_fn *
/** @def lh_ui_painter_measure_text_cb @brief Pointer to ::lh_ui_painter_measure_text_fn. */
#define lh_ui_painter_measure_text_cb lh_ui_painter_measure_text_fn *
/** @def lh_ui_painter_font_metrics_cb @brief Pointer to ::lh_ui_painter_font_metrics_fn. */
#define lh_ui_painter_font_metrics_cb lh_ui_painter_font_metrics_fn *
/** @def lh_ui_painter_glyph_metrics_cb @brief Pointer to ::lh_ui_painter_glyph_metrics_fn. */
#define lh_ui_painter_glyph_metrics_cb lh_ui_painter_glyph_metrics_fn *
/** @def lh_ui_painter_image_cb @brief Pointer to ::lh_ui_painter_image_fn. */
#define lh_ui_painter_image_cb lh_ui_painter_image_fn *
/** @def lh_ui_painter_image_size_cb @brief Pointer to ::lh_ui_painter_image_size_fn. */
#define lh_ui_painter_image_size_cb lh_ui_painter_image_size_fn *
/** @def lh_ui_painter_opacity_cb @brief Pointer to ::lh_ui_painter_opacity_fn. */
#define lh_ui_painter_opacity_cb lh_ui_painter_opacity_fn *

#endif
