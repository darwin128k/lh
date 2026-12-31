/**
 * @file scroll.h
 * @brief An OS-free scrollable viewport container: ::lh_ui_scroll_t.
 *
 * Clips its child ::lh_ui_widget_t to the viewport rectangle, shifts drawing
 * by `(-scroll_x, -scroll_y)` via ::lh_draw_canvas_translate, handles wheel
 * scrolling, and remaps pointer/click coordinates into child space.
 */

#ifndef LH_UI_SCROLL_H
#define LH_UI_SCROLL_H

#include <lh/ui/scroll/fields.h>
#include <lh/ui/widget.h>

/** @copybrief lh_ui_scroll */
typedef struct lh_ui_scroll lh_ui_scroll_t;

/**
 * @struct lh_ui_scroll
 * @brief Non-owning scrollable viewport over a single child widget.
 */
struct lh_ui_scroll
{
    /** Members: ::lh_ui_scroll_fields. */
    lh_ui_scroll_fields(lh_math_rect_t, lh_math_size_t, lh_math_scalar_t, lh_ui_widget_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Viewport placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_scroll_get_rect(const lh_ui_scroll_t *self);

/** @brief Store the viewport placement rectangle of @p self. */
lh_void
lh_ui_scroll_set_rect(lh_ui_scroll_t *self, const lh_math_rect_t *rect);

/** @brief Total content size of the child. */
const lh_math_size_t *
lh_ui_scroll_get_content_size(const lh_ui_scroll_t *self);

/** @brief Store the total content size and re-clamp scroll offsets. */
lh_void
lh_ui_scroll_set_content_size(lh_ui_scroll_t *self, const lh_math_size_t *size);

/** @brief Current horizontal scroll offset in pixels (`>= 0`). */
lh_math_scalar_t
lh_ui_scroll_get_scroll_x(const lh_ui_scroll_t *self);

/** @brief Set horizontal scroll offset, clamped to `[0, max_scroll_x]`. */
lh_void
lh_ui_scroll_set_scroll_x(lh_ui_scroll_t *self, lh_math_scalar_t scroll_x);

/** @brief Current vertical scroll offset in pixels (`>= 0`). */
lh_math_scalar_t
lh_ui_scroll_get_scroll_y(const lh_ui_scroll_t *self);

/** @brief Set vertical scroll offset, clamped to `[0, max_scroll_y]`. */
lh_void
lh_ui_scroll_set_scroll_y(lh_ui_scroll_t *self, lh_math_scalar_t scroll_y);

/** @brief Pixels scrolled per wheel notch (default `24`). */
lh_math_scalar_t
lh_ui_scroll_get_wheel_step(const lh_ui_scroll_t *self);

/** @brief Set pixels scrolled per wheel notch. */
lh_void
lh_ui_scroll_set_wheel_step(lh_ui_scroll_t *self, lh_math_scalar_t step);

/** @brief Non-owning child widget (read-only), or ::lh_null when empty. */
const lh_ui_widget_t *
lh_ui_scroll_get_child(const lh_ui_scroll_t *self);

/** @brief Non-owning child widget (mutable), or ::lh_null when empty. */
lh_ui_widget_t *
lh_ui_scroll_get_child_mut(lh_ui_scroll_t *self);

/** @brief Attach a non-owning child widget, or ::lh_null to clear. */
lh_void
lh_ui_scroll_set_child(lh_ui_scroll_t *self, lh_ui_widget_t *child);

/** @brief Maximum horizontal scroll offset (`max(0, content.w - viewport.w)`). */
lh_math_scalar_t
lh_ui_scroll_get_max_scroll_x(const lh_ui_scroll_t *self);

/** @brief Maximum vertical scroll offset (`max(0, content.h - viewport.h)`). */
lh_math_scalar_t
lh_ui_scroll_get_max_scroll_y(const lh_ui_scroll_t *self);

/**
 * @brief Initialize @p self with viewport @p rect and optional @p child.
 */
lh_void
lh_ui_scroll_init(lh_ui_scroll_t *self, const lh_math_rect_t *rect, lh_ui_widget_t *child);

/**
 * @brief Measure desired size within @p available into @p out_desired
 *        (clamped to @p available when a child is present).
 */
lh_void
lh_ui_scroll_measure(const lh_ui_scroll_t *self, const lh_math_size_t *available,
                     lh_math_size_t *out_desired);

/**
 * @brief Arrange @p self at @p rect, measure and arrange the child at full
 *        desired size (at least viewport size), and clamp scroll offsets.
 */
lh_void
lh_ui_scroll_arrange(lh_ui_scroll_t *self, const lh_math_rect_t *rect);

/**
 * @brief Clip to viewport, translate by `(-scroll_x, -scroll_y)`, paint the
 *        child widget, and restore state.
 */
lh_void
lh_ui_scroll_paint(const lh_ui_scroll_t *self, lh_draw_canvas_t *canvas);

/**
 * @brief Handle wheel scrolling inside @p rect or forward remapped pointer
 *        events into the child widget.
 */
lh_bool_t
lh_ui_scroll_try_handle(lh_ui_scroll_t *self, const lh_input_event_t *event);

/** @brief Forward focus active state to the child widget. */
lh_void
lh_ui_scroll_set_active(lh_ui_scroll_t *self, lh_bool_t active);

/** @brief Component contract table for binding ::lh_ui_scroll_t as ::lh_ui_widget_t. */
const lh_ui_widget_api_t *
lh_ui_scroll_get_widget_api(void);

/**
 * @brief Compute half-open visible item range `[out_begin, out_end)` for a
 *        uniform-stride list or table scrolled by @p scroll inside @p view_size.
 */
lh_void
lh_ui_visible_range(lh_usize_t count, lh_math_scalar_t stride, lh_math_scalar_t scroll,
                    lh_math_scalar_t view_size, lh_usize_t *out_begin, lh_usize_t *out_end);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_SCROLL_H */
