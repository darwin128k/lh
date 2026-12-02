/** @file fields.h @brief Fields of ::lh_ui_dialog_t. */
#ifndef LH_UI_DIALOG_FIELDS_H
#define LH_UI_DIALOG_FIELDS_H

#define lh_ui_dialog_fields(object_type, window_type, object_ptr_type, extent_type, color_type,    \
                            bool_type)                                                             \
    object_type object;                                                                            \
    window_type window;                                                                            \
    object_ptr_type previous_focus;                                                                \
    object_ptr_type previous_focus_scope;                                                          \
    extent_type window_width;                                                                      \
    extent_type window_height;                                                                     \
    color_type backdrop;                                                                           \
    bool_type open
#endif
