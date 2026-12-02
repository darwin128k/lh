/** @file fields.h @brief Fields of ::lh_ui_scroll_view_t. */
#ifndef LH_UI_SCROLL_VIEW_FIELDS_H
#define LH_UI_SCROLL_VIEW_FIELDS_H

#define lh_ui_scroll_view_fields(layout_type, offset_type, coordinate_type, capacity)              \
    layout_type layout;                                                                            \
    offset_type scroll_offset;                                                                     \
    lh_u16_t content_extent;                                                                       \
    coordinate_type pointer_start_x[capacity];                                                     \
    coordinate_type pointer_start_y[capacity];                                                     \
    coordinate_type pointer_last_position[capacity];                                               \
    lh_u8_t pointer_ids[capacity];                                                                 \
    lh_u8_t pointer_active[capacity];                                                              \
    lh_u8_t pointer_dragging[capacity]
#endif
