/**
 * @file fsize.c
 * @brief Implementation of lh/core/math/fsize.h: the size body on ::lh_math_fscalar_t, and the
 *        conversions to and from the integer line.
 */

#include <lh/core/math/fsize.h>

#include <lh/core/math/size/body.h>

/* -- Conversions ----------------------------------------------------------- */

lh_void
lh_math_fsize_to_size(lh_math_fsize_t self, lh_math_size_t *out)
{
    lh_math_fpoint_to_point(self, out);
}

lh_void
lh_math_size_to_fsize(lh_math_size_t self, lh_math_fsize_t *out)
{
    lh_math_point_to_fpoint(self, out);
}

lh_math_size_body(lh_math_fsize, lh_math_fpoint, lh_math_fscalar_t)
