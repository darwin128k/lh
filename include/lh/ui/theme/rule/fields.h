/** @file fields.h @brief Fields of ::lh_ui_theme_rule_t. */
#ifndef LH_UI_THEME_RULE_FIELDS_H
#define LH_UI_THEME_RULE_FIELDS_H

#define lh_ui_theme_rule_fields(match_type, context_type, style_ptr_type)                          \
    match_type match;                                                                              \
    context_type context;                                                                          \
    style_ptr_type style
#endif
