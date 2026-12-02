/**
 * @file class.h
 * @brief ::lh_ui_object_class_t — immutable behavior shared by widget instances.
 */

#ifndef LH_UI_OBJECT_CLASS_H
#define LH_UI_OBJECT_CLASS_H

#include <lh/ui/object/paint/cb.h>
#include <lh/ui/object/layout/cb.h>
#include <lh/ui/object/activate/cb.h>
#include <lh/ui/object/focus_move/cb.h>
#include <lh/ui/object/pointer/cb.h>
#include <lh/ui/object/focus_child/cb.h>
#include <lh/ui/object/cancel/cb.h>
#include <lh/ui/object/text_input/cb.h>
#include <lh/ui/object/text_action/cb.h>
#include <lh/ui/object/class/fields.h>

/** @brief Class metadata shared by every instance of one widget type. */
typedef struct lh_ui_object_class
{
    lh_ui_object_class_fields(lh_ui_object_paint_cb, lh_ui_object_layout_cb,
                              lh_ui_object_activate_cb, lh_ui_object_focus_move_cb,
                              lh_ui_object_pointer_cb, lh_ui_object_pointer_cb,
                              lh_ui_object_focus_child_cb, lh_ui_object_cancel_cb,
                              lh_ui_object_text_input_cb, lh_ui_object_text_action_cb);
} lh_ui_object_class_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Paint callback, or ::lh_null when this class is a container only. */
lh_ui_object_paint_cb
lh_ui_object_class_get_paint(const lh_ui_object_class_t *self);

/** @brief Layout callback, or ::lh_null when this class has no layout behavior. */
lh_ui_object_layout_cb
lh_ui_object_class_get_layout(const lh_ui_object_class_t *self);

/** @brief Activation callback, or ::lh_null when the object has no action. */
lh_ui_object_activate_cb
lh_ui_object_class_get_activate(const lh_ui_object_class_t *self);

/** @brief Handle local directional input or choose a focus target for a subtree. */
lh_ui_object_focus_move_cb
lh_ui_object_class_get_focus_move(const lh_ui_object_class_t *self);

/** @brief Pointer handler, or ::lh_null when this class does not capture pointer input. */
lh_ui_object_pointer_cb
lh_ui_object_class_get_pointer(const lh_ui_object_class_t *self);

/** @brief Pointer observer that may take capture from a descendant on move. */
lh_ui_object_pointer_cb
lh_ui_object_class_get_pointer_intercept(const lh_ui_object_class_t *self);

/** @brief Notification that a descendant became focused. */
lh_ui_object_focus_child_cb
lh_ui_object_class_get_focus_child(const lh_ui_object_class_t *self);

/** @brief Handle a semantic cancel action in this scope, or ::lh_null.
 * A true result consumes the action; false lets it bubble toward the focus scope.
 */
lh_ui_object_cancel_cb
lh_ui_object_class_get_cancel(const lh_ui_object_class_t *self);

/** @brief Handle one text scalar; true means consumed, null means unsupported. */
lh_ui_object_text_input_cb
lh_ui_object_class_get_text_input(const lh_ui_object_class_t *self);

/** @brief Handle a platform-neutral text editing command, or null when unsupported. */
lh_ui_object_text_action_cb
lh_ui_object_class_get_text_action(const lh_ui_object_class_t *self);

LH_COMPILER_EXTERN_C_END

#endif
