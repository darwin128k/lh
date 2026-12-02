/** @file fields.h @brief Fields of ::lh_ui_style_t. */
#ifndef LH_UI_STYLE_FIELDS_H
#define LH_UI_STYLE_FIELDS_H

#include <lh/ui/style/state.h>
#define lh_ui_style_fields(color_type, font_type, align_type, padding_type, revision_type,         \
                           style_ptr_type, opacity_type)                                           \
    color_type foreground[LH_UI_STYLE_STATE_COUNT];                                                \
    color_type background[LH_UI_STYLE_STATE_COUNT];                                                \
    font_type font;                                                                                \
    align_type align;                                                                              \
    padding_type padding_top;                                                                      \
    padding_type padding_right;                                                                    \
    padding_type padding_bottom;                                                                   \
    padding_type padding_left;                                                                     \
    lh_s8_t shadow_x;                                                                              \
    lh_s8_t shadow_y;                                                                              \
    color_type shadow_color;                                                                       \
    padding_type border_width;                                                                     \
    color_type border_color;                                                                       \
    opacity_type opacity;                                                                          \
    revision_type revision;                                                                        \
    style_ptr_type parent;                                                                         \
    lh_u8_t color_overrides;                                                                       \
    lh_u8_t overrides
#endif
