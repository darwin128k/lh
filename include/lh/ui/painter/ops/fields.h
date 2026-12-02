/**
 * @file fields.h
 * @brief Fields of ::lh_ui_painter_ops_t.
 */

#ifndef LH_UI_PAINTER_OPS_FIELDS_H
#define LH_UI_PAINTER_OPS_FIELDS_H

#define lh_ui_painter_ops_fields(clip_fn_type, fill_rect_fn_type, text_fn_type,                    \
                                 measure_text_fn_type, image_fn_type, opacity_fn_type,             \
                                 image_size_fn_type, font_metrics_fn_type, glyph_metrics_fn_type)  \
    clip_fn_type *set_clip;                                                                        \
    fill_rect_fn_type *fill_rect;                                                                  \
    text_fn_type *draw_text;                                                                       \
    measure_text_fn_type *measure_text;                                                            \
    image_fn_type *draw_image;                                                                     \
    opacity_fn_type *set_opacity;                                                                  \
    image_size_fn_type *get_image_size;                                                            \
    font_metrics_fn_type *get_font_metrics;                                                        \
    glyph_metrics_fn_type *get_glyph_metrics

#endif
