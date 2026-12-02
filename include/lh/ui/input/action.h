/** @file action.h @brief Semantic actions understood by a UI scene. */
#ifndef LH_UI_INPUT_ACTION_H
#define LH_UI_INPUT_ACTION_H

/** @brief Move focus toward the top of the scene. */
#define LH_UI_INPUT_UP       0x01
/** @brief Move focus toward the bottom of the scene. */
#define LH_UI_INPUT_DOWN     0x02
/** @brief Move focus toward the left of the scene. */
#define LH_UI_INPUT_LEFT     0x04
/** @brief Move focus toward the right of the scene. */
#define LH_UI_INPUT_RIGHT    0x08
/** @brief Activate the focused object. */
#define LH_UI_INPUT_ACCEPT   0x10
/** @brief Request cancellation; the scene offers it to focused scopes first. */
#define LH_UI_INPUT_CANCEL   0x20
/** @brief Move focus to the next object. */
#define LH_UI_INPUT_NEXT     0x40
/** @brief Move focus to the previous object. */
#define LH_UI_INPUT_PREVIOUS 0x80

#endif
