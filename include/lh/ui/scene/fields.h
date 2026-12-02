/** @file fields.h @brief Fields of ::lh_ui_scene_t. */
#ifndef LH_UI_SCENE_FIELDS_H
#define LH_UI_SCENE_FIELDS_H

#define lh_ui_scene_fields(object_ptr_type, theme_ptr_type, pointer_capacity)                      \
    object_ptr_type root;                                                                          \
    theme_ptr_type theme_ref;                                                                      \
    lh_ui_scene_paint_dispatch_cb paint_dispatch;                                                  \
    void *paint_dispatch_context;                                                                  \
    object_ptr_type focused;                                                                       \
    object_ptr_type hovered;                                                                       \
    object_ptr_type focus_scope;                                                                   \
    lh_u8_t hovered_pointer_id;                                                                    \
    lh_u8_t has_hovered_pointer;                                                                   \
    object_ptr_type pointer_target[pointer_capacity];                                              \
    object_ptr_type pointer_capture[pointer_capacity];                                             \
    lh_u8_t pointer_ids[pointer_capacity];                                                         \
    lh_u8_t pointer_active[pointer_capacity];                                                      \
    lh_u8_t pointer_pressed[pointer_capacity];                                                     \
    lh_u8_t repeat_action;                                                                         \
    lh_u8_t repeat_counter;                                                                        \
    lh_u8_t navigation_mode
#endif
