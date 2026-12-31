/**
 * @file state.h
 * @brief States of an ::lh_ui_button_t.
 */

#ifndef LH_UI_BUTTON_STATE_H
#define LH_UI_BUTTON_STATE_H

/** @brief The visual/input state of a button. */
typedef enum lh_ui_button_state
{
    lh_ui_button_state_idle = 0,
    lh_ui_button_state_hover,
    lh_ui_button_state_pressed
} lh_ui_button_state_t;

#endif /* LH_UI_BUTTON_STATE_H */
