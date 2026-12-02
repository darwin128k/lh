/** @file fields.h @brief Fields of ::lh_ui_canvas_t. */
#ifndef LH_UI_CANVAS_FIELDS_H
#define LH_UI_CANVAS_FIELDS_H

#define lh_ui_canvas_fields(object_type, draw_type, context_type)                                  \
    object_type object;                                                                            \
    draw_type draw;                                                                                \
    context_type context
#endif
