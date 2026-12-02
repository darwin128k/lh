/** @file capability.h @brief Optional operations exposed by a UI painter backend. */
#ifndef LH_UI_PAINTER_CAPABILITY_H
#define LH_UI_PAINTER_CAPABILITY_H

/** @brief Callback-backed operations currently available on a painter. */
typedef enum lh_ui_painter_capability
{
    LH_UI_PAINTER_CAPABILITY_CLIP = 1u << 0,
    LH_UI_PAINTER_CAPABILITY_FILL_RECT = 1u << 1,
    LH_UI_PAINTER_CAPABILITY_TEXT = 1u << 2,
    LH_UI_PAINTER_CAPABILITY_TEXT_MEASURE = 1u << 3,
    LH_UI_PAINTER_CAPABILITY_IMAGE = 1u << 4,
    LH_UI_PAINTER_CAPABILITY_OPACITY = 1u << 5,
    LH_UI_PAINTER_CAPABILITY_IMAGE_SIZE = 1u << 6,
    LH_UI_PAINTER_CAPABILITY_FONT_METRICS = 1u << 7,
    LH_UI_PAINTER_CAPABILITY_GLYPH_METRICS = 1u << 8
} lh_ui_painter_capability_t;

#endif
