/**
 * @file fields.h
 * @brief Member fields of ::lh_ui_widget_ops_t.
 */

#ifndef LH_UI_WIDGET_OPS_FIELDS_H
#define LH_UI_WIDGET_OPS_FIELDS_H

/**
 * @def lh_ui_widget_ops_fields
 * @brief Slot table for a UI widget implementation:
 *
 * - `get_rect`   — required: returns the widget's placement rectangle;
 * - `measure`    — optional: computes desired size for available space;
 * - `arrange`    — optional: updates the widget's placement rectangle;
 * - `paint`      — optional: emits draw commands into a canvas;
 * - `try_handle` — optional: consumes a semantic input event;
 * - `set_active` — optional: marks focus state (null = not focusable).
 */
#define lh_ui_widget_ops_fields(get_rect_fn, measure_fn, arrange_fn, paint_fn, try_handle_fn,      \
                                set_active_fn)                                                     \
    get_rect_fn *get_rect;                                                                         \
    measure_fn *measure;                                                                           \
    arrange_fn *arrange;                                                                           \
    paint_fn *paint;                                                                               \
    try_handle_fn *try_handle;                                                                     \
    set_active_fn *set_active

#endif /* LH_UI_WIDGET_OPS_FIELDS_H */
