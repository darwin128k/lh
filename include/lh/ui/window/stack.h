/**
 * @file stack.h
 * @brief ::lh_ui_window_stack_t — overlapping windows with one active focus scope.
 *
 * A window here is any object the caller composes (a column with a title bar, a
 * panel, a list): the stack takes its object. Windows stay visible and paint in
 * sibling order. The active window is raised and receives the scene's focus and
 * navigation until another is activated. Closing is the caller's: a close button's
 * callback calls ::lh_ui_window_stack_try_close_active.
 */

#ifndef LH_UI_WINDOW_STACK_H
#define LH_UI_WINDOW_STACK_H

#include <lh/ui/scene.h>
#include <lh/ui/window/stack/fields.h>

typedef struct lh_ui_window_stack
{
    lh_ui_window_stack_fields(lh_ui_object_t, lh_ui_object_t *);
} lh_ui_window_stack_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Root object; add windows as direct children. */
lh_ui_object_t *
lh_ui_window_stack_get_object_mut(lh_ui_window_stack_t *self);

/** @brief Active window, or ::lh_null when the stack is empty. */
const lh_ui_object_t *
lh_ui_window_stack_get_active(const lh_ui_window_stack_t *self);

/** @brief The active window, to change: what ::lh_ui_window_stack_get_active returns, mutable.
 * @param self Not ::lh_null. */
lh_ui_object_t *
lh_ui_window_stack_get_active_mut(lh_ui_window_stack_t *self);

/** @brief The object of the window stack. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_window_stack_get_object(const lh_ui_window_stack_t *self);

/** @brief Store @p active as the active of the window stack. @param self Not ::lh_null. */
void
lh_ui_window_stack_set_active(lh_ui_window_stack_t *self, lh_ui_object_t *active);

/** @brief Const root object. */
const lh_ui_object_t *
lh_ui_window_stack_get_object_const(const lh_ui_window_stack_t *self);

/** @brief Initialize an empty stack with the supplied scene bounds. */
void
lh_ui_window_stack_init(lh_ui_window_stack_t *self, const lh_math_rect_t *bounds);

/** @brief Add a detached window (any object) as the last child. */
lh_bool_t
lh_ui_window_stack_try_add(lh_ui_window_stack_t *self, lh_ui_object_t *window);

/** @brief Activate a direct child window, raise it, and restrict scene focus to it. */
lh_bool_t
lh_ui_window_stack_try_activate(lh_ui_window_stack_t *self, lh_ui_scene_t *scene,
                                lh_ui_object_t *window);

/** @brief Remove the active window and activate the previously topmost remaining one. */
lh_bool_t
lh_ui_window_stack_try_close_active(lh_ui_window_stack_t *self, lh_ui_scene_t *scene);

LH_COMPILER_EXTERN_C_END

#endif
