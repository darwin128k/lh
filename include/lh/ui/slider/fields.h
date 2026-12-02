/** @file fields.h @brief Fields of ::lh_ui_slider_t. */
#ifndef LH_UI_SLIDER_FIELDS_H
#define LH_UI_SLIDER_FIELDS_H

#define lh_ui_slider_fields(object_type, changed_cb_type, context_type, extent_type, bool_type,    \
                            id_type, style_ptr_type)                                               \
    object_type object;                                                                            \
    style_ptr_type track_style;                                                                    \
    style_ptr_type thumb_style;                                                                    \
    extent_type minimum;                                                                           \
    extent_type maximum;                                                                           \
    extent_type value;                                                                             \
    extent_type step;                                                                              \
    changed_cb_type changed;                                                                       \
    context_type context;                                                                          \
    id_type drag_pointer_id;                                                                       \
    bool_type vertical;                                                                            \
    bool_type dragging
#endif
