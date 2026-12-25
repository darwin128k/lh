/**
 * @file fields.h
 * @brief Member fields of ::lh_ui_group_t.
 */

#ifndef LH_UI_GROUP_FIELDS_H
#define LH_UI_GROUP_FIELDS_H

/**
 * @def lh_ui_group_fields
 * @brief Non-owning container of heterogeneous ::lh_ui_widget_t entries:
 *
 * - `rect`    — bounding rectangle of the group;
 * - `widgets` — caller-owned array of ::lh_ui_widget_t;
 * - `count`   — number of entries in `widgets`;
 * - `active`  — index of the focused widget, or `-1` when none;
 * - `layout`  — optional ::lh_ui_layout_t applied on arrange/measure;
 * - `grid`    — optional ::lh_ui_grid_t applied on arrange/measure;
 * - `wrap`    — optional ::lh_ui_wrap_t applied on arrange/measure.
 */
#define lh_ui_group_fields(rect_type, widget_type, size_type, index_type, layout_type, grid_type,  \
                           wrap_type)                                                              \
    rect_type rect;                                                                                \
    widget_type *widgets;                                                                          \
    size_type count;                                                                               \
    index_type active;                                                                             \
    const layout_type *layout;                                                                     \
    const grid_type *grid;                                                                         \
    const wrap_type *wrap

#endif /* LH_UI_GROUP_FIELDS_H */
