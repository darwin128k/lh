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

/** @brief Initialize an undecorated panel and copy its local bounds. */
void
lh_ui_panel_init(lh_ui_panel_t *self, const lh_ui_rect_t *bounds);

/** @brief Get the object used to attach the panel and its children to the scene. */
lh_ui_object_t *
lh_ui_panel_get_object(lh_ui_panel_t *self);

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
