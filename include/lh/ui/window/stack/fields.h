/** @file fields.h @brief Fields of ::lh_ui_window_stack_t. */
#ifndef LH_UI_WINDOW_STACK_FIELDS_H
#define LH_UI_WINDOW_STACK_FIELDS_H

#define lh_ui_window_stack_fields(object_type, window_ptr_type)                                    \
    object_type object;                                                                            \
    window_ptr_type active
#endif
