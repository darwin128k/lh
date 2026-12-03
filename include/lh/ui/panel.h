/**
 * @file panel.h
 * @brief ::lh_ui_panel_t — a container: a box whose background may carry a stepped
 *        gradient.
 *
 * A panel is a box (`lh/ui/box.h`): its style's shadow, background, border and
 * padding, as every object's. Over the background, inside the border, it may lay a
 * palette of colours as a vertical stepped gradient (::lh_ui_painter_fill_gradient),
 * as CSS lays a `background-image` over a `background-color`. A panel with no style
 * lays the gradient over its whole bounds. The palette is the caller's: it stays
 * alive and unchanged while the panel shows it. Children are attached to the panel's
 * object and placed relative to its bounds.
 */

#ifndef LH_UI_PANEL_H
#define LH_UI_PANEL_H

#include <lh/ui/object.h>
#include <lh/ui/painter.h>
#include <lh/ui/panel/fields.h>

/** @brief An allocation-free panel with a caller-owned palette. */
typedef struct lh_ui_panel
{
    lh_ui_panel_fields(lh_ui_object_t, const lh_u32_t *, lh_u8_t);
} lh_ui_panel_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Get the object used to attach the panel and its children to the scene. */
lh_ui_object_t *
lh_ui_panel_get_object_mut(lh_ui_panel_t *self);

/** @brief The panel's object, read-only. @param self Not checked. */
const lh_ui_object_t *
lh_ui_panel_get_object(const lh_ui_panel_t *self);

/** @brief The palette of the panel. @param self Not ::lh_null. */
const lh_u32_t *
lh_ui_panel_get_palette(const lh_ui_panel_t *self);

/** @brief Store @p palette as the palette of the panel. @param self Not ::lh_null. */
void
lh_ui_panel_set_palette(lh_ui_panel_t *self, const lh_u32_t *palette);

/** @brief The color count of the panel. @param self Not ::lh_null. */
lh_u8_t
lh_ui_panel_get_color_count(const lh_ui_panel_t *self);

/** @brief Store @p color_count as the color count of the panel. @param self Not ::lh_null. */
void
lh_ui_panel_set_color_count(lh_ui_panel_t *self, lh_u8_t color_count);

/**
 * @brief Where the gradient lies: inside the border of the panel's style
 *        (::lh_ui_box_get_inner), or the whole of @p bounds for a panel with no
 *        style.
 *
 * @param self   Not checked.
 * @param bounds Where the panel is painted; not checked.
 * @param face   Receives the rectangle; not checked.
 */
void
lh_ui_panel_get_face(const lh_ui_panel_t *self, const lh_math_rect_t *bounds, lh_math_rect_t *face);

/** @brief Initialize a panel with no palette and copy its local bounds; its box casts
 *         its style's shadow. */
void
lh_ui_panel_init(lh_ui_panel_t *self, const lh_math_rect_t *bounds);

/**
 * @brief Set the vertical colour bands and invalidate the panel.
 *
 * The caller keeps @p palette alive while the panel is visible. Zero colours lays
 * no gradient: the style's background shows. Call again after editing the palette
 * in place.
 */
void
lh_ui_panel_set_background(lh_ui_panel_t *self, const lh_u32_t *palette, lh_u8_t color_count);

/**
 * @brief Paint the panel: its box from its style (::lh_ui_box_try_paint_object),
 *        then the gradient of its palette over its face (::lh_ui_panel_get_face).
 */
void
lh_ui_panel_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                  const lh_math_rect_t *bounds, lh_bool_t focused);

LH_COMPILER_EXTERN_C_END

#endif
