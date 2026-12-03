/**
 * @file dialog.h
 * @brief ::lh_ui_dialog_t — a modal overlay that centres what it holds.
 *
 * A dialog is a box (`lh/ui/box.h`) over the whole scene: its style's background
 * is the backdrop. Its children are the caller's -- a window composed of a column,
 * a title bar and buttons, or anything else -- and it centres them, each keeping
 * its size (::lh_ui_box_arrange_center), so a window the user resizes stays
 * centred. Opening a dialog raises it, saves the focus and scopes the focus to it;
 * it takes every pointer event that reaches it, so nothing below is touched; a
 * cancel action in it, or ::lh_ui_dialog_try_close, closes it and puts the focus
 * back. A dialog owns no memory.
 */

#ifndef LH_UI_DIALOG_H
#define LH_UI_DIALOG_H

#include <lh/ui/dialog/fields.h>
#include <lh/ui/scene.h>

typedef struct lh_ui_dialog
{
    lh_ui_dialog_fields(lh_ui_object_t, lh_ui_object_t *, lh_bool_t);
} lh_ui_dialog_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The modal overlay object; attach it to the scene tree and its content to it. */
lh_ui_object_t *
lh_ui_dialog_get_object_mut(lh_ui_dialog_t *self);

/** @brief Whether this dialog currently owns the scene's focus scope. */
lh_bool_t
lh_ui_dialog_is_open(const lh_ui_dialog_t *self);

/** @brief Store @p open as whether the dialog is open. @param self Not ::lh_null. */
void
lh_ui_dialog_set_open(lh_ui_dialog_t *self, lh_bool_t open);

/** @brief The focus saved when the dialog opened. @param self Not ::lh_null. */
lh_ui_object_t *
lh_ui_dialog_get_previous_focus(const lh_ui_dialog_t *self);

/** @brief Store @p previous_focus as the focus to restore. @param self Not ::lh_null. */
void
lh_ui_dialog_set_previous_focus(lh_ui_dialog_t *self, lh_ui_object_t *previous_focus);

/** @brief The focus scope saved when the dialog opened. @param self Not ::lh_null. */
lh_ui_object_t *
lh_ui_dialog_get_previous_focus_scope(const lh_ui_dialog_t *self);

/** @brief Store @p previous_focus_scope as the scope to restore. @param self Not ::lh_null. */
void
lh_ui_dialog_set_previous_focus_scope(lh_ui_dialog_t *self, lh_ui_object_t *previous_focus_scope);

/** @brief Class slot `pointer` of a dialog: it takes every pointer event that reaches it. */
lh_bool_t
lh_ui_dialog_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                     lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

/**
 * @brief Open a scene member, save focus, and move focus into the dialog.
 * @param scene The scene containing the attached dialog; not ::lh_null.
 */
lh_bool_t
lh_ui_dialog_try_open(lh_ui_dialog_t *self, lh_ui_scene_t *scene);

/**
 * @brief Close the top modal and restore the previous eligible focus and scope.
 * The scene invokes this operation automatically for ::LH_UI_INPUT_CANCEL.
 * @param scene The scene containing the attached dialog; not ::lh_null.
 */
lh_bool_t
lh_ui_dialog_try_close(lh_ui_dialog_t *self, lh_ui_scene_t *scene);

/**
 * @brief Initialize a hidden, closed dialog over @p bounds, with no content yet.
 * @param self   Not ::lh_null.
 * @param bounds Its bounds, usually the scene's; copied.
 */
void
lh_ui_dialog_init(lh_ui_dialog_t *self, const lh_math_rect_t *bounds);

/**
 * @brief Class slot `cancel` of a dialog: a cancel action in the dialog's scope closes
 *        it (::lh_ui_dialog_try_close).
 * @param scene  The scene.
 * @param object The dialog's object.
 * @return What ::lh_ui_dialog_try_close returns.
 */
lh_bool_t
lh_ui_dialog_cancel(lh_ui_scene_t *scene, lh_ui_object_t *object);

LH_COMPILER_EXTERN_C_END

#endif
