/** @file navigation.h @brief Scene focus-navigation policies and directions. */
#ifndef LH_UI_SCENE_NAVIGATION_H
#define LH_UI_SCENE_NAVIGATION_H

typedef enum lh_ui_scene_navigation_mode
{
    /** Follow depth-first insertion order for directional actions. */
    LH_UI_SCENE_NAVIGATION_TREE = 0,
    /** Choose the nearest eligible visible or scroll-revealable object. */
    LH_UI_SCENE_NAVIGATION_SPATIAL = 1
} lh_ui_scene_navigation_mode_t;

typedef enum lh_ui_scene_direction
{
    LH_UI_SCENE_DIRECTION_UP = 0,
    LH_UI_SCENE_DIRECTION_DOWN,
    LH_UI_SCENE_DIRECTION_LEFT,
    LH_UI_SCENE_DIRECTION_RIGHT
} lh_ui_scene_direction_t;

#endif
