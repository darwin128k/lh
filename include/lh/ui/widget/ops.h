/**
 * @file ops.h
 * @brief Component contract table for UI widgets: ::lh_ui_widget_ops_t.
 *
 * Any UI widget (built-in or user-defined) fills this slot table without
 * modifying `lh/core` or `lh/ui`. Only `get_rect` is required; optional slots
 * define explicit fallback behaviour when ::lh_null.
 */

#ifndef LH_UI_WIDGET_OPS_H
#define LH_UI_WIDGET_OPS_H

#include <lh/core/draw/canvas.h>
#include <lh/core/input/event.h>
#include <lh/ui/widget/ops/fields.h>

/** @brief Return the widget's current placement rectangle. */
typedef const lh_math_rect_t *(lh_ui_widget_get_rect_fn)(const lh_ptr instance);

/** @brief Measure desired size within @p available into @p out_desired. */
typedef lh_void(lh_ui_widget_measure_fn)(const lh_ptr instance, const lh_math_size_t *available,
                                         lh_math_size_t *out_desired);

/** @brief Place the widget at @p rect. */
typedef lh_void(lh_ui_widget_arrange_fn)(lh_ptr instance, const lh_math_rect_t *rect);

/** @brief Paint the widget into @p canvas. */
typedef lh_void(lh_ui_widget_paint_fn)(const lh_ptr instance, lh_draw_canvas_t *canvas);

/** @brief Consume one semantic input event; return true when look may have changed. */
typedef lh_bool_t(lh_ui_widget_try_handle_fn)(lh_ptr instance, const lh_input_event_t *event);

/** @brief Set focus active state (leave ::lh_null for non-focusable widgets). */
typedef lh_void(lh_ui_widget_set_active_fn)(lh_ptr instance, lh_bool_t active);

/** @copybrief lh_ui_widget_ops */
typedef struct lh_ui_widget_ops lh_ui_widget_ops_t;

/**
 * @struct lh_ui_widget_ops
 * @brief Slot table describing how to measure, arrange, paint and route input
 *        for one widget type.
 */
struct lh_ui_widget_ops
{
    /** Members: ::lh_ui_widget_ops_fields. */
    lh_ui_widget_ops_fields(lh_ui_widget_get_rect_fn, lh_ui_widget_measure_fn,
                            lh_ui_widget_arrange_fn, lh_ui_widget_paint_fn,
                            lh_ui_widget_try_handle_fn, lh_ui_widget_set_active_fn);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Initialize all slots of @p self to ::lh_null. */
lh_void
lh_ui_widget_ops_init(lh_ui_widget_ops_t *self);

/** @brief True when @p self has its required `get_rect` slot set. */
lh_bool_t
lh_ui_widget_ops_is_valid(const lh_ui_widget_ops_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_WIDGET_OPS_H */
