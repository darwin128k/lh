/**
 * @file backend.c
 * @brief The converter as a backend of the machine.
 */

#include <lh/core/draw/converter/backend.h>

#include <lh/core/util/addr.h>

lh_void
lh_draw_converter_backend_begin(lh_ptr context, const lh_math_rect_t *damage)
{
    const lh_draw_converter_t *self = lh_cast_static(const lh_draw_converter_t *, context);
    lh_draw_backend_begin(lh_draw_converter_get_next(self),
                          lh_draw_converter_get_next_context(self), damage);
}

lh_void
lh_draw_converter_backend_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color)
{
    const lh_draw_converter_t *self = lh_cast_static(const lh_draw_converter_t *, context);
    lh_u32_t converted;
    if (lh_draw_converter_try_convert(self, color, lh_addr_of(converted)))
    {
        lh_draw_backend_fill_rect(lh_draw_converter_get_next(self),
                                  lh_draw_converter_get_next_context(self), rect, converted);
    }
}

lh_void
lh_draw_converter_backend_end(lh_ptr context)
{
    const lh_draw_converter_t *self = lh_cast_static(const lh_draw_converter_t *, context);
    lh_draw_backend_end(lh_draw_converter_get_next(self), lh_draw_converter_get_next_context(self));
}

lh_void
lh_draw_converter_backend_init(lh_draw_backend_t *backend)
{
    lh_draw_backend_init(backend);
    lh_draw_backend_set_begin(backend, lh_draw_converter_backend_begin);
    lh_draw_backend_set_fill_rect(backend, lh_draw_converter_backend_fill_rect);
    lh_draw_backend_set_end(backend, lh_draw_converter_backend_end);
}
