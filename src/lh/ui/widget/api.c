/**
 * @file api.c
 * @brief Component contract table for UI widgets.
 */

#include <lh/ui/widget/api.h>

#include <lh/core/assert/runtime.h>

lh_void
lh_ui_widget_api_init(lh_ui_widget_api_t *self)
{
    lh_assert_runtime_ref(self);
    self->get_rect = lh_null;
    self->measure = lh_null;
    self->arrange = lh_null;
    self->paint = lh_null;
    self->try_handle = lh_null;
    self->set_active = lh_null;
}

lh_bool_t
lh_ui_widget_api_is_valid(const lh_ui_widget_api_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_null_ne(lh_ptr_rcast(lh_void, self->get_rect));
}
