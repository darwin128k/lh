/** @file pointer.c @brief Pointer routing for a retained UI scene. */

#include <lh/ui/code.h>

#include <lh/ui/scene.h>

#if defined(LH_UI_CODE_BANKED)
static lh_ui_scene_t *lh_ui_scene_pointer_scene;
static lh_u8_t lh_ui_scene_pointer_id;
static lh_ui_pointer_action_t lh_ui_scene_pointer_action;
static lh_s16_t lh_ui_scene_pointer_x;
static lh_s16_t lh_ui_scene_pointer_y;
static lh_bool_t lh_ui_scene_pointer_result;
#endif

static void
lh_ui_scene_set_hovered(lh_ui_scene_t *self, lh_u8_t pointer_id, lh_ui_object_t *target)
{
    lh_ui_object_t *previous = self->hovered;

    if (previous != target)
    {
        if (previous != lh_null)
        {
            lh_ui_object_set_hovered(previous, lh_bool_false);
        }
        if (target != lh_null)
        {
            lh_ui_object_set_hovered(target, lh_bool_true);
        }
        self->hovered = target;
    }
    self->hovered_pointer_id = pointer_id;
    self->has_hovered_pointer = lh_bool_true;
}

static void
lh_ui_scene_clear_hovered(lh_ui_scene_t *self, lh_u8_t pointer_id)
{
    if (!self->has_hovered_pointer || self->hovered_pointer_id != pointer_id)
    {
        return;
    }
    if (self->hovered != lh_null)
    {
        lh_ui_object_set_hovered(self->hovered, lh_bool_false);
    }
    self->hovered = lh_null;
    self->has_hovered_pointer = lh_bool_false;
}

static void
lh_ui_scene_set_pointer_pressed(lh_ui_scene_t *self, lh_u8_t slot, lh_bool_t pressed)
{
    lh_ui_object_t *target = self->pointer_target[slot];
    lh_bool_t object_pressed = lh_bool_false;

    if (self->pointer_pressed[slot] == pressed)
    {
        return;
    }
    self->pointer_pressed[slot] = pressed;
    if (target == lh_null)
    {
        return;
    }
    for (lh_u8_t i = 0; i < LH_UI_SCENE_POINTER_CAPACITY; ++i)
    {
        if (self->pointer_active[i] && self->pointer_target[i] == target &&
            self->pointer_pressed[i])
        {
            object_pressed = lh_bool_true;
            break;
        }
    }
    lh_ui_object_set_pressed(target, object_pressed);
}

lh_bool_t
lh_ui_scene_is_enabled_chain(const lh_ui_object_t *object)
{
    for (; object != lh_null; object = lh_ui_object_get_parent(object))
    {
        if (!lh_ui_object_is_visible(object) || !lh_ui_object_is_enabled(object))
        {
            return lh_bool_false;
        }
    }
    return lh_bool_true;
}

const lh_ui_object_t *
lh_ui_scene_hit_test(const lh_ui_scene_t *self, lh_s16_t x, lh_s16_t y)
{
    const lh_ui_object_t *object = self->root;
    const lh_ui_object_t *target = lh_null;
    const lh_ui_object_class_t *class;
    lh_ui_rect_t viewport, bounds, clip;
    lh_s32_t right, bottom;
    lh_bool_t eligible;

    if (!lh_ui_scene_try_get_absolute_bounds(self, self->root, &viewport))
    {
        return lh_null;
    }
    while (object != lh_null)
    {
        if (!lh_ui_object_is_visible(object) ||
            !lh_ui_scene_try_get_clip(self, object, &viewport, &bounds, &clip))
        {
            object = lh_ui_scene_next_after_subtree(self->root, object);
            continue;
        }
        right = (lh_s32_t)lh_ui_rect_get_x(&clip) + lh_ui_rect_get_width(&clip);
        bottom = (lh_s32_t)lh_ui_rect_get_y(&clip) + lh_ui_rect_get_height(&clip);
        eligible = lh_ui_scene_is_eligible(self, object);
        if (x >= lh_ui_rect_get_x(&clip) && x < right && y >= lh_ui_rect_get_y(&clip) &&
            y < bottom && eligible)
        {
            target = object;
        }
        else if (x >= lh_ui_rect_get_x(&clip) && x < right && y >= lh_ui_rect_get_y(&clip) &&
                 y < bottom && !lh_ui_object_is_focusable(object) &&
                 lh_ui_scene_is_enabled_chain(object))
        {
            class = lh_ui_object_get_class(object);
            if (class != lh_null && (lh_ui_object_class_get_activate(class) != lh_null ||
                                     lh_ui_object_class_get_pointer(class) != lh_null))
            {
                target = object;
            }
        }
        if (lh_ui_object_get_first_child(object) != lh_null)
        {
            object = lh_ui_object_get_first_child(object);
        }
        else
        {
            object = lh_ui_scene_next_after_subtree(self->root, object);
        }
    }
    return target;
}

void
lh_ui_scene_activate_object(lh_ui_object_t *object)
{
    const lh_ui_object_t *current;
    const lh_ui_object_class_t *class = lh_ui_object_get_class(object);
    lh_ui_object_activate_cb activate;
    for (current = object; current != lh_null; current = lh_ui_object_get_parent(current))
    {
        if (!lh_ui_object_is_visible(current) || !lh_ui_object_is_enabled(current))
        {
            return;
        }
    }
    if (class == lh_null)
    {
        return;
    }
    activate = lh_ui_object_class_get_activate(class);
    if (activate != lh_null)
    {
        activate(object);
    }
}

lh_ui_object_t *
lh_ui_scene_try_dispatch_pointer_bubble(lh_ui_scene_t *self, lh_ui_object_t *target,
                                        lh_u8_t pointer_id, lh_ui_pointer_action_t action,
                                        lh_s16_t x, lh_s16_t y)
{
    lh_ui_object_t *current;
    const lh_ui_object_class_t *class;
    lh_ui_object_pointer_cb callback;

    for (current = target; current != lh_null;
         current = (lh_ui_object_t *)lh_ui_object_get_parent(current))
    {
        class = lh_ui_object_get_class(current);
        if (class == lh_null)
        {
            continue;
        }
        callback = lh_ui_object_class_get_pointer(class);
        if (callback != lh_null && callback(self, current, target, pointer_id, action, x, y))
        {
            return current;
        }
    }
    return lh_null;
}

lh_ui_object_t *
lh_ui_scene_try_dispatch_pointer_interceptors(lh_ui_scene_t *self, lh_ui_object_t *start,
                                              lh_ui_object_t *target, lh_u8_t pointer_id,
                                              lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_object_t *current;
    const lh_ui_object_class_t *class;
    lh_ui_object_pointer_cb callback;

    for (current = start; current != lh_null;
         current = (lh_ui_object_t *)lh_ui_object_get_parent(current))
    {
        class = lh_ui_object_get_class(current);
        callback = class == lh_null ? lh_null : lh_ui_object_class_get_pointer_intercept(class);
        if (callback != lh_null && callback(self, current, target, pointer_id, action, x, y))
        {
            return current;
        }
    }
    return lh_null;
}

lh_u8_t
lh_ui_scene_get_pointer_slot(const lh_ui_scene_t *self, lh_u8_t pointer_id)
{
    lh_u8_t i;
    for (i = 0; i < LH_UI_SCENE_POINTER_CAPACITY; ++i)
    {
        if (self->pointer_active[i] && self->pointer_ids[i] == pointer_id)
        {
            return i;
        }
    }
    return LH_UI_SCENE_POINTER_CAPACITY;
}

lh_u8_t
lh_ui_scene_find_free_pointer_slot(const lh_ui_scene_t *self)
{
    lh_u8_t i;
    for (i = 0; i < LH_UI_SCENE_POINTER_CAPACITY; ++i)
    {
        if (!self->pointer_active[i])
        {
            return i;
        }
    }
    return LH_UI_SCENE_POINTER_CAPACITY;
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
static lh_bool_t
lh_ui_scene_try_pointer_event_impl(lh_ui_scene_t *self, lh_u8_t pointer_id,
                                   lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
#else
lh_bool_t
lh_ui_scene_try_pointer_event(lh_ui_scene_t *self, lh_u8_t pointer_id,
                              lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
#endif
{
    const lh_ui_object_t *target;
    const lh_ui_object_t *under_pointer;
    const lh_ui_object_class_t *class;
    lh_ui_object_pointer_cb callback;
    lh_u8_t slot;

    if (action == LH_UI_POINTER_WHEEL_UP || action == LH_UI_POINTER_WHEEL_DOWN)
    {
        under_pointer = lh_ui_scene_hit_test(self, x, y);
        lh_ui_scene_set_hovered(self, pointer_id, (lh_ui_object_t *)under_pointer);
        if (under_pointer == lh_null)
        {
            return lh_bool_false;
        }
        return (lh_bool_t)(lh_ui_scene_try_dispatch_pointer_bubble(
                               self, (lh_ui_object_t *)under_pointer, pointer_id, action, x, y) !=
                           lh_null);
    }

    if (action == LH_UI_POINTER_DOWN)
    {
        if (lh_ui_scene_get_pointer_slot(self, pointer_id) != LH_UI_SCENE_POINTER_CAPACITY)
        {
            return lh_bool_false;
        }
        slot = lh_ui_scene_find_free_pointer_slot(self);
        if (slot == LH_UI_SCENE_POINTER_CAPACITY)
        {
            return lh_bool_false;
        }
        target = lh_ui_scene_hit_test(self, x, y);
        lh_ui_scene_set_hovered(self, pointer_id, (lh_ui_object_t *)target);
        if (target == lh_null)
        {
            return lh_bool_false;
        }
        self->pointer_target[slot] = (lh_ui_object_t *)target;
        self->pointer_ids[slot] = pointer_id;
        self->pointer_active[slot] = lh_bool_true;
        lh_ui_scene_set_pointer_pressed(self, slot, lh_bool_true);
        if (lh_ui_object_is_focusable(target))
        {
            lh_ui_scene_set_focused(self, (lh_ui_object_t *)target);
        }
        lh_ui_scene_try_dispatch_pointer_interceptors(
            self, (lh_ui_object_t *)lh_ui_object_get_parent(target), (lh_ui_object_t *)target,
            pointer_id, action, x, y);
        self->pointer_capture[slot] = lh_ui_scene_try_dispatch_pointer_bubble(
            self, (lh_ui_object_t *)target, pointer_id, action, x, y);
        return lh_bool_true;
    }
    slot = lh_ui_scene_get_pointer_slot(self, pointer_id);
    if (slot == LH_UI_SCENE_POINTER_CAPACITY)
    {
        if (action == LH_UI_POINTER_CANCEL)
        {
            lh_ui_scene_clear_hovered(self, pointer_id);
            return lh_bool_true;
        }
        if (action != LH_UI_POINTER_MOVE)
        {
            return lh_bool_false;
        }
        target = lh_ui_scene_hit_test(self, x, y);
        lh_ui_scene_set_hovered(self, pointer_id, (lh_ui_object_t *)target);
        return lh_bool_true;
    }
    if (action != LH_UI_POINTER_CANCEL && !lh_ui_scene_is_enabled_chain(self->pointer_target[slot]))
    {
        lh_ui_object_t *capture = self->pointer_capture[slot];
        if (capture != lh_null)
        {
            class = lh_ui_object_get_class(capture);
            callback = class == lh_null ? lh_null : lh_ui_object_class_get_pointer(class);
            if (callback != lh_null)
            {
                callback(self, capture, self->pointer_target[slot], pointer_id,
                         LH_UI_POINTER_CANCEL, x, y);
            }
        }
        else
        {
            lh_ui_object_t *cancel_target = self->pointer_target[slot];
            lh_ui_scene_try_dispatch_pointer_interceptors(
                self, (lh_ui_object_t *)lh_ui_object_get_parent(cancel_target), cancel_target,
                pointer_id, LH_UI_POINTER_CANCEL, x, y);
            lh_ui_scene_try_dispatch_pointer_bubble(self, cancel_target, pointer_id,
                                                    LH_UI_POINTER_CANCEL, x, y);
        }
        lh_ui_scene_set_pointer_pressed(self, slot, lh_bool_false);
        self->pointer_target[slot] = lh_null;
        self->pointer_capture[slot] = lh_null;
        self->pointer_active[slot] = lh_bool_false;
        lh_ui_scene_clear_hovered(self, pointer_id);
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_MOVE)
    {
        lh_ui_object_t *capture = self->pointer_capture[slot];
        lh_ui_object_t *start =
            capture != lh_null
                ? (lh_ui_object_t *)lh_ui_object_get_parent(capture)
                : (lh_ui_object_t *)lh_ui_object_get_parent(self->pointer_target[slot]);
        under_pointer = lh_ui_scene_hit_test(self, x, y);
        lh_ui_scene_set_hovered(self, pointer_id, (lh_ui_object_t *)under_pointer);
        target = self->pointer_target[slot];
        lh_ui_object_t *interceptor = lh_ui_scene_try_dispatch_pointer_interceptors(
            self, start, (lh_ui_object_t *)target, pointer_id, action, x, y);
        if (interceptor != lh_null)
        {
            lh_ui_scene_set_pointer_pressed(self, slot, lh_bool_false);
            if (capture != lh_null)
            {
                class = lh_ui_object_get_class(capture);
                callback = class == lh_null ? lh_null : lh_ui_object_class_get_pointer(class);
                if (callback != lh_null)
                {
                    callback(self, capture, (lh_ui_object_t *)under_pointer, pointer_id,
                             LH_UI_POINTER_CANCEL, x, y);
                }
            }
            self->pointer_capture[slot] = interceptor;
            return lh_bool_true;
        }
        lh_ui_scene_set_pointer_pressed(
            self, slot,
            (lh_bool_t)(self->pointer_capture[slot] == self->pointer_target[slot] ||
                        under_pointer == self->pointer_target[slot]));
        if (self->pointer_capture[slot] != lh_null)
        {
            class = lh_ui_object_get_class(self->pointer_capture[slot]);
            callback = class == lh_null ? lh_null : lh_ui_object_class_get_pointer(class);
            under_pointer = lh_ui_scene_hit_test(self, x, y);
            if (callback != lh_null)
            {
                callback(self, self->pointer_capture[slot], (lh_ui_object_t *)under_pointer,
                         pointer_id, action, x, y);
            }
        }
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_UP)
    {
        lh_ui_object_t *capture = self->pointer_capture[slot];
        under_pointer = lh_ui_scene_hit_test(self, x, y);
        lh_ui_scene_set_hovered(self, pointer_id, (lh_ui_object_t *)under_pointer);
        lh_ui_scene_try_dispatch_pointer_interceptors(
            self,
            capture != lh_null
                ? (lh_ui_object_t *)lh_ui_object_get_parent(capture)
                : (lh_ui_object_t *)lh_ui_object_get_parent(self->pointer_target[slot]),
            self->pointer_target[slot], pointer_id, action, x, y);
        if (self->pointer_capture[slot] != lh_null)
        {
            class = lh_ui_object_get_class(self->pointer_capture[slot]);
            callback = class == lh_null ? lh_null : lh_ui_object_class_get_pointer(class);
            if (callback != lh_null)
            {
                callback(self, self->pointer_capture[slot], (lh_ui_object_t *)under_pointer,
                         pointer_id, action, x, y);
            }
        }
        else if (under_pointer == self->pointer_target[slot])
        {
            lh_ui_scene_activate_object(self->pointer_target[slot]);
        }
        lh_ui_scene_set_pointer_pressed(self, slot, lh_bool_false);
        self->pointer_target[slot] = lh_null;
        self->pointer_capture[slot] = lh_null;
        self->pointer_active[slot] = lh_bool_false;
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_CANCEL)
    {
        lh_ui_object_t *capture = self->pointer_capture[slot];
        lh_ui_scene_try_dispatch_pointer_interceptors(
            self,
            capture != lh_null
                ? (lh_ui_object_t *)lh_ui_object_get_parent(capture)
                : (lh_ui_object_t *)lh_ui_object_get_parent(self->pointer_target[slot]),
            self->pointer_target[slot], pointer_id, action, x, y);
        if (self->pointer_capture[slot] != lh_null)
        {
            class = lh_ui_object_get_class(self->pointer_capture[slot]);
            callback = class == lh_null ? lh_null : lh_ui_object_class_get_pointer(class);
            if (callback != lh_null)
            {
                callback(self, self->pointer_capture[slot], self->pointer_target[slot], pointer_id,
                         action, x, y);
            }
        }
        lh_ui_scene_set_pointer_pressed(self, slot, lh_bool_false);
        self->pointer_target[slot] = lh_null;
        self->pointer_capture[slot] = lh_null;
        self->pointer_active[slot] = lh_bool_false;
        lh_ui_scene_clear_hovered(self, pointer_id);
        return lh_bool_true;
    }
    return lh_bool_false;
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
static void
lh_ui_scene_try_pointer_event_banked(void)
{
    lh_ui_scene_pointer_result = lh_ui_scene_try_pointer_event_impl(
        lh_ui_scene_pointer_scene, lh_ui_scene_pointer_id, lh_ui_scene_pointer_action,
        lh_ui_scene_pointer_x, lh_ui_scene_pointer_y);
}

lh_bool_t
lh_ui_scene_try_pointer_event(lh_ui_scene_t *self, lh_u8_t pointer_id,
                              lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_scene_pointer_scene = self;
    lh_ui_scene_pointer_id = pointer_id;
    lh_ui_scene_pointer_action = action;
    lh_ui_scene_pointer_x = x;
    lh_ui_scene_pointer_y = y;
    LH_UI_CALL_CODE_BANK(0, lh_ui_scene_try_pointer_event_banked);
    return lh_ui_scene_pointer_result;
}
#endif
