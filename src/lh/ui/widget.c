/**
 * @file widget.c
 * @brief Non-owning UI widget handle.
 */

#include <lh/ui/widget.h>

#include <lh/core/assert/runtime.h>

const lh_ui_widget_ops_t *
lh_ui_widget_get_ops(const lh_ui_widget_t *self)
{
    lh_assert_runtime_ref(self);
    return self->ops;
}

lh_void
lh_ui_widget_set_ops(lh_ui_widget_t *self, const lh_ui_widget_ops_t *ops)
{
    lh_assert_runtime_ref(self);
    self->ops = ops;
}

lh_ptr
lh_ui_widget_get_instance(const lh_ui_widget_t *self)
{
    lh_assert_runtime_ref(self);
    return self->instance;
}

lh_void
lh_ui_widget_set_instance(lh_ui_widget_t *self, lh_ptr instance)
{
    lh_assert_runtime_ref(self);
    self->instance = instance;
}

lh_void
lh_ui_widget_init(lh_ui_widget_t *self, const lh_ui_widget_ops_t *ops, lh_ptr instance)
{
    lh_ui_widget_set_ops(self, ops);
    lh_ui_widget_set_instance(self, instance);
}

const lh_math_rect_t *
lh_ui_widget_get_rect(const lh_ui_widget_t *self)
{
    const lh_ui_widget_ops_t *ops = lh_ui_widget_get_ops(self);
    lh_assert_runtime_ref(ops);
    lh_assert_runtime_ref(ops->get_rect);
    return ops->get_rect(lh_ui_widget_get_instance(self));
}

lh_void
lh_ui_widget_measure(const lh_ui_widget_t *self, const lh_math_size_t *available,
                     lh_math_size_t *out_desired)
{
    lh_assert_runtime_ref(out_desired);
    const lh_ui_widget_ops_t *ops = lh_ui_widget_get_ops(self);
    lh_assert_runtime_ref(ops);
    if (lh_null_ne(lh_ptr_rcast(lh_void, ops->measure)))
    {
        ops->measure(lh_ui_widget_get_instance(self), available, out_desired);
        return;
    }
    const lh_math_rect_t *rect = lh_ui_widget_get_rect(self);
    lh_math_size_init(out_desired, lh_math_rect_get_width(rect), lh_math_rect_get_height(rect));
}

lh_void
lh_ui_widget_arrange(lh_ui_widget_t *self, const lh_math_rect_t *rect)
{
    const lh_ui_widget_ops_t *ops = lh_ui_widget_get_ops(self);
    lh_assert_runtime_ref(ops);
    if (lh_null_ne(lh_ptr_rcast(lh_void, ops->arrange)))
    {
        ops->arrange(lh_ui_widget_get_instance(self), rect);
    }
}

lh_void
lh_ui_widget_paint(const lh_ui_widget_t *self, lh_draw_canvas_t *canvas)
{
    const lh_ui_widget_ops_t *ops = lh_ui_widget_get_ops(self);
    lh_assert_runtime_ref(ops);
    if (lh_null_ne(lh_ptr_rcast(lh_void, ops->paint)))
    {
        ops->paint(lh_ui_widget_get_instance(self), canvas);
    }
}

lh_bool_t
lh_ui_widget_try_handle(lh_ui_widget_t *self, const lh_input_event_t *event)
{
    const lh_ui_widget_ops_t *ops = lh_ui_widget_get_ops(self);
    lh_assert_runtime_ref(ops);
    if (lh_null_ne(lh_ptr_rcast(lh_void, ops->try_handle)))
    {
        return ops->try_handle(lh_ui_widget_get_instance(self), event);
    }
    return lh_bool_false;
}

lh_bool_t
lh_ui_widget_is_focusable(const lh_ui_widget_t *self)
{
    const lh_ui_widget_ops_t *ops = lh_ui_widget_get_ops(self);
    lh_assert_runtime_ref(ops);
    return lh_null_ne(lh_ptr_rcast(lh_void, ops->set_active));
}

lh_void
lh_ui_widget_set_active(lh_ui_widget_t *self, lh_bool_t active)
{
    const lh_ui_widget_ops_t *ops = lh_ui_widget_get_ops(self);
    lh_assert_runtime_ref(ops);
    if (lh_null_ne(lh_ptr_rcast(lh_void, ops->set_active)))
    {
        ops->set_active(lh_ui_widget_get_instance(self), active);
    }
}
