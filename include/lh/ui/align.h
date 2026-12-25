/**
 * @file align.h
 * @brief Alignment options for UI widgets: ::lh_ui_align_t.
 */

#ifndef LH_UI_ALIGN_H
#define LH_UI_ALIGN_H

/**
 * @enum lh_ui_align
 * @brief Alignment along one axis within a placement rectangle.
 */
enum lh_ui_align
{
    lh_ui_align_start = 0,
    lh_ui_align_center = 1,
    lh_ui_align_end = 2
};

/** @copybrief lh_ui_align */
typedef enum lh_ui_align lh_ui_align_t;

#endif /* LH_UI_ALIGN_H */
