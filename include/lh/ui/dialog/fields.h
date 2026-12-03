/** @file fields.h @brief Fields of ::lh_ui_dialog_t. */
#ifndef LH_UI_DIALOG_FIELDS_H
#define LH_UI_DIALOG_FIELDS_H

#define lh_ui_dialog_fields(object_type, object_ptr_type, bool_type)                               \
    object_type object;                                                                            \
    object_ptr_type previous_focus;                                                                \
    object_ptr_type previous_focus_scope;                                                          \
    bool_type open

#endif
