/**
 * @file backend.c
 * @brief The memory target as a backend of the machine.
 */

#include <lh/core/draw/target/backend.h>

lh_void
lh_draw_target_backend_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_draw_target_fill_rect(lh_cast_static(lh_draw_target_t *, context), rect, color);
}

lh_void
lh_draw_target_backend_init(lh_draw_backend_t *backend)
{
    lh_draw_backend_init(backend);
    lh_draw_backend_set_fill_rect(backend, lh_draw_target_backend_fill_rect);
    lh_draw_backend_set_blit(backend, lh_null);
}
