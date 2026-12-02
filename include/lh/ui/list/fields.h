/** @file fields.h @brief Fields of ::lh_ui_list_t. */
#ifndef LH_UI_LIST_FIELDS_H
#define LH_UI_LIST_FIELDS_H

#define lh_ui_list_fields(view_type, object_ptr_type, capacity, virtual_type)                      \
    view_type view;                                                                                \
    object_ptr_type pointer_rows[capacity];                                                        \
    virtual_type *virtual_source;                                                                  \
    lh_u8_t pointer_ids[capacity];                                                                 \
    lh_u8_t pointer_active[capacity]
#endif
