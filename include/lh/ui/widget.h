/**
 * @file widget.h
 * @brief Non-owning UI widget handle: ::lh_ui_widget_t.
 *
 * Binds any caller-owned widget instance (`lh_ui_button_t`, `lh_ui_label_t`,
 * `lh_ui_list_t`, or a custom widget) to its ::lh_ui_widget_api_t contract
 * without allocating or imposing a fat base struct.
 */

#ifndef LH_UI_WIDGET_H
#define LH_UI_WIDGET_H

#include <lh/ui/widget/fields.h>
#include <lh/ui/widget/api.h>

/** @copybrief lh_ui_widget */
typedef struct lh_ui_widget lh_ui_widget_t;

/**
 * @struct lh_ui_widget
 * @brief Non-owning pair of widget contract table and instance pointer.
 */
struct lh_ui_widget
{
    /** Members: ::lh_ui_widget_fields. */
    lh_ui_widget_fields(lh_ui_widget_api_t, lh_ptr, lh_u16_t, lh_bool_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The widget's contract table. */
const lh_ui_widget_api_t *
lh_ui_widget_get_api(const lh_ui_widget_t *self);

/** @brief Store the widget's contract table. */
lh_void
lh_ui_widget_set_api(lh_ui_widget_t *self, const lh_ui_widget_api_t *api);

/** @brief The caller-owned widget instance pointer. */
lh_ptr
lh_ui_widget_get_instance(const lh_ui_widget_t *self);

/** @brief Store the caller-owned widget instance pointer. */
lh_void
lh_ui_widget_set_instance(lh_ui_widget_t *self, lh_ptr instance);

/** @brief Proportional grow weight inside ::lh_ui_layout_t (`0` = fixed size). */
lh_u16_t
lh_ui_widget_get_flex(const lh_ui_widget_t *self);

/** @brief Store the proportional grow weight inside ::lh_ui_layout_t. */
lh_void
lh_ui_widget_set_flex(lh_ui_widget_t *self, lh_u16_t flex);

/** @brief True when @p self accepts input events and focus (level 1). */
lh_bool_t
lh_ui_widget_is_enabled(const lh_ui_widget_t *self);

/** @brief Enable or disable input and focus routing for @p self (level 1). */
lh_void
lh_ui_widget_set_enabled(lh_ui_widget_t *self, lh_bool_t enabled);

/** @brief Bind @p self to @p api and @p instance. */
lh_void
lh_ui_widget_init(lh_ui_widget_t *self, const lh_ui_widget_api_t *api, lh_ptr instance);

/** @brief Placement rectangle of @p self (delegates to `api->get_rect`). */
const lh_math_rect_t *
lh_ui_widget_get_rect(const lh_ui_widget_t *self);

/**
 * @brief Measure desired size within @p available into @p out_desired.
 *
 * Falls back to the current `get_rect` size when `api->measure` is ::lh_null.
 */
lh_void
lh_ui_widget_measure(const lh_ui_widget_t *self, const lh_math_size_t *available,
                     lh_math_size_t *out_desired);

/** @brief Arrange @p self at @p rect (no-op when `api->arrange` is ::lh_null). */
lh_void
lh_ui_widget_arrange(lh_ui_widget_t *self, const lh_math_rect_t *rect);

/** @brief Paint @p self into @p canvas (no-op when `api->paint` is ::lh_null). */
lh_void
lh_ui_widget_paint(const lh_ui_widget_t *self, lh_draw_canvas_t *canvas);

/** @brief Route @p event to @p self (returns ::lh_bool_false when `api->try_handle` is ::lh_null).
 */
lh_bool_t
lh_ui_widget_try_handle(lh_ui_widget_t *self, const lh_input_event_t *event);

/** @brief True when @p self can hold keyboard focus (`api->set_active != lh_null`). */
lh_bool_t
lh_ui_widget_is_focusable(const lh_ui_widget_t *self);

/** @brief Set focus active state on @p self (no-op when not focusable). */
lh_void
lh_ui_widget_set_active(lh_ui_widget_t *self, lh_bool_t active);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_WIDGET_H */
