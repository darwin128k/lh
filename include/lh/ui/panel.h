/** @file panel.h @brief A container with a palette gradient and optional drop shadow. */
#ifndef LH_UI_PANEL_H
#define LH_UI_PANEL_H

#include <lh/ui/object.h>
#include <lh/ui/painter.h>
#include <lh/ui/panel/fields.h>

/** @brief An allocation-free panel with caller-owned RGBA colours. */
typedef struct lh_ui_panel
{
    lh_ui_panel_fields(lh_ui_object_t, const lh_u32_t *, lh_u32_t, lh_u8_t, lh_u8_t);
} lh_ui_panel_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Get the object used to attach the panel and its children to the scene. */
lh_ui_object_t *
lh_ui_panel_get_object_mut(lh_ui_panel_t *self);

/** @brief The palette of the panel. @param self Not ::lh_null. */
const lh_u32_t *
lh_ui_panel_get_palette(const lh_ui_panel_t *self);

/** @brief Store @p palette as the palette of the panel. @param self Not ::lh_null. */
void
lh_ui_panel_set_palette(lh_ui_panel_t *self, const lh_u32_t *palette);

/** @brief The shadow color of the panel. @param self Not ::lh_null. */
lh_u32_t
lh_ui_panel_get_shadow_color(const lh_ui_panel_t *self);

/** @brief Store @p shadow_color as the shadow color of the panel. @param self Not ::lh_null. */
void
lh_ui_panel_set_shadow_color(lh_ui_panel_t *self, lh_u32_t shadow_color);

/** @brief The color count of the panel. @param self Not ::lh_null. */
lh_u8_t
lh_ui_panel_get_color_count(const lh_ui_panel_t *self);

/** @brief Store @p color_count as the color count of the panel. @param self Not ::lh_null. */
void
lh_ui_panel_set_color_count(lh_ui_panel_t *self, lh_u8_t color_count);

/** @brief The shadow x of the panel. @param self Not ::lh_null. */
lh_u8_t
lh_ui_panel_get_shadow_x(const lh_ui_panel_t *self);

/** @brief Store @p shadow_x as the shadow x of the panel. @param self Not ::lh_null. */
void
lh_ui_panel_set_shadow_x(lh_ui_panel_t *self, lh_u8_t shadow_x);

/** @brief The shadow y of the panel. @param self Not ::lh_null. */
lh_u8_t
lh_ui_panel_get_shadow_y(const lh_ui_panel_t *self);

/** @brief Store @p shadow_y as the shadow y of the panel. @param self Not ::lh_null. */
void
lh_ui_panel_set_shadow_y(lh_ui_panel_t *self, lh_u8_t shadow_y);

/** @brief Initialize an undecorated panel and copy its local bounds. */
void
lh_ui_panel_init(lh_ui_panel_t *self, const lh_ui_rect_t *bounds);

/**
 * @brief Set the vertical colour bands and invalidate the panel.
 *
 * The caller keeps @p palette alive while the panel is visible. One colour
 * makes a solid background. Zero colours clears the background and shadow.
 * Call again after editing the palette in place.
 */
void
lh_ui_panel_set_background(lh_ui_panel_t *self, const lh_u32_t *palette, lh_u8_t color_count);

/**
 * @brief Set the shadow offset to the right and down, in pixels.
 *
 * The shadow occupies space inside the panel's bounds. A transparent colour
 * or two zero offsets turns it off. Child positions are relative to the
 * panel's full bounds and can be inset by the caller.
 */
void
lh_ui_panel_set_shadow(lh_ui_panel_t *self, lh_u8_t x, lh_u8_t y, lh_u32_t rgba);

/** @brief Paint the shadow followed by the background through the scene painter. */
void
lh_ui_panel_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                  const lh_ui_rect_t *bounds, lh_bool_t focused);

LH_COMPILER_EXTERN_C_END

#endif
