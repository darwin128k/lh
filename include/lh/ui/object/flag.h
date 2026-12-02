/** @file flag.h @brief Flags common to every UI object. */
#ifndef LH_UI_OBJECT_FLAG_H
#define LH_UI_OBJECT_FLAG_H

typedef enum lh_ui_object_flag
{
    LH_UI_OBJECT_VISIBLE = 1,
    LH_UI_OBJECT_ENABLED = 2,
    LH_UI_OBJECT_FOCUSABLE = 4,
    /** @brief Internal axis tag for the single-axis child content offset. */
    LH_UI_OBJECT_CHILD_OFFSET_HORIZONTAL = 8,
    /** @brief Exclude this subtree from layout, paint, input, and focus. */
    LH_UI_OBJECT_COLLAPSED = 16,
    /** @brief The pointer currently rests over this object. */
    LH_UI_OBJECT_HOVERED = 32,
    /** @brief At least one pointer is actively pressing this object. */
    LH_UI_OBJECT_PRESSED = 64,
    /** @brief Keep the object's paint outsets synchronized with its shared style shadow. */
    LH_UI_OBJECT_STYLE_SHADOW = 128
} lh_ui_object_flag_t;
#endif
