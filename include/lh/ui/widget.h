/**
 * @file widget.h
 * @brief Non-owning UI widget handle: ::lh_ui_widget_t.
 *
 * Binds any caller-owned widget instance (`lh_ui_button_t`, `lh_ui_label_t`,
 * `lh_ui_list_t`, or a custom widget) to its ::lh_ui_widget_ops_t contract
 * without allocating or imposing a fat base struct.
 */

#ifndef LH_UI_WIDGET_H
#define LH_UI_WIDGET_H

#include <lh/ui/widget/fields.h>
#include <lh/ui/widget/ops.h>

/** @copybrief lh_ui_widget */
typedef struct lh_ui_widget lh_ui_widget_t;

/**
 * @struct lh_ui_widget
 * @brief Non-owning pair of widget contract table and instance pointer.
 */
struct lh_ui_widget
{
    /** Members: ::lh_ui_widget_fields. */
    lh_ui_widget_fields(lh_ui_widget_ops_t, lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The widget's contract table. */
const lh_ui_widget_ops_t *
lh_ui_widget_get_ops(const lh_ui_widget_t *self);

/** @brief Store the widget's contract table. */
lh_void
lh_ui_widget_set_ops(lh_ui_widget_t *self, const lh_ui_widget_ops_t *ops);

/** @brief The caller-owned widget instance pointer. */
lh_ptr
lh_ui_widget_get_instance(const lh_ui_widget_t *self);

/** @brief Store the caller-owned widget instance pointer. */
lh_void
lh_ui_widget_set_instance(lh_ui_widget_t *self, lh_ptr instance);

/** @brief Bind @p self to @p ops and @p instance. */
lh_void
lh_ui_widget_init(lh_ui_widget_t *self, const lh_ui_widget_ops_t *ops, lh_ptr instance);

/** @brief Placement rectangle of @p self (delegates to `ops->get_rect`). */
const lh_math_rect_t *
lh_ui_widget_get_rect(const lh_ui_widget_t *self);

/**
 * @brief Measure desired size within @p available into @p out_desired.
 *
 * Falls back to the current `get_rect` size when `ops->measure` is ::lh_null.
 */
lh_void
lh_ui_widget_measure(const lh_ui_widget_t *self, const lh_math_size_t *available,
                     lh_math_size_t *out_desired);

/** @brief Arrange @p self at @p rect (no-op when `ops->arrange` is ::lh_null). */
lh_void
lh_ui_widget_arrange(lh_ui_widget_t *self, const lh_math_rect_t *rect);

/** @brief Paint @p self into @p canvas (no-op when `ops->paint` is ::lh_null). */
lh_void
lh_ui_widget_paint(const lh_ui_widget_t *self, lh_draw_canvas_t *canvas);

/** @brief Route @p event to @p self (returns ::lh_bool_false when `ops->try_handle` is ::lh_null).
 */
lh_bool_t
lh_ui_widget_try_handle(lh_ui_widget_t *self, const lh_input_event_t *event);

/** @brief True when @p self can hold keyboard focus (`ops->set_active != lh_null`). */
lh_bool_t
lh_ui_widget_is_focusable(const lh_ui_widget_t *self);

/** @brief Set focus active state on @p self (no-op when not focusable). */
lh_void
lh_ui_widget_set_active(lh_ui_widget_t *self, lh_bool_t active);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_WIDGET_H */
