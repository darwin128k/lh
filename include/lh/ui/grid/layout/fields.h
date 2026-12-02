/** @file fields.h @brief Fields of ::lh_ui_grid_layout_t. */
#ifndef LH_UI_GRID_LAYOUT_FIELDS_H
#define LH_UI_GRID_LAYOUT_FIELDS_H

#define lh_ui_grid_layout_fields(object_type, columns_type, alignment_type, extent_type,           \
                                 widths_ptr_type, count_type, spans_ptr_type,                      \
                                 row_heights_ptr_type)                                             \
    object_type object;                                                                            \
    columns_type column_count;                                                                     \
    widths_ptr_type column_widths;                                                                 \
    count_type column_width_count;                                                                 \
    spans_ptr_type column_spans;                                                                   \
    count_type column_span_count;                                                                  \
    row_heights_ptr_type row_heights;                                                              \
    count_type row_height_count;                                                                   \
    alignment_type horizontal_alignment;                                                           \
    alignment_type vertical_alignment;                                                             \
    extent_type column_gap;                                                                        \
    extent_type row_gap;                                                                           \
    extent_type padding_top;                                                                       \
    extent_type padding_right;                                                                     \
    extent_type padding_bottom;                                                                    \
    extent_type padding_left
#endif
