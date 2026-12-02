/** @file pointer.h @brief Pointer phases shared by mouse and touch adapters. */
#ifndef LH_UI_INPUT_POINTER_H
#define LH_UI_INPUT_POINTER_H

typedef enum lh_ui_pointer_action
{
    LH_UI_POINTER_DOWN = 0,
    LH_UI_POINTER_MOVE = 1,
    LH_UI_POINTER_UP = 2,
    LH_UI_POINTER_CANCEL = 3,
    LH_UI_POINTER_WHEEL_UP = 4,
    LH_UI_POINTER_WHEEL_DOWN = 5
} lh_ui_pointer_action_t;

#endif
