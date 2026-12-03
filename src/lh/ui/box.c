/**
 * @file box.c
 * @brief Implementation of `lh/ui/box.h`.
 */

#include <lh/ui/box.h>

#include <lh/core/math.h>
#include <lh/core/util/ptr.h>

void
lh_ui_box_get_inner(const lh_math_rect_t *bounds, lh_u8_t width, lh_math_rect_t *inner)
{
    const lh_math_scalar_t box_width = lh_math_rect_get_width(bounds);
    const lh_math_scalar_t box_height = lh_math_rect_get_height(bounds);
    const lh_math_scalar_t edge_x = lh_math_min(box_width, lh_cast_static(lh_math_scalar_t, width));
    const lh_math_scalar_t edge_y =
        lh_math_min(box_height, lh_cast_static(lh_math_scalar_t, width));
    const lh_math_scalar_t across = edge_x * 2;
    const lh_math_scalar_t down = edge_y * 2;

    lh_math_rect_init(
        inner, lh_math_rect_get_x(bounds) + edge_x, lh_math_rect_get_y(bounds) + edge_y,
        box_width > across ? box_width - across : 0, box_height > down ? box_height - down : 0);
}

lh_u8_t
lh_ui_box_get_border_width(const lh_ui_style_t *style)
{
    lh_u8_t width;
    lh_u32_t rgba;

    lh_ui_style_get_border(style, &width, &rgba);
    return lh_bit_and(rgba, 0xFFU) != 0U ? width : 0U;
}

void
lh_ui_box_get_insets(const lh_ui_style_t *style, lh_u16_t *top, lh_u16_t *right, lh_u16_t *bottom,
                     lh_u16_t *left)
{
    const lh_u16_t border = lh_ui_box_get_border_width(style);
    lh_u8_t padding_top;
    lh_u8_t padding_right;
    lh_u8_t padding_bottom;
    lh_u8_t padding_left;

    lh_ui_style_get_padding(style, &padding_top, &padding_right, &padding_bottom, &padding_left);
    lh_ptr_deref(top) = lh_cast_static(lh_u16_t, border + padding_top);
    lh_ptr_deref(right) = lh_cast_static(lh_u16_t, border + padding_right);
    lh_ptr_deref(bottom) = lh_cast_static(lh_u16_t, border + padding_bottom);
    lh_ptr_deref(left) = lh_cast_static(lh_u16_t, border + padding_left);
}

void
lh_ui_box_paint_border(lh_ui_painter_t *painter, const lh_math_rect_t *bounds, lh_u8_t width,
                       lh_u32_t rgba)
{
    if (width == 0U)
    {
        return;
    }
    lh_math_rect_t inner;
    lh_ui_box_get_inner(bounds, width, &inner);
    const lh_math_scalar_t left = lh_math_rect_get_x(bounds);
    const lh_math_scalar_t top = lh_math_rect_get_y(bounds);
    const lh_math_scalar_t box_width = lh_math_rect_get_width(bounds);
    const lh_math_scalar_t box_height = lh_math_rect_get_height(bounds);
    const lh_math_scalar_t edge_x = lh_math_min(box_width, lh_cast_static(lh_math_scalar_t, width));
    const lh_math_scalar_t edge_y =
        lh_math_min(box_height, lh_cast_static(lh_math_scalar_t, width));
    const lh_math_scalar_t rows = lh_math_rect_get_height(&inner);

    lh_math_rect_t edge;
    lh_math_rect_init(&edge, left, top, box_width, edge_y);
    lh_ui_painter_fill_rect(painter, &edge, rgba);
    lh_math_rect_init(&edge, left, top + box_height - edge_y, box_width, edge_y);
    lh_ui_painter_fill_rect(painter, &edge, rgba);
    lh_math_rect_init(&edge, left, lh_math_rect_get_y(&inner), edge_x, rows);
    lh_ui_painter_fill_rect(painter, &edge, rgba);
    lh_math_rect_init(&edge, left + box_width - edge_x, lh_math_rect_get_y(&inner), edge_x, rows);
    lh_ui_painter_fill_rect(painter, &edge, rgba);
}

void
lh_ui_box_get_content(const lh_math_rect_t *bounds, const lh_ui_style_t *style,
                      lh_math_rect_t *content)
{
    lh_u16_t top;
    lh_u16_t right;
    lh_u16_t bottom;
    lh_u16_t left;

    lh_ui_box_get_insets(style, &top, &right, &bottom, &left);
    const lh_math_scalar_t across = lh_cast_static(lh_math_scalar_t, left) + right;
    const lh_math_scalar_t down = lh_cast_static(lh_math_scalar_t, top) + bottom;
    const lh_math_scalar_t width = lh_math_rect_get_width(bounds);
    const lh_math_scalar_t height = lh_math_rect_get_height(bounds);

    lh_math_rect_init(content, lh_math_rect_get_x(bounds) + left, lh_math_rect_get_y(bounds) + top,
                      width > across ? width - across : 0, height > down ? height - down : 0);
}

void
lh_ui_box_paint(lh_ui_painter_t *painter, const lh_math_rect_t *bounds, const lh_ui_style_t *style,
                lh_ui_style_state_t state, lh_bool_t shadow)
{
    lh_u32_t background;

    lh_ui_style_get_colors(style, state, lh_null, &background);
    const lh_u8_t border_width = lh_ui_box_get_border_width(style);
    if (shadow)
    {
        lh_s8_t shadow_x;
        lh_s8_t shadow_y;
        lh_u32_t shadow_color;

        lh_ui_style_get_shadow(style, &shadow_x, &shadow_y, &shadow_color);
        lh_ui_painter_draw_shadow(painter, bounds, shadow_x, shadow_y, shadow_color);
    }
    if (border_width == 0U)
    {
        if (background != 0U)
        {
            lh_ui_painter_fill_rect(painter, bounds, background);
        }
        return;
    }
    lh_u8_t ignored_width;
    lh_u32_t border_color;

    lh_ui_style_get_border(style, &ignored_width, &border_color);
    lh_ui_box_paint_border(painter, bounds, border_width, border_color);
    if (background != 0U)
    {
        lh_math_rect_t inner;

        lh_ui_box_get_inner(bounds, border_width, &inner);
        lh_ui_painter_fill_rect(painter, &inner, background);
    }
}

void
lh_ui_box_get_object_insets(const lh_ui_object_t *object, lh_u16_t *top, lh_u16_t *right,
                            lh_u16_t *bottom, lh_u16_t *left)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(object);

    if (lh_null_eq(style))
    {
        lh_ptr_deref(top) = 0U;
        lh_ptr_deref(right) = 0U;
        lh_ptr_deref(bottom) = 0U;
        lh_ptr_deref(left) = 0U;
        return;
    }
    lh_ui_box_get_insets(style, top, right, bottom, left);
}

lh_bool_t
lh_ui_box_try_paint_object(lh_ui_painter_t *painter, const lh_ui_object_t *object,
                           const lh_math_rect_t *bounds, lh_bool_t focused, lh_math_rect_t *content)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(object);

    if (lh_null_eq(style))
    {
        return lh_bool_false;
    }
    lh_ui_box_paint(painter, bounds, style, lh_ui_object_get_style_state(object, focused),
                    lh_ui_object_is_style_shadow_enabled(object));
    lh_ui_box_get_content(bounds, style, content);
    return lh_bool_true;
}

void
lh_ui_box_get_object_content(const lh_ui_object_t *object, const lh_math_rect_t *bounds,
                             lh_math_rect_t *content)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(object);

    if (lh_null_eq(style))
    {
        *content = *bounds;
        return;
    }
    lh_ui_box_get_content(bounds, style, content);
}

void
lh_ui_box_get_local_content(const lh_ui_object_t *object, lh_math_rect_t *content)
{
    const lh_math_rect_t *bounds = lh_ui_object_get_bounds(object);
    lh_math_rect_t local;

    /* The rule of a painted box, from a corner at 0, 0. */
    lh_math_rect_init(&local, 0, 0, lh_math_rect_get_width(bounds),
                      lh_math_rect_get_height(bounds));
    lh_ui_box_get_object_content(object, &local, content);
}

void
lh_ui_box_paint_object(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_math_rect_t *bounds, lh_bool_t focused)
{
    lh_math_rect_t content;

    (void)lh_ui_box_try_paint_object(painter, object, bounds, focused, &content);
}

void
lh_ui_box_arrange_center(lh_ui_object_t *object)
{
    lh_math_rect_t content;

    lh_ui_box_get_local_content(object, &content);
    for (lh_ui_object_t *child = lh_ui_object_get_first_child_mut(object); !lh_null_eq(child);
         child = lh_ui_object_get_next_sibling_mut(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        const lh_math_rect_t *current = lh_ui_object_get_bounds(child);
        const lh_u16_t width = lh_math_rect_get_width(current);
        const lh_u16_t height = lh_math_rect_get_height(current);
        /* A child larger than the content starts at its corner rather than before it. */
        const lh_s32_t x =
            lh_math_rect_get_x(&content) + (width < lh_math_rect_get_width(&content)
                                                ? (lh_math_rect_get_width(&content) - width) / 2
                                                : 0);
        const lh_s32_t y =
            lh_math_rect_get_y(&content) + (height < lh_math_rect_get_height(&content)
                                                ? (lh_math_rect_get_height(&content) - height) / 2
                                                : 0);
        lh_math_rect_t centred;

        lh_math_rect_init(&centred, lh_cast_static(lh_s16_t, x), lh_cast_static(lh_s16_t, y), width,
                          height);
        lh_ui_object_set_layout_bounds(child, &centred);
    }
}

void
lh_ui_box_arrange_fill(lh_ui_object_t *object)
{
    lh_math_rect_t content;

    lh_ui_box_get_local_content(object, &content);
    for (lh_ui_object_t *child = lh_ui_object_get_first_child_mut(object); !lh_null_eq(child);
         child = lh_ui_object_get_next_sibling_mut(child))
    {
        if (!lh_ui_object_is_collapsed(child))
        {
            lh_ui_object_set_layout_bounds(child, &content);
        }
    }
}
