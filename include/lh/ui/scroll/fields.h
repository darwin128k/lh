/**
 * @file fields.h
 * @brief Members of ::lh_ui_scroll_t.
 */

#ifndef LH_UI_SCROLL_FIELDS_H
#define LH_UI_SCROLL_FIELDS_H

/**
 * @def lh_ui_scroll_fields
 * @brief Viewport bounds, content size, scroll offsets, wheel step, and
 *        non-owning child widget.
 *
 * @param rect_type   ::lh_math_rect_t.
 * @param size_type   ::lh_math_size_t.
 * @param scalar_type ::lh_math_scalar_t.
 * @param widget_type ::lh_ui_widget_t.
 */
#define lh_ui_scroll_fields(rect_type, size_type, scalar_type, widget_type)                        \
    rect_type rect;                                                                                \
    size_type content_size;                                                                        \
    scalar_type scroll_x;                                                                          \
    scalar_type scroll_y;                                                                          \
    scalar_type wheel_step;                                                                        \
    widget_type *child

#endif /* LH_UI_SCROLL_FIELDS_H */
