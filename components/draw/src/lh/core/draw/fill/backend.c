/**
 * @file backend.c
 * @brief A backend that keeps the fills of a frame in an array.
 */

#include <lh/core/draw/fill/backend.h>

#include <lh/core/attribute/unused.h>

lh_void
lh_draw_fill_backend_begin(lh_ptr context, const lh_math_rect_t *damage)
{
    LH_ATTRIBUTE_UNUSED(damage);
    lh_array_clear(lh_cast_static(lh_array_t *, context));
}

lh_void
lh_draw_fill_backend_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_draw_fill_t fill;
    lh_draw_fill_init(lh_addr_of(fill), rect, color);
    lh_array_push_back(lh_cast_static(lh_array_t *, context), lh_addr_of(fill));
}

lh_void
lh_draw_fill_backend_init(lh_draw_backend_t *backend)
{
    lh_draw_backend_init(backend);
    lh_draw_backend_set_begin(backend, lh_draw_fill_backend_begin);
    lh_draw_backend_set_fill_rect(backend, lh_draw_fill_backend_fill_rect);
    lh_draw_backend_set_blit(backend, lh_null);
    lh_draw_backend_set_blit_mask(backend, lh_null);
    lh_draw_backend_set_fill_round(backend, lh_null);
    lh_draw_backend_set_border(backend, lh_null);
}
