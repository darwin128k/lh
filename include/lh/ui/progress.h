/**
 * @file progress.h
 * @brief An OS-free horizontal integer progress bar: ::lh_ui_progress_t.
 *
 * Displays progress of @p value within `[min_value, max_value]` using integer-only
 * arithmetic, optional corner radius, and optional 1 px border.
 */

#ifndef LH_UI_PROGRESS_H
#define LH_UI_PROGRESS_H

#include <lh/ui/progress/fields.h>
#include <lh/ui/widget/api.h>

/** @copybrief lh_ui_progress */
typedef struct lh_ui_progress lh_ui_progress_t;

/**
 * @struct lh_ui_progress
 * @brief OS-free horizontal integer progress bar widget.
 */
struct lh_ui_progress
{
    /** Members: ::lh_ui_progress_fields. */
    lh_ui_progress_fields(lh_math_rect_t, lh_s32_t, lh_u32_t, lh_u16_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_progress_get_rect(const lh_ui_progress_t *self);

/** @brief Store placement rectangle of @p self. */
lh_void
lh_ui_progress_set_rect(lh_ui_progress_t *self, const lh_math_rect_t *rect);

/** @brief Minimum range value. */
lh_s32_t
lh_ui_progress_get_min(const lh_ui_progress_t *self);

/** @brief Maximum range value. */
lh_s32_t
lh_ui_progress_get_max(const lh_ui_progress_t *self);

/** @brief Set `[min_value, max_value]` and clamp current value. */
lh_void
lh_ui_progress_set_range(lh_ui_progress_t *self, lh_s32_t min_value, lh_s32_t max_value);

/** @brief Current value clamped to `[min_value, max_value]`. */
lh_s32_t
lh_ui_progress_get_value(const lh_ui_progress_t *self);

/** @brief Set current value clamped to `[min_value, max_value]`. */
lh_void
lh_ui_progress_set_value(lh_ui_progress_t *self, lh_s32_t value);

/** @brief Track background colour (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_progress_get_track_color(const lh_ui_progress_t *self);

/** @brief Filled bar colour (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_progress_get_fill_color(const lh_ui_progress_t *self);

/** @brief Border colour (`0xRRGGBBAA`, `0` disables border). */
lh_u32_t
lh_ui_progress_get_border_color(const lh_ui_progress_t *self);

/** @brief Set track, fill, and border colours of @p self. */
lh_void
lh_ui_progress_set_colors(lh_ui_progress_t *self, lh_u32_t track_color, lh_u32_t fill_color,
                          lh_u32_t border_color);

/** @brief Corner radius in pixels (`0` for sharp rectangle). */
lh_u16_t
lh_ui_progress_get_corner_radius(const lh_ui_progress_t *self);

/** @brief Set corner radius in pixels. */
lh_void
lh_ui_progress_set_corner_radius(lh_ui_progress_t *self, lh_u16_t radius);

/** @brief Initialize @p self at @p rect with `[min_value, max_value]` and @p value. */
lh_void
lh_ui_progress_init(lh_ui_progress_t *self, const lh_math_rect_t *rect, lh_s32_t min_value,
                    lh_s32_t max_value, lh_s32_t value);

/** @brief Paint track, filled portion, and border into @p canvas. */
lh_void
lh_ui_progress_paint(const lh_ui_progress_t *self, lh_draw_canvas_t *canvas);

/** @brief Component contract table for binding ::lh_ui_progress_t as ::lh_ui_widget_t. */
const lh_ui_widget_api_t *
lh_ui_progress_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_PROGRESS_H */
