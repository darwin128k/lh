/** @file fields.h @brief Fields of ::lh_ui_list_virtual_t. */
#ifndef LH_UI_LIST_VIRTUAL_FIELDS_H
#define LH_UI_LIST_VIRTUAL_FIELDS_H

#define lh_ui_list_virtual_fields(object_ptr_type, index_type, bind_cb_type, context_type,         \
                                  capacity)                                                        \
    index_type *indices;                                                                           \
    object_ptr_type const *rows;                                                                   \
    object_ptr_type focused_row;                                                                   \
    bind_cb_type bind;                                                                             \
    context_type context;                                                                          \
    lh_u16_t item_count;                                                                           \
    lh_u16_t row_height;                                                                           \
    index_type selected_index;                                                                     \
    lh_u8_t row_capacity;                                                                          \
    index_type pointer_item_indices[capacity]
#endif
