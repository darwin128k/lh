/** @file fields.h @brief Fields of the UI panel. */
#ifndef LH_UI_PANEL_FIELDS_H
#define LH_UI_PANEL_FIELDS_H

#define lh_ui_panel_fields(object_type, palette_type, color_type, count_type, offset_type)         \
    object_type object;                                                                            \
    palette_type palette;                                                                          \
    color_type shadow_color;                                                                       \
    count_type color_count;                                                                        \
    offset_type shadow_x;                                                                          \
    offset_type shadow_y

#endif
