/**
 * @file frect.c
 * @brief Implementation of lh/core/math/frect.h: the rect body on ::lh_math_fscalar_t, and the
 *        conversions to and from the integer line.
 */

#include <lh/core/math/frect.h>

#include <lh/core/math/rect/body.h>

/* -- Conversions ----------------------------------------------------------- */

lh_void
lh_math_frect_to_rect(lh_math_frect_t self, lh_math_rect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_point_t point;

    lh_math_fpoint_to_point(lh_ptr_deref(lh_math_frect_get_origin(lh_addr_of(self))),
                            lh_addr_of(point));
    lh_math_rect_t r;

    lh_math_rect_set_origin(lh_addr_of(r), point);
    lh_math_size_t size;

    lh_math_fsize_to_size(lh_ptr_deref(lh_math_frect_get_size(lh_addr_of(self))), lh_addr_of(size));
    lh_math_rect_set_size(lh_addr_of(r), size);
    lh_ptr_deref(out) = r;
}

lh_void
lh_math_rect_to_frect(lh_math_rect_t self, lh_math_frect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_fpoint_t fpoint;

    lh_math_point_to_fpoint(lh_ptr_deref(lh_math_rect_get_origin(lh_addr_of(self))),
                            lh_addr_of(fpoint));
    lh_math_frect_t r;

    lh_math_frect_set_origin(lh_addr_of(r), fpoint);
    lh_math_fsize_t fsize;

    lh_math_size_to_fsize(lh_ptr_deref(lh_math_rect_get_size(lh_addr_of(self))), lh_addr_of(fsize));
    lh_math_frect_set_size(lh_addr_of(r), fsize);
    lh_ptr_deref(out) = r;
}

lh_math_rect_body(lh_math_frect, lh_math_fpoint, lh_math_fsize, lh_math_fscalar_t)
