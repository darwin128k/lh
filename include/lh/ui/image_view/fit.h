/** @file fit.h @brief Scaling modes of an image view. */
#ifndef LH_UI_IMAGE_VIEW_FIT_H
#define LH_UI_IMAGE_VIEW_FIT_H

/** @brief How an image resource is placed inside its view bounds. */
typedef enum lh_ui_image_fit
{
    /** Stretch to the view rectangle, preserving the previous default. */
    LH_UI_IMAGE_FIT_STRETCH = 0,
    /** Preserve aspect ratio, show the full image, and center it. */
    LH_UI_IMAGE_FIT_CONTAIN = 1
} lh_ui_image_fit_t;

#endif
