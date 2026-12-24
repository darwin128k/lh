/**
 * @file axis.h
 * @brief Stack direction for ::lh_ui_layout_t.
 */

#ifndef LH_UI_LAYOUT_AXIS_H
#define LH_UI_LAYOUT_AXIS_H

/**
 * @enum lh_ui_layout_axis
 * @brief Primary direction along which ::lh_ui_layout_t places widgets.
 */
typedef enum lh_ui_layout_axis
{
    lh_ui_layout_axis_vertical = 0,  /**< Stack items top-to-bottom. */
    lh_ui_layout_axis_horizontal = 1 /**< Stack items left-to-right. */
} lh_ui_layout_axis_t;               /**< Stack direction. */

#endif /* LH_UI_LAYOUT_AXIS_H */
