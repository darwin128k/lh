/** @file fields.h @brief Fields of ::lh_ui_progress_t. */
#ifndef LH_UI_PROGRESS_FIELDS_H
#define LH_UI_PROGRESS_FIELDS_H

#define lh_ui_progress_fields(object_type, value_type, bool_type)                                  \
    object_type object;                                                                            \
    value_type minimum;                                                                            \
    value_type maximum;                                                                            \
    value_type value;                                                                              \
    bool_type vertical
#endif
