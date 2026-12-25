/**
 * @file panel.h
 * @brief An OS-free UI container panel: ::lh_ui_panel_t.
 *
 * A non-owning box widget with an optional background fill (sharp or rounded),
 * an optional rectangular border, uniform inner padding, and an optional single
 * child ::lh_ui_widget_t. The panel allocates nothing and forwards arrange,
 * paint, input, and focus activation to its child inside the padded content
 * rectangle.
 */

#ifndef LH_UI_PANEL_H
#define LH_UI_PANEL_H

#include <lh/ui/panel/fields.h>
#include <lh/ui/widget.h>

/** @copybrief lh_ui_panel */
typedef struct lh_ui_panel lh_ui_panel_t;

/**
 * @struct lh_ui_panel
 * @brief Non-owning container panel with background, border, padding, and child.
 */
struct lh_ui_panel
{
    /** Members: ::lh_ui_panel_fields. */
    lh_ui_panel_fields(lh_math_rect_t, lh_u32_t, lh_u16_t, lh_u16_t, lh_math_scalar_t,
                       lh_ui_widget_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_panel_get_rect(const lh_ui_panel_t *self);

/** @brief Store the placement rectangle of @p self. */
lh_void
lh_ui_panel_set_rect(lh_ui_panel_t *self, const lh_math_rect_t *rect);

/** @brief Background fill colour (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_panel_get_bg_color(const lh_ui_panel_t *self);

/** @brief Set the background fill colour (`0xRRGGBBAA`). */
lh_void
lh_ui_panel_set_bg_color(lh_ui_panel_t *self, lh_u32_t color);

/** @brief Border colour (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_panel_get_border_color(const lh_ui_panel_t *self);

/** @brief Set the border colour (`0xRRGGBBAA`). */
lh_void
lh_ui_panel_set_border_color(lh_ui_panel_t *self, lh_u32_t color);

/** @brief Border thickness in pixels (`0` disables the border). */
lh_u16_t
lh_ui_panel_get_border_width(const lh_ui_panel_t *self);

/** @brief Set the border thickness in pixels (`0` disables the border). */
lh_void
lh_ui_panel_set_border_width(lh_ui_panel_t *self, lh_u16_t width);

/** @brief Corner radius in pixels for the background fill (`0` for sharp). */
lh_u16_t
lh_ui_panel_get_corner_radius(const lh_ui_panel_t *self);

/** @brief Set the corner radius in pixels for the background fill. */
lh_void
lh_ui_panel_set_corner_radius(lh_ui_panel_t *self, lh_u16_t radius);

/** @brief Uniform inner padding in pixels between border and child. */
lh_math_scalar_t
lh_ui_panel_get_padding(const lh_ui_panel_t *self);

/** @brief Set the uniform inner padding in pixels. */
lh_void
lh_ui_panel_set_padding(lh_ui_panel_t *self, lh_math_scalar_t padding);

/** @brief Non-owning child widget (read-only), or ::lh_null when empty. */
const lh_ui_widget_t *
lh_ui_panel_get_child(const lh_ui_panel_t *self);

/** @brief Non-owning child widget (mutable), or ::lh_null when empty. */
lh_ui_widget_t *
lh_ui_panel_get_child_mut(lh_ui_panel_t *self);

/** @brief Attach a non-owning child widget, or ::lh_null to clear. */
lh_void
lh_ui_panel_set_child(lh_ui_panel_t *self, lh_ui_widget_t *child);

/**
 * @brief Initialize @p self with @p rect and @p bg_color; border, radius,
 *        padding, and child are cleared.
 */
lh_void
lh_ui_panel_init(lh_ui_panel_t *self, const lh_math_rect_t *rect, lh_u32_t bg_color);

/** @brief Convenience setter for both @p width and @p color of the border. */
lh_void
lh_ui_panel_set_border(lh_ui_panel_t *self, lh_u16_t width, lh_u32_t color);

/**
 * @brief Measure desired size within @p available into @p out_desired.
 *
 * When a child is attached, subtracts `2 * (border_width + padding)` from
 * @p available, measures the child, and adds the inset back. Otherwise
 * reports the current rectangle size.
 */
lh_void
lh_ui_panel_measure(const lh_ui_panel_t *self, const lh_math_size_t *available,
                    lh_math_size_t *out_desired);

/**
 * @brief Arrange @p self at @p rect and arrange its child (if any) inside
 *        the rectangle inset by `border_width + padding`.
 */
lh_void
lh_ui_panel_arrange(lh_ui_panel_t *self, const lh_math_rect_t *rect);

/**
 * @brief Paint background (if alpha != 0), border (if width > 0), and child
 *        (if attached) into @p canvas.
 */
lh_void
lh_ui_panel_paint(const lh_ui_panel_t *self, lh_draw_canvas_t *canvas);

/** @brief Forward @p event to the child widget (returns ::lh_bool_false when empty). */
lh_bool_t
lh_ui_panel_try_handle(lh_ui_panel_t *self, const lh_input_event_t *event);

/** @brief Forward focus active state to the child widget (no-op when empty). */
lh_void
lh_ui_panel_set_active(lh_ui_panel_t *self, lh_bool_t active);

/** @brief Component contract table for binding ::lh_ui_panel_t as ::lh_ui_widget_t. */
const lh_ui_widget_api_t *
lh_ui_panel_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_PANEL_H */
