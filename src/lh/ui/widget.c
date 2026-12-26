/**
 * @file widget.c
 * @brief Non-owning UI widget handle.
 */

#include <lh/ui/widget.h>

#include <lh/core/assert/runtime.h>

const lh_ui_widget_api_t *
lh_ui_widget_get_api(const lh_ui_widget_t *self)
{
    lh_assert_runtime_ref(self);
    return self->api;
}

lh_void
lh_ui_widget_set_api(lh_ui_widget_t *self, const lh_ui_widget_api_t *api)
{
    lh_assert_runtime_ref(self);
    self->api = api;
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

lh_u16_t
lh_ui_widget_get_flex(const lh_ui_widget_t *self)
{
    lh_assert_runtime_ref(self);
    return self->flex;
}

lh_void
lh_ui_widget_set_flex(lh_ui_widget_t *self, lh_u16_t flex)
{
    lh_assert_runtime_ref(self);
    self->flex = flex;
}

lh_bool_t
lh_ui_widget_is_enabled(const lh_ui_widget_t *self)
{
    lh_assert_runtime_ref(self);
    return self->enabled;
}

lh_void
lh_ui_widget_set_enabled(lh_ui_widget_t *self, lh_bool_t enabled)
{
    lh_assert_runtime_ref(self);
    self->enabled = enabled;
}

lh_void
lh_ui_widget_init(lh_ui_widget_t *self, const lh_ui_widget_api_t *api, lh_ptr instance)
{
    lh_ui_widget_set_api(self, api);
    lh_ui_widget_set_instance(self, instance);
    lh_ui_widget_set_flex(self, 0U);
    lh_ui_widget_set_enabled(self, lh_bool_true);
}

const lh_math_rect_t *
lh_ui_widget_get_rect(const lh_ui_widget_t *self)
{
    const lh_ui_widget_api_t *api = lh_ui_widget_get_api(self);
    lh_assert_runtime_ref(api);
    lh_assert_runtime_ref(api->get_rect);
    return api->get_rect(lh_ui_widget_get_instance(self));
}

lh_void
lh_ui_widget_measure(const lh_ui_widget_t *self, const lh_math_size_t *available,
                     lh_math_size_t *out_desired)
{
    lh_assert_runtime_ref(out_desired);
    const lh_ui_widget_api_t *api = lh_ui_widget_get_api(self);
    lh_assert_runtime_ref(api);
    if (lh_null_ne(lh_ptr_rcast(lh_void, api->measure)))
    {
        api->measure(lh_ui_widget_get_instance(self), available, out_desired);
        return;
    }
    const lh_math_rect_t *rect = lh_ui_widget_get_rect(self);
    lh_math_size_init(out_desired, lh_math_rect_get_width(rect), lh_math_rect_get_height(rect));
}

lh_void
lh_ui_widget_arrange(lh_ui_widget_t *self, const lh_math_rect_t *rect)
{
    const lh_ui_widget_api_t *api = lh_ui_widget_get_api(self);
    lh_assert_runtime_ref(api);
    if (lh_null_ne(lh_ptr_rcast(lh_void, api->arrange)))
    {
        api->arrange(lh_ui_widget_get_instance(self), rect);
    }
}

lh_void
lh_ui_widget_paint(const lh_ui_widget_t *self, lh_draw_canvas_t *canvas)
{
    const lh_ui_widget_api_t *api = lh_ui_widget_get_api(self);
    lh_assert_runtime_ref(api);
    if (lh_null_ne(lh_ptr_rcast(lh_void, api->paint)))
    {
        api->paint(lh_ui_widget_get_instance(self), canvas);
    }
}

lh_bool_t
lh_ui_widget_try_handle(lh_ui_widget_t *self, const lh_input_event_t *event)
{
    if (!lh_ui_widget_is_enabled(self))
    {
        return lh_bool_false;
    }
    const lh_ui_widget_api_t *api = lh_ui_widget_get_api(self);
    lh_assert_runtime_ref(api);
    if (lh_null_ne(lh_ptr_rcast(lh_void, api->try_handle)))
    {
        return api->try_handle(lh_ui_widget_get_instance(self), event);
    }
    return lh_bool_false;
}

lh_bool_t
lh_ui_widget_is_focusable(const lh_ui_widget_t *self)
{
    if (!lh_ui_widget_is_enabled(self))
    {
        return lh_bool_false;
    }
    const lh_ui_widget_api_t *api = lh_ui_widget_get_api(self);
    lh_assert_runtime_ref(api);
    return lh_null_ne(lh_ptr_rcast(lh_void, api->set_active));
}

lh_void
lh_ui_widget_set_active(lh_ui_widget_t *self, lh_bool_t active)
{
    const lh_ui_widget_api_t *api = lh_ui_widget_get_api(self);
    lh_assert_runtime_ref(api);
    if (lh_null_ne(lh_ptr_rcast(lh_void, api->set_active)))
    {
        api->set_active(lh_ui_widget_get_instance(self), active);
    }
}
