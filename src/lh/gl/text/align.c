/**
 * @file align.c
 * @brief Implementation of `lh/gl/text/align.h`.
 */

#include <lh/gl/text/align.h>

lh_gl_scalar_t
lh_gl_text_align_get_dx(lh_gl_text_align_h_t horizontal, lh_gl_scalar_t room, lh_gl_scalar_t own)
{
    if (horizontal == lh_gl_text_align_h_center)
    {
        /* ::lh_gl_scalar_centre: half-up, leftover half-pixel to the right / bottom.
           Measured on the demo's Hide panel button (box 180..207, ink 15 rows). */
        return lh_gl_scalar_centre(room, own);
    }
    if (horizontal == lh_gl_text_align_h_right)
    {
        return lh_gl_scalar_slack(room, own);
    }
    return lh_gl_scalar(0);
}

lh_gl_scalar_t
lh_gl_text_align_get_dy(lh_gl_text_align_v_t vertical, lh_gl_scalar_t room, lh_gl_scalar_t own)
{
    if (vertical == lh_gl_text_align_v_center)
    {
        return lh_gl_scalar_centre(room, own);
    }
    if (vertical == lh_gl_text_align_v_bottom)
    {
        return lh_gl_scalar_slack(room, own);
    }
    return lh_gl_scalar(0);
}

lh_void
lh_gl_text_align_get_origin(const lh_gl_rect_t *box, const lh_gl_insets_t *padding,
                            lh_gl_size_t size, lh_gl_text_align_h_t horizontal,
                            lh_gl_text_align_v_t vertical, lh_gl_point_t *out)
{
    /* The empty box and the zero padding live here, not inside the branches below:
       the pointers that name them are read after the branches end, so a variable
       declared inside one would already be gone. */
    lh_gl_rect_t empty_box;
    if (lh_null_eq(box))
    {
        lh_gl_rect_init_empty(lh_addr_of(empty_box));
        box = lh_addr_of(empty_box);
    }
    lh_gl_insets_t no_padding;
    if (lh_null_eq(padding))
    {
        lh_gl_insets_init_all(lh_addr_of(no_padding), 0);
        padding = lh_addr_of(no_padding);
    }

    /* Only the room the padding leaves, and never past the near edge: text wider
       than its box has nowhere to go, so every alignment starts it at the left or
       the top and it overflows the same way for all of them. */
    lh_gl_rect_t inner;
    lh_gl_insets_shrink(padding, box, lh_addr_of(inner));
    const lh_gl_point_t *at = lh_gl_rect_get_origin(lh_addr_of(inner));
    const lh_gl_size_t *room = lh_gl_rect_get_size(lh_addr_of(inner));
    lh_gl_point_init(
        out,
        lh_gl_point_get_x(at) + lh_gl_text_align_get_dx(horizontal, lh_gl_size_get_width(room),
                                                        lh_gl_size_get_width(lh_addr_of(size))),
        lh_gl_point_get_y(at) + lh_gl_text_align_get_dy(vertical, lh_gl_size_get_height(room),
                                                        lh_gl_size_get_height(lh_addr_of(size))));
}
