/**
 * @file backend.c
 * @brief The contract under the machine: one slot per primitive.
 */

#include <lh/core/draw/backend.h>

#include <lh/core/assert/runtime.h>

lh_draw_backend_begin_fn *
lh_draw_backend_get_begin(const lh_draw_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->begin;
}

lh_void
lh_draw_backend_set_begin(lh_draw_backend_t *self, lh_draw_backend_begin_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->begin = fn;
}

lh_draw_backend_fill_rect_fn *
lh_draw_backend_get_fill_rect(const lh_draw_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->fill_rect;
}

lh_void
lh_draw_backend_set_fill_rect(lh_draw_backend_t *self, lh_draw_backend_fill_rect_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->fill_rect = fn;
}

lh_draw_backend_end_fn *
lh_draw_backend_get_end(const lh_draw_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->end;
}

lh_void
lh_draw_backend_set_end(lh_draw_backend_t *self, lh_draw_backend_end_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->end = fn;
}

lh_void
lh_draw_backend_init(lh_draw_backend_t *self)
{
    lh_draw_backend_set_begin(self, lh_null);
    lh_draw_backend_set_fill_rect(self, lh_null);
    lh_draw_backend_set_end(self, lh_null);
}

lh_bool_t
lh_draw_backend_is_complete(const lh_draw_backend_t *self)
{
    return lh_null_ne(lh_ptr_rcast(lh_void, lh_draw_backend_get_fill_rect(self)));
}
