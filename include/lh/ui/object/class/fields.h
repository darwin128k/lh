/** @file fields.h @brief Fields of ::lh_ui_object_class_t. */
#ifndef LH_UI_OBJECT_CLASS_FIELDS_H
#define LH_UI_OBJECT_CLASS_FIELDS_H

#define lh_ui_object_class_fields(paint_cb_type, layout_cb_type, activate_cb_type,                 \
                                  focus_move_cb_type, pointer_cb_type, pointer_intercept_cb_type,  \
                                  focus_child_cb_type, cancel_cb_type, text_input_cb_type,         \
                                  text_action_cb_type)                                             \
    paint_cb_type paint;                                                                           \
    layout_cb_type layout;                                                                         \
    activate_cb_type activate;                                                                     \
    focus_move_cb_type focus_move;                                                                 \
    pointer_cb_type pointer;                                                                       \
    pointer_intercept_cb_type pointer_intercept;                                                   \
    focus_child_cb_type focus_child;                                                               \
    cancel_cb_type cancel;                                                                         \
    text_input_cb_type text_input;                                                                 \
    text_action_cb_type text_action
#endif
