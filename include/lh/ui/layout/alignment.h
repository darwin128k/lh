/** @file alignment.h @brief Cross-axis alignment in a linear layout. */
#ifndef LH_UI_LAYOUT_ALIGNMENT_H
#define LH_UI_LAYOUT_ALIGNMENT_H

typedef enum lh_ui_layout_alignment
{
    LH_UI_LAYOUT_ALIGN_START = 0,
    LH_UI_LAYOUT_ALIGN_CENTER = 1,
    LH_UI_LAYOUT_ALIGN_END = 2,
    LH_UI_LAYOUT_ALIGN_STRETCH = 3,
    /** @brief Align row children on their reported text baseline. */
    LH_UI_LAYOUT_ALIGN_BASELINE = 4
} lh_ui_layout_alignment_t;
#endif
