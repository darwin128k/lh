/**
 * @file converter.c
 * @brief A colour converter between the machine and a backend.
 */

#include <lh/core/draw/converter.h>

#include <lh/core/assert/runtime.h>

lh_draw_converter_fn *
lh_draw_converter_get_convert(const lh_draw_converter_t *self)
{
    lh_assert_runtime_ref(self);
    return self->convert;
}

lh_void
lh_draw_converter_set_convert(lh_draw_converter_t *self, lh_draw_converter_fn *convert)
{
    lh_assert_runtime_ref(self);
    self->convert = convert;
}

lh_ptr
lh_draw_converter_get_context(const lh_draw_converter_t *self)
{
    lh_assert_runtime_ref(self);
    return self->context;
}

lh_void
lh_draw_converter_set_context(lh_draw_converter_t *self, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->context = context;
}

const lh_draw_backend_t *
lh_draw_converter_get_next(const lh_draw_converter_t *self)
{
    lh_assert_runtime_ref(self);
    return self->next;
}

lh_void
lh_draw_converter_set_next(lh_draw_converter_t *self, const lh_draw_backend_t *next)
{
    lh_assert_runtime_ref(self);
    self->next = next;
}

lh_ptr
lh_draw_converter_get_next_context(const lh_draw_converter_t *self)
{
    lh_assert_runtime_ref(self);
    return self->next_context;
}

lh_void
lh_draw_converter_set_next_context(lh_draw_converter_t *self, lh_ptr next_context)
{
    lh_assert_runtime_ref(self);
    self->next_context = next_context;
}

lh_void
lh_draw_converter_init(lh_draw_converter_t *self, lh_draw_converter_fn *convert, lh_ptr context,
                       const lh_draw_backend_t *next, lh_ptr next_context)
{
    lh_draw_converter_set_convert(self, convert);
    lh_draw_converter_set_context(self, context);
    lh_draw_converter_set_next(self, next);
    lh_draw_converter_set_next_context(self, next_context);
}

lh_bool_t
lh_draw_converter_try_convert(const lh_draw_converter_t *self, lh_u32_t color, lh_u32_t *out)
{
    return lh_draw_converter_get_convert(self)(lh_draw_converter_get_context(self), color, out);
}
