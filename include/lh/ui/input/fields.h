/** @file fields.h @brief Fields of ::lh_ui_input_t. */
#ifndef LH_UI_INPUT_FIELDS_H
#define LH_UI_INPUT_FIELDS_H

#define lh_ui_input_fields(action_type, codepoint_type, text_action_type)                          \
    action_type pressed;                                                                           \
    action_type held;                                                                              \
    codepoint_type text_codepoint;                                                                 \
    text_action_type text_action
#endif
