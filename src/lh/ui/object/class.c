/** @file class.c @brief Immutable UI widget class metadata. */

#include <lh/ui/object/class.h>

lh_ui_object_paint_cb
lh_ui_object_class_get_paint(const lh_ui_object_class_t *self)
{
    return self->paint;
}

lh_ui_object_layout_cb
lh_ui_object_class_get_layout(const lh_ui_object_class_t *self)
{
    return self->layout;
}

lh_ui_object_activate_cb
lh_ui_object_class_get_activate(const lh_ui_object_class_t *self)
{
    return self->activate;
}

lh_ui_object_focus_move_cb
lh_ui_object_class_get_focus_move(const lh_ui_object_class_t *self)
{
    return self->focus_move;
}

lh_ui_object_pointer_cb
lh_ui_object_class_get_pointer(const lh_ui_object_class_t *self)
{
    return self->pointer;
}

lh_ui_object_pointer_cb
lh_ui_object_class_get_pointer_intercept(const lh_ui_object_class_t *self)
{
    return self->pointer_intercept;
}

lh_ui_object_focus_child_cb
lh_ui_object_class_get_focus_child(const lh_ui_object_class_t *self)
{
    return self->focus_child;
}

lh_ui_object_cancel_cb
lh_ui_object_class_get_cancel(const lh_ui_object_class_t *self)
{
    return self->cancel;
}

lh_ui_object_text_input_cb
lh_ui_object_class_get_text_input(const lh_ui_object_class_t *self)
{
    return self->text_input;
}

lh_ui_object_text_action_cb
lh_ui_object_class_get_text_action(const lh_ui_object_class_t *self)
{
    return self->text_action;
}

