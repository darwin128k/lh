/** @file fields.h @brief Fields of ::lh_ui_animation_t. */
#ifndef LH_UI_ANIMATION_FIELDS_H
#define LH_UI_ANIMATION_FIELDS_H

#define lh_ui_animation_fields(callback_type, context_type, time_type, value_type, easing_type,    \
                               bool_type)                                                          \
    callback_type value_changed;                                                                   \
    context_type context;                                                                          \
    time_type started_at;                                                                          \
    value_type from;                                                                               \
    value_type to;                                                                                 \
    value_type value;                                                                              \
    value_type duration;                                                                           \
    easing_type easing;                                                                            \
    bool_type running
#endif
