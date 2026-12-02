/** @file state.h @brief Visual states a shared UI style can describe. */
#ifndef LH_UI_STYLE_STATE_H
#define LH_UI_STYLE_STATE_H

typedef enum lh_ui_style_state
{
    LH_UI_STYLE_STATE_NORMAL = 0,
    LH_UI_STYLE_STATE_FOCUSED = 1,
    LH_UI_STYLE_STATE_DISABLED = 2,
    LH_UI_STYLE_STATE_HOVERED = 3,
    LH_UI_STYLE_STATE_PRESSED = 4,
    LH_UI_STYLE_STATE_COUNT = 5
} lh_ui_style_state_t;
#endif
