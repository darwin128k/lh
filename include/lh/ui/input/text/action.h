/** @file action.h @brief Editing commands independent of platform keys. */
#ifndef LH_UI_INPUT_TEXT_ACTION_H
#define LH_UI_INPUT_TEXT_ACTION_H

/** @brief No text editing command this frame. */
#define LH_UI_TEXT_ACTION_NONE      0
/** @brief Remove the Unicode scalar before the insertion point. */
#define LH_UI_TEXT_ACTION_BACKSPACE 1
/** @brief Remove the Unicode scalar at the insertion point. */
#define LH_UI_TEXT_ACTION_DELETE    2
/** @brief Move the insertion point one scalar to the left. */
#define LH_UI_TEXT_ACTION_LEFT      3
/** @brief Move the insertion point one scalar to the right. */
#define LH_UI_TEXT_ACTION_RIGHT     4
/** @brief Move the insertion point to the beginning. */
#define LH_UI_TEXT_ACTION_HOME      5
/** @brief Move the insertion point to the end. */
#define LH_UI_TEXT_ACTION_END       6

#endif
