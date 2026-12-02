/** @file update.c @brief Device-independent action handling for a UI scene. */

#include <lh/ui/scene.h>

#define LH_UI_SCENE_REPEAT_DELAY 18
#define LH_UI_SCENE_REPEAT_INTERVAL 4

lh_bool_t
lh_ui_scene_try_cancel_scope(lh_ui_scene_t *self)
{
    const lh_ui_object_t *focused = lh_ui_scene_get_focused(self);
    const lh_ui_object_t *scope = lh_ui_scene_get_focus_scope(self);
    const lh_ui_object_t *current =
        focused != lh_null ? focused : (scope != lh_null ? scope : lh_ui_scene_get_root(self));
    const lh_ui_object_class_t *class;
    lh_ui_object_cancel_cb cancel;

    for (; current != lh_null; current = lh_ui_object_get_parent(current))
    {
        class = lh_ui_object_get_class(current);
        if (class != lh_null)
        {
            cancel = lh_ui_object_class_get_cancel(class);
            if (cancel != lh_null && cancel(self, (lh_ui_object_t *)current))
            {
                return lh_bool_true;
            }
        }
        if (current == scope)
        {
            break;
        }
    }
    return lh_bool_false;
}

lh_bool_t
lh_ui_scene_try_move_focus(lh_ui_scene_t *self, lh_u8_t direction)
{
    const lh_ui_object_t *focused = lh_ui_scene_get_focused(self);
    const lh_ui_object_t *scope;
    const lh_ui_object_class_t *class;
    lh_ui_object_focus_move_cb move;
    lh_ui_object_t *next;

    for (scope = focused; scope != lh_null; scope = lh_ui_object_get_parent(scope))
    {
        class = lh_ui_object_get_class(scope);
        if (class == lh_null)
        {
            continue;
        }
        move = lh_ui_object_class_get_focus_move(class);
        if (move == lh_null)
        {
            continue;
        }
        next = move((lh_ui_object_t *)scope, focused, direction);
        if (next != lh_null && lh_ui_scene_try_set_focus(self, next))
        {
            return lh_bool_true;
        }
        break;
    }
    if (lh_ui_scene_get_navigation_mode(self) == LH_UI_SCENE_NAVIGATION_SPATIAL)
    {
        return lh_bool_false;
    }
    return direction == LH_UI_INPUT_DOWN || direction == LH_UI_INPUT_RIGHT
               ? lh_ui_scene_try_focus_next(self)
               : lh_ui_scene_try_focus_previous(self);
}

lh_bool_t
lh_ui_scene_try_text_input(lh_ui_scene_t *self, lh_u32_t codepoint)
{
    const lh_ui_object_t *focused;
    const lh_ui_object_class_t *class;
    lh_ui_object_text_input_cb text_input;

    if (codepoint == 0 || codepoint > 0x10FFFFu || (codepoint >= 0xD800u && codepoint <= 0xDFFFu))
    {
        return lh_bool_false;
    }
    focused = lh_ui_scene_get_focused(self);
    if (focused == lh_null || !lh_ui_scene_is_eligible(self, focused))
    {
        return lh_bool_false;
    }
    class = lh_ui_object_get_class(focused);
    if (class == lh_null)
    {
        return lh_bool_false;
    }
    text_input = lh_ui_object_class_get_text_input(class);
    return text_input == lh_null ? lh_bool_false : text_input((lh_ui_object_t *)focused, codepoint);
}

lh_bool_t
lh_ui_scene_try_text_action(lh_ui_scene_t *self, lh_u8_t action)
{
    const lh_ui_object_t *focused;
    const lh_ui_object_class_t *class;
    lh_ui_object_text_action_cb text_action;

    if (action == LH_UI_TEXT_ACTION_NONE || action > LH_UI_TEXT_ACTION_END)
    {
        return lh_bool_false;
    }
    focused = lh_ui_scene_get_focused(self);
    if (focused == lh_null || !lh_ui_scene_is_eligible(self, focused))
    {
        return lh_bool_false;
    }
    class = lh_ui_object_get_class(focused);
    if (class == lh_null)
    {
        return lh_bool_false;
    }
    text_action = lh_ui_object_class_get_text_action(class);
    return text_action == lh_null ? lh_bool_false : text_action((lh_ui_object_t *)focused, action);
}

lh_u8_t
lh_ui_scene_update(lh_ui_scene_t *self, const lh_ui_input_t *input)
{
    lh_u8_t actions = lh_ui_input_get_pressed(input);
    lh_u8_t held = lh_ui_input_get_held(input);
    lh_u8_t directions;
    const lh_ui_object_t *focused;
    const lh_ui_object_t *scope;
    const lh_ui_object_class_t *class;
    lh_ui_object_activate_cb activate;

    scope = lh_ui_scene_get_focus_scope(self);
    if (scope != lh_null && !lh_ui_scene_is_enabled_chain(scope))
    {
        lh_ui_scene_try_set_focus_scope(self, lh_null);
    }
    focused = lh_ui_scene_get_focused(self);
    if (focused != lh_null && !lh_ui_scene_is_eligible(self, focused))
    {
        lh_ui_scene_change_focused(self, lh_null);
    }

    lh_ui_scene_try_text_input(self, lh_ui_input_get_text_codepoint(input));
    if (lh_ui_scene_try_text_action(self, lh_ui_input_get_text_action(input)))
    {
        lh_u8_t text_action = lh_ui_input_get_text_action(input);
        if (text_action == LH_UI_TEXT_ACTION_LEFT)
        {
            actions = (lh_u8_t)(actions & (lh_u8_t)~LH_UI_INPUT_LEFT);
            held = (lh_u8_t)(held & (lh_u8_t)~LH_UI_INPUT_LEFT);
        }
        else if (text_action == LH_UI_TEXT_ACTION_RIGHT)
        {
            actions = (lh_u8_t)(actions & (lh_u8_t)~LH_UI_INPUT_RIGHT);
            held = (lh_u8_t)(held & (lh_u8_t)~LH_UI_INPUT_RIGHT);
        }
    }
    directions = (lh_u8_t)(actions & (LH_UI_INPUT_UP | LH_UI_INPUT_DOWN | LH_UI_INPUT_LEFT |
                                      LH_UI_INPUT_RIGHT));

    if (directions == 0 &&
        (held & (LH_UI_INPUT_UP | LH_UI_INPUT_DOWN | LH_UI_INPUT_LEFT | LH_UI_INPUT_RIGHT)) != 0)
    {
        lh_u8_t held_directions = (lh_u8_t)(held & (LH_UI_INPUT_UP | LH_UI_INPUT_DOWN |
                                                    LH_UI_INPUT_LEFT | LH_UI_INPUT_RIGHT));
        if ((held_directions & (lh_u8_t)(held_directions - 1)) == 0)
        {
            if (held_directions != lh_ui_scene_get_repeat_action(self))
            {
                directions = held_directions;
                lh_ui_scene_set_repeat_action(self, held_directions);
                lh_ui_scene_set_repeat_counter(self, LH_UI_SCENE_REPEAT_DELAY);
            }
            else if (lh_ui_scene_get_repeat_counter(self) > 0)
            {
                lh_ui_scene_set_repeat_counter(self, lh_ui_scene_get_repeat_counter(self) - 1);
                if (lh_ui_scene_get_repeat_counter(self) == 0)
                {
                    directions = held_directions;
                    lh_ui_scene_set_repeat_counter(self, LH_UI_SCENE_REPEAT_INTERVAL);
                }
            }
            else
            {
                directions = held_directions;
                lh_ui_scene_set_repeat_counter(self, LH_UI_SCENE_REPEAT_INTERVAL);
            }
        }
        else
        {
            lh_ui_scene_set_repeat_action(self, 0);
            lh_ui_scene_set_repeat_counter(self, 0);
        }
    }
    else if ((held & (LH_UI_INPUT_UP | LH_UI_INPUT_DOWN | LH_UI_INPUT_LEFT | LH_UI_INPUT_RIGHT)) ==
             0)
    {
        lh_ui_scene_set_repeat_action(self, 0);
        lh_ui_scene_set_repeat_counter(self, 0);
    }

    if (directions != 0 && (directions & (lh_u8_t)(directions - 1)) == 0)
    {
        if (lh_ui_scene_get_navigation_mode(self) == LH_UI_SCENE_NAVIGATION_SPATIAL)
        {
            lh_ui_scene_direction_t direction = LH_UI_SCENE_DIRECTION_UP;
            if (directions == LH_UI_INPUT_DOWN)
            {
                direction = LH_UI_SCENE_DIRECTION_DOWN;
            }
            else if (directions == LH_UI_INPUT_LEFT)
            {
                direction = LH_UI_SCENE_DIRECTION_LEFT;
            }
            else if (directions == LH_UI_INPUT_RIGHT)
            {
                direction = LH_UI_SCENE_DIRECTION_RIGHT;
            }
            lh_ui_scene_try_focus_direction(self, direction);
        }
        else if (directions == LH_UI_INPUT_UP || directions == LH_UI_INPUT_LEFT)
        {
            lh_ui_scene_try_move_focus(self, directions);
        }
        else
        {
            lh_ui_scene_try_move_focus(self, directions);
        }
    }
    if (directions != 0 && (actions & directions) != 0 && (held & directions) != 0 &&
        (directions & (lh_u8_t)(directions - 1)) == 0)
    {
        lh_ui_scene_set_repeat_action(self, directions);
        lh_ui_scene_set_repeat_counter(self, LH_UI_SCENE_REPEAT_DELAY);
    }

    if ((actions & LH_UI_INPUT_PREVIOUS) != 0)
    {
        lh_ui_scene_try_focus_previous(self);
    }
    else if ((actions & LH_UI_INPUT_NEXT) != 0)
    {
        lh_ui_scene_try_focus_next(self);
    }

    if ((actions & LH_UI_INPUT_CANCEL) != 0 && lh_ui_scene_try_cancel_scope(self))
    {
        actions = (lh_u8_t)(actions & (lh_u8_t)~LH_UI_INPUT_CANCEL);
        actions = (lh_u8_t)(actions & (lh_u8_t)~LH_UI_INPUT_ACCEPT);
    }

    if ((actions & LH_UI_INPUT_ACCEPT) == 0)
    {
        return (lh_u8_t)(actions & LH_UI_INPUT_CANCEL);
    }
    focused = lh_ui_scene_get_focused(self);
    if (focused == lh_null || !lh_ui_scene_try_set_focus(self, (lh_ui_object_t *)focused))
    {
        return (lh_u8_t)(actions & LH_UI_INPUT_CANCEL);
    }
    class = lh_ui_object_get_class(focused);
    if (class != lh_null)
    {
        activate = lh_ui_object_class_get_activate(class);
        if (activate != lh_null)
        {
            activate((lh_ui_object_t *)focused);
        }
    }
    return (lh_u8_t)(actions & LH_UI_INPUT_CANCEL);
}
