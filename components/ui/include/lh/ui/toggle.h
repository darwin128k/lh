/**
 * @file toggle.h
 * @brief An OS-free UI switch/toggle control: ::lh_ui_toggle_t.
 *
 * Non-owning boolean switch widget with off/on track colours, a sliding thumb,
 * hover and keyboard focus states, and a synchronous change callback.
 */

#ifndef LH_UI_TOGGLE_H
#define LH_UI_TOGGLE_H

#include <lh/ui/toggle/fields.h>
#include <lh/ui/widget/api.h>

/** @copybrief lh_ui_toggle */
typedef struct lh_ui_toggle lh_ui_toggle_t;

/** @brief Called when the checked state of @p toggle changes. */
typedef lh_void
lh_ui_toggle_change_fn(lh_ui_toggle_t *toggle, lh_bool_t checked, lh_ptr context);

/** @copybrief lh_ui_toggle_change_fn */
typedef lh_ui_toggle_change_fn *lh_ui_toggle_change_fn_ptr;

/**
 * @struct lh_ui_toggle
 * @brief OS-free boolean toggle switch widget.
 */
struct lh_ui_toggle
{
    /** Members: ::lh_ui_toggle_fields. */
    lh_ui_toggle_fields(lh_math_rect_t, lh_bool_t, lh_u32_t, lh_u16_t, lh_ui_toggle_change_fn,
                        lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_toggle_get_rect(const lh_ui_toggle_t *self);

/** @brief Store the placement rectangle of @p self. */
lh_void
lh_ui_toggle_set_rect(lh_ui_toggle_t *self, const lh_math_rect_t *rect);

/** @brief True when @p self is toggled on. */
lh_bool_t
lh_ui_toggle_is_checked(const lh_ui_toggle_t *self);

/** @brief Set the checked state of @p self without firing the callback. */
lh_void
lh_ui_toggle_set_checked(lh_ui_toggle_t *self, lh_bool_t checked);

/** @brief True when pointer is hovering over @p self. */
lh_bool_t
lh_ui_toggle_is_hovered(const lh_ui_toggle_t *self);

/** @brief Set hover state of @p self. */
lh_void
lh_ui_toggle_set_hovered(lh_ui_toggle_t *self, lh_bool_t hovered);

/** @brief True when @p self holds keyboard focus. */
lh_bool_t
lh_ui_toggle_is_active(const lh_ui_toggle_t *self);

/** @brief Set keyboard focus state of @p self. */
lh_void
lh_ui_toggle_set_active(lh_ui_toggle_t *self, lh_bool_t active);

/** @brief Track colour when unchecked (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_toggle_get_off_color(const lh_ui_toggle_t *self);

/** @brief Track colour when checked (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_toggle_get_on_color(const lh_ui_toggle_t *self);

/** @brief Thumb colour (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_toggle_get_thumb_color(const lh_ui_toggle_t *self);

/** @brief Border colour (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_toggle_get_border_color(const lh_ui_toggle_t *self);

/** @brief Focus outline colour (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_toggle_get_focus_color(const lh_ui_toggle_t *self);

/** @brief Set track, thumb, and border colours of @p self. */
lh_void
lh_ui_toggle_set_colors(lh_ui_toggle_t *self, lh_u32_t off_color, lh_u32_t on_color,
                        lh_u32_t thumb_color, lh_u32_t border_color);

/** @brief Set keyboard focus outline colour of @p self. */
lh_void
lh_ui_toggle_set_focus_color(lh_ui_toggle_t *self, lh_u32_t focus_color);

/** @brief Corner radius in pixels (`0` for sharp rectangle). */
lh_u16_t
lh_ui_toggle_get_corner_radius(const lh_ui_toggle_t *self);

/** @brief Set corner radius in pixels. */
lh_void
lh_ui_toggle_set_corner_radius(lh_ui_toggle_t *self, lh_u16_t radius);

/** @brief Change callback of @p self, or ::lh_null. */
lh_ui_toggle_change_fn_ptr
lh_ui_toggle_get_on_change(const lh_ui_toggle_t *self);

/** @brief User context passed to the change callback. */
lh_ptr
lh_ui_toggle_get_change_context(const lh_ui_toggle_t *self);

/** @brief Set the change callback and its @p context. */
lh_void
lh_ui_toggle_set_on_change(lh_ui_toggle_t *self, lh_ui_toggle_change_fn_ptr fn, lh_ptr context);

/** @brief Initialize @p self at @p rect with initial @p checked state and default colours. */
lh_void
lh_ui_toggle_init(lh_ui_toggle_t *self, const lh_math_rect_t *rect, lh_bool_t checked);

/** @brief Paint @p self into @p canvas. */
lh_void
lh_ui_toggle_paint(const lh_ui_toggle_t *self, lh_draw_canvas_t *canvas);

/** @brief Handle pointer, click, or activate event; returns true if visual state changed. */
lh_bool_t
lh_ui_toggle_try_handle(lh_ui_toggle_t *self, const lh_input_event_t *event);

/** @brief Component contract table for binding ::lh_ui_toggle_t as ::lh_ui_widget_t. */
const lh_ui_widget_api_t *
lh_ui_toggle_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_TOGGLE_H */
