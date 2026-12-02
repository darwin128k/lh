/** @file fields.h @brief Fields of ::lh_ui_theme_t. */
#ifndef LH_UI_THEME_FIELDS_H
#define LH_UI_THEME_FIELDS_H

#define lh_ui_theme_fields(rule_ptr_type, count_type, style_ptr_type)                              \
    rule_ptr_type rules;                                                                           \
    count_type count;                                                                              \
    style_ptr_type fallback
#endif
