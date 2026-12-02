/** @file window.c @brief Titled, framed UI container. */

#include <lh/ui/window.h>

#include <lh/core/util/addr.h>
#include <lh/core/math.h>
#include <lh/core/util/interval.h>

#define LH_UI_WINDOW_RESIZE_HANDLE_SIZE 8
#define LH_UI_WINDOW_CLOSE_CONTROL_SIZE 8

void
lh_ui_window_fill(lh_ui_painter_t *painter, lh_s32_t x, lh_s32_t y, lh_s32_t width, lh_s32_t height,
                  lh_u32_t rgba)
{
    lh_ui_rect_t bounds;
    if (width <= 0 || height <= 0)
    {
        return;
    }
    if (x > LH_S16_T_MAX || y > LH_S16_T_MAX || x + width <= LH_S16_T_MIN ||
        y + height <= LH_S16_T_MIN)
    {
        return;
    }
    if (x < LH_S16_T_MIN)
    {
        width -= LH_S16_T_MIN - x;
        x = LH_S16_T_MIN;
    }
    if (y < LH_S16_T_MIN)
    {
        height -= LH_S16_T_MIN - y;
        y = LH_S16_T_MIN;
    }
    if (x + width > lh_cast_static(lh_s32_t, LH_S16_T_MAX) + 1)
    {
        width = lh_cast_static(lh_s32_t, LH_S16_T_MAX) + 1 - x;
    }
    if (y + height > lh_cast_static(lh_s32_t, LH_S16_T_MAX) + 1)
    {
        height = lh_cast_static(lh_s32_t, LH_S16_T_MAX) + 1 - y;
    }
    if (width <= 0 || height <= 0)
    {
        return;
    }
    lh_ui_rect_set(&bounds, (lh_s16_t)x, (lh_s16_t)y, (lh_u16_t)width, (lh_u16_t)height);
    lh_ui_painter_fill_rect(painter, &bounds, rgba);
}

lh_u16_t
lh_ui_window_add_padding(lh_u16_t base, lh_u16_t extra)
{
    lh_u32_t total = (lh_u32_t)base + extra;
    return total > LH_U16_T_MAX ? LH_U16_T_MAX : (lh_u16_t)total;
}

lh_ui_object_t *
lh_ui_window_get_object_mut(lh_ui_window_t *self)
{
    return &self->object;
}

const char *
lh_ui_window_get_title(const lh_ui_window_t *self)
{
    return self->title;
}

lh_u16_t
lh_ui_window_get_title_length(const lh_ui_window_t *self)
{
    return self->title_length;
}

lh_bool_t
lh_ui_window_is_draggable(const lh_ui_window_t *self)
{
    return self->draggable;
}

lh_bool_t
lh_ui_window_is_resizable(const lh_ui_window_t *self)
{
    return self->resizable;
}

lh_bool_t
lh_ui_window_is_resizing(const lh_ui_window_t *self)
{
    return self->resizing;
}

lh_u16_t
lh_ui_window_get_resize_minimum_width(const lh_ui_window_t *self)
{
    return self->resize_minimum_width;
}

lh_u16_t
lh_ui_window_get_resize_minimum_height(const lh_ui_window_t *self)
{
    return self->resize_minimum_height;
}

const lh_ui_object_t *
lh_ui_window_get_object(const lh_ui_window_t *self)
{
    return lh_addr_of(self->object);
}

void
lh_ui_window_set_title_length(lh_ui_window_t *self, lh_u16_t title_length)
{
    self->title_length = title_length;
}

lh_u16_t
lh_ui_window_get_gap(const lh_ui_window_t *self)
{
    return self->gap;
}

lh_u8_t
lh_ui_window_get_border_width(const lh_ui_window_t *self)
{
    return self->border_width;
}

void
lh_ui_window_set_border_width(lh_ui_window_t *self, lh_u8_t border_width)
{
    self->border_width = border_width;
}

lh_u8_t
lh_ui_window_get_title_height(const lh_ui_window_t *self)
{
    return self->title_height;
}

void
lh_ui_window_set_title_height(lh_ui_window_t *self, lh_u8_t title_height)
{
    self->title_height = title_height;
}

lh_u16_t
lh_ui_window_get_content_padding_top(const lh_ui_window_t *self)
{
    return self->content_padding_top;
}

void
lh_ui_window_set_content_padding_top(lh_ui_window_t *self, lh_u16_t content_padding_top)
{
    self->content_padding_top = content_padding_top;
}

lh_u16_t
lh_ui_window_get_content_padding_right(const lh_ui_window_t *self)
{
    return self->content_padding_right;
}

void
lh_ui_window_set_content_padding_right(lh_ui_window_t *self, lh_u16_t content_padding_right)
{
    self->content_padding_right = content_padding_right;
}

lh_u16_t
lh_ui_window_get_content_padding_bottom(const lh_ui_window_t *self)
{
    return self->content_padding_bottom;
}

void
lh_ui_window_set_content_padding_bottom(lh_ui_window_t *self, lh_u16_t content_padding_bottom)
{
    self->content_padding_bottom = content_padding_bottom;
}

lh_u16_t
lh_ui_window_get_content_padding_left(const lh_ui_window_t *self)
{
    return self->content_padding_left;
}

void
lh_ui_window_set_content_padding_left(lh_ui_window_t *self, lh_u16_t content_padding_left)
{
    self->content_padding_left = content_padding_left;
}

lh_u8_t
lh_ui_window_get_drag_pointer_id(const lh_ui_window_t *self)
{
    return self->drag_pointer_id;
}

void
lh_ui_window_set_drag_pointer_id(lh_ui_window_t *self, lh_u8_t drag_pointer_id)
{
    self->drag_pointer_id = drag_pointer_id;
}

lh_s16_t
lh_ui_window_get_drag_pointer_x(const lh_ui_window_t *self)
{
    return self->drag_pointer_x;
}

void
lh_ui_window_set_drag_pointer_x(lh_ui_window_t *self, lh_s16_t drag_pointer_x)
{
    self->drag_pointer_x = drag_pointer_x;
}

lh_s16_t
lh_ui_window_get_drag_pointer_y(const lh_ui_window_t *self)
{
    return self->drag_pointer_y;
}

void
lh_ui_window_set_drag_pointer_y(lh_ui_window_t *self, lh_s16_t drag_pointer_y)
{
    self->drag_pointer_y = drag_pointer_y;
}

lh_u8_t
lh_ui_window_get_resize_pointer_id(const lh_ui_window_t *self)
{
    return self->resize_pointer_id;
}

void
lh_ui_window_set_resize_pointer_id(lh_ui_window_t *self, lh_u8_t resize_pointer_id)
{
    self->resize_pointer_id = resize_pointer_id;
}

lh_s16_t
lh_ui_window_get_resize_pointer_x(const lh_ui_window_t *self)
{
    return self->resize_pointer_x;
}

void
lh_ui_window_set_resize_pointer_x(lh_ui_window_t *self, lh_s16_t resize_pointer_x)
{
    self->resize_pointer_x = resize_pointer_x;
}

lh_s16_t
lh_ui_window_get_resize_pointer_y(const lh_ui_window_t *self)
{
    return self->resize_pointer_y;
}

void
lh_ui_window_set_resize_pointer_y(lh_ui_window_t *self, lh_s16_t resize_pointer_y)
{
    self->resize_pointer_y = resize_pointer_y;
}

lh_u16_t
lh_ui_window_get_resize_start_width(const lh_ui_window_t *self)
{
    return self->resize_start_width;
}

void
lh_ui_window_set_resize_start_width(lh_ui_window_t *self, lh_u16_t resize_start_width)
{
    self->resize_start_width = resize_start_width;
}

lh_u16_t
lh_ui_window_get_resize_start_height(const lh_ui_window_t *self)
{
    return self->resize_start_height;
}

void
lh_ui_window_set_resize_start_height(lh_ui_window_t *self, lh_u16_t resize_start_height)
{
    self->resize_start_height = resize_start_height;
}

void
lh_ui_window_set_resize_minimum_width(lh_ui_window_t *self, lh_u16_t resize_minimum_width)
{
    self->resize_minimum_width = resize_minimum_width;
}

void
lh_ui_window_set_resize_minimum_height(lh_ui_window_t *self, lh_u16_t resize_minimum_height)
{
    self->resize_minimum_height = resize_minimum_height;
}

lh_bool_t
lh_ui_window_is_dragging(const lh_ui_window_t *self)
{
    return self->dragging;
}

void
lh_ui_window_set_dragging(lh_ui_window_t *self, lh_bool_t dragging)
{
    self->dragging = dragging;
}

void
lh_ui_window_set_resizing(lh_ui_window_t *self, lh_bool_t resizing)
{
    self->resizing = resizing;
}

lh_ui_window_close_cb
lh_ui_window_get_close_callback(const lh_ui_window_t *self)
{
    return self->close_callback;
}

void *
lh_ui_window_get_close_context(const lh_ui_window_t *self)
{
    return self->close_context;
}

void
lh_ui_window_set_close_context(lh_ui_window_t *self, void *close_context)
{
    self->close_context = close_context;
}

lh_u8_t
lh_ui_window_get_close_pointer_id(const lh_ui_window_t *self)
{
    return self->close_pointer_id;
}

void
lh_ui_window_set_close_pointer_id(lh_ui_window_t *self, lh_u8_t close_pointer_id)
{
    self->close_pointer_id = close_pointer_id;
}

lh_bool_t
lh_ui_window_is_close_pressed(const lh_ui_window_t *self)
{
    return self->close_pressed;
}

void
lh_ui_window_set_close_pressed(lh_ui_window_t *self, lh_bool_t close_pressed)
{
    self->close_pressed = close_pressed;
}

void
lh_ui_window_set_title(lh_ui_window_t *self, const char *title)
{
    self->title = title;
}

void
lh_ui_window_set_gap(lh_ui_window_t *self, lh_u16_t gap)
{
    self->gap = gap;
}

void
lh_ui_window_set_draggable(lh_ui_window_t *self, lh_bool_t draggable)
{
    self->draggable = draggable;
}

void
lh_ui_window_set_resizable(lh_ui_window_t *self, lh_bool_t resizable)
{
    self->resizable = resizable;
}

void
lh_ui_window_set_close_callback(lh_ui_window_t *self, lh_ui_window_close_cb close_callback)
{
    self->close_callback = close_callback;
}

void
lh_ui_window_arrange(lh_ui_object_t *object)
{
    lh_ui_window_t *self = (lh_ui_window_t *)object;
    const lh_ui_rect_t *bounds = lh_ui_object_get_bounds(object);
    const lh_ui_object_t *child;
    const lh_ui_layout_constraints_t *constraints;
    lh_ui_rect_t child_bounds;
    lh_u16_t padding_top, padding_right, padding_left;
    lh_u16_t minimum_width, maximum_width, minimum_height, maximum_height;
    lh_u16_t width, height;
    lh_s32_t content_width, cursor, child_x;

    padding_top = lh_ui_window_add_padding((lh_u16_t)(lh_ui_window_get_border_width(self) +
                                                      lh_ui_window_get_title_height(self) +
                                                      (lh_ui_window_get_title_height(self) != 0)),
                                           lh_ui_window_get_content_padding_top(self));
    padding_right = lh_ui_window_add_padding(lh_ui_window_get_border_width(self),
                                             lh_ui_window_get_content_padding_right(self));
    padding_left = lh_ui_window_add_padding(lh_ui_window_get_border_width(self),
                                            lh_ui_window_get_content_padding_left(self));
    content_width = (lh_s32_t)lh_ui_rect_get_width(bounds) - padding_left - padding_right;
    if (content_width < 0)
    {
        content_width = 0;
    }
    cursor = padding_top;
    child_x = padding_left > LH_S16_T_MAX ? LH_S16_T_MAX : padding_left;

    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        constraints = lh_ui_object_get_layout_constraints(child);
        minimum_width =
            constraints == lh_null ? 0 : lh_ui_layout_constraints_get_minimum_width(constraints);
        maximum_width = constraints == lh_null
                            ? LH_U16_T_MAX
                            : lh_ui_layout_constraints_get_maximum_width(constraints);
        minimum_height =
            constraints == lh_null ? 0 : lh_ui_layout_constraints_get_minimum_height(constraints);
        maximum_height = constraints == lh_null
                             ? LH_U16_T_MAX
                             : lh_ui_layout_constraints_get_maximum_height(constraints);
        if (maximum_width < minimum_width)
        {
            maximum_width = minimum_width;
        }
        if (maximum_height < minimum_height)
        {
            maximum_height = minimum_height;
        }

        width = (lh_u16_t)content_width;
        if (width < minimum_width)
        {
            width = minimum_width;
        }
        if (width > maximum_width)
        {
            width = maximum_width;
        }
        height = lh_ui_object_get_preferred_height(child);
        if (height < minimum_height)
        {
            height = minimum_height;
        }
        if (height > maximum_height)
        {
            height = maximum_height;
        }
        cursor = lh_math_min(cursor, LH_S16_T_MAX);
        lh_ui_rect_set(&child_bounds, (lh_s16_t)child_x, (lh_s16_t)cursor, width, height);
        lh_ui_object_set_layout_bounds((lh_ui_object_t *)child, &child_bounds);
        cursor += (lh_s32_t)height + lh_ui_window_get_gap(self);
    }
}

#define LH_UI_WINDOW_PAINT_FILL lh_ui_window_fill

void
lh_ui_window_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_window_t *self = (const lh_ui_window_t *)object;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_ui_style_state_t state = lh_ui_object_get_style_state(object, focused);
    lh_s32_t x = lh_ui_rect_get_x(bounds), y = lh_ui_rect_get_y(bounds);
    lh_s32_t width = lh_ui_rect_get_width(bounds), height = lh_ui_rect_get_height(bounds);
    lh_s32_t border = lh_ui_window_get_border_width(self);
    lh_s32_t inner_width, inner_height, separator_y;
    lh_ui_rect_t title_bounds;
    lh_ui_rect_t close_bounds;
    lh_s8_t shadow_x, shadow_y;
    lh_s32_t close_x, close_y;
    lh_u16_t title_text_width;
    lh_u8_t close_size;
    lh_u32_t background, foreground;
    lh_u32_t shadow_color;

    if (style == lh_null)
    {
        return;
    }
    lh_ui_style_get_colors(style, state, &foreground, &background);
    lh_ui_style_get_shadow(style, &shadow_x, &shadow_y, &shadow_color);
    lh_ui_painter_draw_shadow(painter, bounds, shadow_x, shadow_y, shadow_color);
    LH_UI_WINDOW_PAINT_FILL(painter, x, y, width, height, background);
    if (border > 0 && foreground != 0)
    {
        LH_UI_WINDOW_PAINT_FILL(painter, x, y, width, border, foreground);
        LH_UI_WINDOW_PAINT_FILL(painter, x, y + height - border, width, border, foreground);
        inner_height = height - 2 * border;
        LH_UI_WINDOW_PAINT_FILL(painter, x, y + border, border, inner_height, foreground);
        LH_UI_WINDOW_PAINT_FILL(painter, x + width - border, y + border, border, inner_height,
                                foreground);
    }
    separator_y = y + border + lh_ui_window_get_title_height(self);
    if (lh_ui_window_get_title_height(self) != 0 && foreground != 0 &&
        separator_y < y + height - border)
    {
        LH_UI_WINDOW_PAINT_FILL(painter, x + border, separator_y, width - 2 * border, 1,
                                foreground);
    }
    inner_width = width - 2 * border;
    if (inner_width < 0)
    {
        inner_width = 0;
    }
    if (lh_ui_window_get_title_height(self) != 0 &&
        height >= border + lh_ui_window_get_title_height(self))
    {
        if (x + border < LH_S16_T_MIN || x + border > LH_S16_T_MAX || y + border < LH_S16_T_MIN ||
            y + border > LH_S16_T_MAX)
        {
            return;
        }
        title_text_width = (lh_u16_t)inner_width;
        if (lh_ui_window_get_close_callback(self) != lh_null)
        {
            close_size = lh_ui_window_get_title_height(self) < LH_UI_WINDOW_CLOSE_CONTROL_SIZE
                             ? lh_ui_window_get_title_height(self)
                             : LH_UI_WINDOW_CLOSE_CONTROL_SIZE;
            title_text_width =
                title_text_width > close_size ? (lh_u16_t)(title_text_width - close_size) : 0;
        }
        lh_ui_rect_set(&title_bounds, (lh_s16_t)(x + border), (lh_s16_t)(y + border),
                       title_text_width, lh_ui_window_get_title_height(self));
        lh_ui_painter_draw_text(painter, &title_bounds, lh_ui_window_get_title(self),
                                lh_ui_window_get_title_length(self),
                                lh_ui_style_resolve_font(style), foreground,
                                lh_ui_style_resolve_align(style));
        if (lh_ui_window_get_close_callback(self) != lh_null && width > 2 * border)
        {
            close_size = lh_ui_window_get_title_height(self) < LH_UI_WINDOW_CLOSE_CONTROL_SIZE
                             ? lh_ui_window_get_title_height(self)
                             : LH_UI_WINDOW_CLOSE_CONTROL_SIZE;
            if (close_size > width - 2 * border)
            {
                close_size = (lh_u8_t)(width - 2 * border);
            }
            close_x = x + width - border - close_size;
            close_y = y + border + (lh_ui_window_get_title_height(self) - close_size) / 2;
            if (close_size != 0 &&
                lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, close_x) &&
                lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, close_y))
            {
                lh_ui_rect_set(&close_bounds, (lh_s16_t)close_x, (lh_s16_t)close_y, close_size,
                               close_size);
                lh_ui_painter_draw_text(painter, &close_bounds, "X", 1,
                                        lh_ui_style_resolve_font(style), foreground,
                                        LH_UI_TEXT_ALIGN_CENTER);
            }
        }
    }
    if (lh_ui_window_is_resizable(self) && width >= LH_UI_WINDOW_RESIZE_HANDLE_SIZE &&
        height >= LH_UI_WINDOW_RESIZE_HANDLE_SIZE && foreground != 0)
    {
        LH_UI_WINDOW_PAINT_FILL(painter, x + width - 7, y + height - 3, 2, 2, foreground);
        LH_UI_WINDOW_PAINT_FILL(painter, x + width - 5, y + height - 5, 2, 2, foreground);
        LH_UI_WINDOW_PAINT_FILL(painter, x + width - 3, y + height - 7, 2, 2, foreground);
    }
}

static const lh_ui_object_class_t lh_ui_window_class = {lh_ui_window_paint,
                                                        lh_ui_window_arrange,
                                                        lh_null,
                                                        lh_null,
                                                        lh_ui_window_pointer,
                                                        lh_ui_window_pointer,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null,
                                                        lh_null};
static const lh_ui_object_class_t lh_ui_window_resizable_class = {lh_ui_window_paint,
                                                                  lh_ui_window_arrange,
                                                                  lh_null,
                                                                  lh_null,
                                                                  lh_ui_window_resizable_pointer,
                                                                  lh_ui_window_resizable_pointer,
                                                                  lh_null,
                                                                  lh_null,
                                                                  lh_null,
                                                                  lh_null};
static const lh_ui_object_class_t lh_ui_window_close_class = {lh_ui_window_paint,
                                                              lh_ui_window_arrange,
                                                              lh_null,
                                                              lh_null,
                                                              lh_ui_window_close_pointer_route,
                                                              lh_ui_window_close_pointer_route,
                                                              lh_null,
                                                              lh_null,
                                                              lh_null,
                                                              lh_null};

lh_bool_t
lh_ui_window_try_start_resize(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_u8_t pointer_id,
                              lh_s16_t x, lh_s16_t y)
{
    lh_ui_rect_t absolute;
    lh_ui_object_t *object = lh_ui_window_get_object_mut(self);
    lh_u16_t width, height, handle_width, handle_height;
    lh_s32_t left, top, right, bottom;

    if (!lh_ui_window_is_resizable(self) ||
        !lh_ui_scene_try_get_absolute_bounds(scene, object, &absolute))
    {
        return lh_bool_false;
    }
    width = lh_ui_rect_get_width(&absolute);
    height = lh_ui_rect_get_height(&absolute);
    handle_width =
        width < LH_UI_WINDOW_RESIZE_HANDLE_SIZE ? width : LH_UI_WINDOW_RESIZE_HANDLE_SIZE;
    handle_height =
        height < LH_UI_WINDOW_RESIZE_HANDLE_SIZE ? height : LH_UI_WINDOW_RESIZE_HANDLE_SIZE;
    left = (lh_s32_t)lh_ui_rect_get_x(&absolute) + width - handle_width;
    top = (lh_s32_t)lh_ui_rect_get_y(&absolute) + height - handle_height;
    right = (lh_s32_t)lh_ui_rect_get_x(&absolute) + width;
    bottom = (lh_s32_t)lh_ui_rect_get_y(&absolute) + height;
    if (x < left || x >= right || y < top || y >= bottom)
    {
        return lh_bool_false;
    }

    lh_ui_window_set_resizing(self, lh_bool_true);
    lh_ui_window_set_resize_pointer_id(self, pointer_id);
    lh_ui_window_set_resize_pointer_x(self, x);
    lh_ui_window_set_resize_pointer_y(self, y);
    lh_ui_window_set_resize_start_width(self, width);
    lh_ui_window_set_resize_start_height(self, height);
    return lh_bool_true;
}

lh_bool_t
lh_ui_window_try_start_drag(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_u8_t pointer_id,
                            lh_s16_t x, lh_s16_t y)
{
    lh_ui_rect_t absolute;
    lh_s32_t left, top, right, bottom;
    lh_ui_object_t *object = lh_ui_window_get_object_mut(self);

    if (!lh_ui_window_is_draggable(self) || lh_ui_window_get_title_height(self) == 0 ||
        !lh_ui_scene_try_get_absolute_bounds(scene, object, &absolute))
    {
        return lh_bool_false;
    }
    left = (lh_s32_t)lh_ui_rect_get_x(&absolute) + lh_ui_window_get_border_width(self);
    top = (lh_s32_t)lh_ui_rect_get_y(&absolute) + lh_ui_window_get_border_width(self);
    right = (lh_s32_t)lh_ui_rect_get_x(&absolute) + lh_ui_rect_get_width(&absolute) -
            lh_ui_window_get_border_width(self);
    bottom = top + lh_ui_window_get_title_height(self);
    if (x < left || x >= right || y < top || y >= bottom)
    {
        return lh_bool_false;
    }

    lh_ui_window_set_dragging(self, lh_bool_true);
    lh_ui_window_set_drag_pointer_id(self, pointer_id);
    lh_ui_window_set_drag_pointer_x(self, x);
    lh_ui_window_set_drag_pointer_y(self, y);
    return lh_bool_true;
}

lh_bool_t
lh_ui_window_try_get_close_bounds(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_ui_rect_t *bounds)
{
    lh_ui_rect_t absolute;
    lh_s32_t x, y;
    lh_u16_t width, size;
    if (lh_ui_window_get_close_callback(self) == lh_null ||
        lh_ui_window_get_title_height(self) == 0 || scene == lh_null)
    {
        return lh_bool_false;
    }
    if (!lh_ui_scene_try_get_absolute_bounds(scene, lh_ui_window_get_object_mut(self), &absolute))
    {
        return lh_bool_false;
    }
    if (lh_ui_rect_get_height(&absolute) <
        (lh_u16_t)(lh_ui_window_get_border_width(self) + lh_ui_window_get_title_height(self)))
    {
        return lh_bool_false;
    }
    width = lh_ui_rect_get_width(&absolute);
    size = lh_ui_window_get_title_height(self) < LH_UI_WINDOW_CLOSE_CONTROL_SIZE
               ? lh_ui_window_get_title_height(self)
               : LH_UI_WINDOW_CLOSE_CONTROL_SIZE;
    if (width <= (lh_u16_t)(lh_ui_window_get_border_width(self) * 2u))
    {
        return lh_bool_false;
    }
    if (size > width - (lh_u16_t)(lh_ui_window_get_border_width(self) * 2u))
    {
        size = (lh_u8_t)(width - (lh_u16_t)(lh_ui_window_get_border_width(self) * 2u));
    }
    if (size == 0)
    {
        return lh_bool_false;
    }
    x = (lh_s32_t)lh_ui_rect_get_x(&absolute) + width - lh_ui_window_get_border_width(self) - size;
    y = (lh_s32_t)lh_ui_rect_get_y(&absolute) + lh_ui_window_get_border_width(self) +
        (lh_ui_window_get_title_height(self) - size) / 2;
    if (!lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, x) ||
        !lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
    {
        return lh_bool_false;
    }
    lh_ui_rect_set(bounds, (lh_s16_t)x, (lh_s16_t)y, size, size);
    return lh_bool_true;
}

const lh_ui_object_t *
lh_ui_window_get_object_const(const lh_ui_window_t *self)
{
    return lh_ui_window_get_object(self);
}

void
lh_ui_window_change_close_callback(lh_ui_window_t *self, lh_ui_window_close_cb callback,
                                   void *context)
{
    if (lh_ui_window_get_close_callback(self) == callback &&
        lh_ui_window_get_close_context(self) == context)
    {
        return;
    }
    lh_ui_window_set_close_callback(self, callback);
    lh_ui_window_set_close_context(self, callback == lh_null ? lh_null : context);
    lh_ui_window_set_close_pressed(self, lh_bool_false);
    lh_ui_object_set_class(lh_ui_window_get_object_mut(self),
                           callback == lh_null
                               ? (lh_ui_window_is_resizable(self) ? &lh_ui_window_resizable_class
                                                                  : &lh_ui_window_class)
                               : &lh_ui_window_close_class);
    lh_ui_object_invalidate(lh_ui_window_get_object_mut(self));
}

void
lh_ui_window_set_resize_minimum_size(lh_ui_window_t *self, lh_u16_t width, lh_u16_t height)
{
    lh_ui_window_set_resize_minimum_width(self, width == 0 ? 1 : width);
    lh_ui_window_set_resize_minimum_height(self, height == 0 ? 1 : height);
}

void
lh_ui_window_change_resizable(lh_ui_window_t *self, lh_bool_t resizable)
{
    lh_bool_t next = resizable ? lh_bool_true : lh_bool_false;
    if (lh_ui_window_is_resizable(self) == next)
    {
        return;
    }
    lh_ui_window_set_resizable(self, next);
    if (!lh_ui_window_is_resizable(self))
    {
        lh_ui_window_set_resizing(self, lh_bool_false);
    }
    lh_ui_object_set_class(lh_ui_window_get_object_mut(self),
                           lh_ui_window_get_close_callback(self) != lh_null
                               ? &lh_ui_window_close_class
                               : (lh_ui_window_is_resizable(self) ? &lh_ui_window_resizable_class
                                                                  : &lh_ui_window_class));
    lh_ui_object_invalidate(lh_ui_window_get_object_mut(self));
}

void
lh_ui_window_change_draggable(lh_ui_window_t *self, lh_bool_t draggable)
{
    lh_ui_window_set_draggable(self, draggable ? lh_bool_true : lh_bool_false);
    if (!lh_ui_window_is_draggable(self))
    {
        lh_ui_window_set_dragging(self, lh_bool_false);
    }
}

void
lh_ui_window_change_title(lh_ui_window_t *self, const char *title, lh_u16_t length)
{
    if (lh_ui_window_get_title(self) == title && lh_ui_window_get_title_length(self) == length)
    {
        return;
    }
    lh_ui_window_set_title(self, title);
    lh_ui_window_set_title_length(self, length);
    lh_ui_object_invalidate(lh_ui_window_get_object_mut(self));
}

void
lh_ui_window_change_gap(lh_ui_window_t *self, lh_u16_t gap)
{
    if (lh_ui_window_get_gap(self) == gap)
    {
        return;
    }
    lh_ui_window_set_gap(self, gap);
    lh_ui_object_invalidate_layout(lh_ui_window_get_object_mut(self));
    lh_ui_object_invalidate(lh_ui_window_get_object_mut(self));
}

void
lh_ui_window_set_content_padding(lh_ui_window_t *self, lh_u16_t top, lh_u16_t right,
                                 lh_u16_t bottom, lh_u16_t left)
{
    if (lh_ui_window_get_content_padding_top(self) == top &&
        lh_ui_window_get_content_padding_right(self) == right &&
        lh_ui_window_get_content_padding_bottom(self) == bottom &&
        lh_ui_window_get_content_padding_left(self) == left)
    {
        return;
    }
    lh_ui_window_set_content_padding_top(self, top);
    lh_ui_window_set_content_padding_right(self, right);
    lh_ui_window_set_content_padding_bottom(self, bottom);
    lh_ui_window_set_content_padding_left(self, left);
    lh_ui_object_invalidate_layout(lh_ui_window_get_object_mut(self));
    lh_ui_object_invalidate(lh_ui_window_get_object_mut(self));
}

lh_bool_t
lh_ui_window_close_pointer(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_u8_t pointer_id,
                           lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    if (action == LH_UI_POINTER_DOWN)
    {
        lh_ui_rect_t bounds;
        lh_s32_t dx, dy;
        if (!lh_ui_window_try_get_close_bounds(scene, self, &bounds))
        {
            return lh_bool_false;
        }
        dx = (lh_s32_t)x - lh_ui_rect_get_x(&bounds);
        dy = (lh_s32_t)y - lh_ui_rect_get_y(&bounds);
        if (dx < 0 || dy < 0 || dx >= lh_ui_rect_get_width(&bounds) ||
            dy >= lh_ui_rect_get_height(&bounds))
        {
            return lh_bool_false;
        }
        lh_ui_window_set_close_pressed(self, lh_bool_true);
        lh_ui_window_set_close_pointer_id(self, pointer_id);
        return lh_bool_true;
    }
    if (!lh_ui_window_is_close_pressed(self) ||
        lh_ui_window_get_close_pointer_id(self) != pointer_id)
    {
        return lh_bool_false;
    }
    if (action == LH_UI_POINTER_MOVE)
    {
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_UP || action == LH_UI_POINTER_CANCEL)
    {
        lh_ui_window_close_cb callback = lh_ui_window_get_close_callback(self);
        void *context = lh_ui_window_get_close_context(self);
        lh_bool_t activate = lh_bool_false;
        if (action == LH_UI_POINTER_UP)
        {
            lh_ui_rect_t bounds;
            if (lh_ui_window_try_get_close_bounds(scene, self, &bounds))
            {
                lh_s32_t dx = (lh_s32_t)x - lh_ui_rect_get_x(&bounds);
                lh_s32_t dy = (lh_s32_t)y - lh_ui_rect_get_y(&bounds);
                activate = (lh_bool_t)(dx >= 0 && dy >= 0 && dx < lh_ui_rect_get_width(&bounds) &&
                                       dy < lh_ui_rect_get_height(&bounds));
            }
        }
        lh_ui_window_set_close_pressed(self, lh_bool_false);
        if (activate && callback != lh_null)
        {
            callback(scene, self, context);
        }
        return lh_bool_true;
    }
    return lh_bool_true;
}

lh_bool_t
lh_ui_window_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                     lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_window_t *self = (lh_ui_window_t *)object;
    (void)target;

    if (action == LH_UI_POINTER_DOWN)
    {
        return lh_ui_window_try_start_drag(scene, self, pointer_id, x, y);
    }
    if (!lh_ui_window_is_dragging(self) || lh_ui_window_get_drag_pointer_id(self) != pointer_id)
    {
        return lh_bool_false;
    }
    if (action == LH_UI_POINTER_MOVE)
    {
        const lh_ui_rect_t *current = lh_ui_object_get_bounds(object);
        lh_ui_rect_t moved;
        lh_s32_t next_x =
            (lh_s32_t)lh_ui_rect_get_x(current) + x - lh_ui_window_get_drag_pointer_x(self);
        lh_s32_t next_y =
            (lh_s32_t)lh_ui_rect_get_y(current) + y - lh_ui_window_get_drag_pointer_y(self);
        next_x = lh_math_clamp(next_x, LH_S16_T_MIN, LH_S16_T_MAX);
        next_y = lh_math_clamp(next_y, LH_S16_T_MIN, LH_S16_T_MAX);
        lh_ui_rect_set(&moved, (lh_s16_t)next_x, (lh_s16_t)next_y, lh_ui_rect_get_width(current),
                       lh_ui_rect_get_height(current));
        lh_ui_object_set_layout_bounds(object, &moved);
        lh_ui_window_set_drag_pointer_x(self, x);
        lh_ui_window_set_drag_pointer_y(self, y);
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_UP || action == LH_UI_POINTER_CANCEL)
    {
        lh_ui_window_set_dragging(self, lh_bool_false);
        return lh_bool_true;
    }
    return lh_bool_false;
}

void
lh_ui_window_init(lh_ui_window_t *self, const lh_ui_rect_t *bounds, const char *title,
                  lh_u16_t title_length, const lh_ui_style_t *style, lh_u8_t border_width,
                  lh_u8_t title_height, lh_u16_t gap)
{
    lh_ui_object_init(lh_ui_window_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_window_get_object_mut(self), &lh_ui_window_class);
    lh_ui_object_change_style(lh_ui_window_get_object_mut(self), style);
    lh_ui_object_set_style_shadow_enabled(lh_ui_window_get_object_mut(self), lh_bool_true);
    lh_ui_window_set_border_width(self, border_width);
    lh_ui_window_set_title_height(self, title_height);
    lh_ui_window_set_content_padding_top(self, 0);
    lh_ui_window_set_content_padding_right(self, 0);
    lh_ui_window_set_content_padding_bottom(self, 0);
    lh_ui_window_set_content_padding_left(self, 0);
    lh_ui_window_set_drag_pointer_id(self, 0);
    lh_ui_window_set_drag_pointer_x(self, 0);
    lh_ui_window_set_drag_pointer_y(self, 0);
    lh_ui_window_set_resize_pointer_id(self, 0);
    lh_ui_window_set_resize_pointer_x(self, 0);
    lh_ui_window_set_resize_pointer_y(self, 0);
    lh_ui_window_set_resize_start_width(self, 0);
    lh_ui_window_set_resize_start_height(self, 0);
    lh_ui_window_set_resize_minimum_width(self, 1);
    lh_ui_window_set_resize_minimum_height(self, 1);
    lh_ui_window_set_draggable(self, lh_bool_true);
    lh_ui_window_set_dragging(self, lh_bool_false);
    lh_ui_window_set_resizable(self, lh_bool_false);
    lh_ui_window_set_resizing(self, lh_bool_false);
    lh_ui_window_set_close_callback(self, lh_null);
    lh_ui_window_set_close_context(self, lh_null);
    lh_ui_window_set_close_pointer_id(self, 0);
    lh_ui_window_set_close_pressed(self, lh_bool_false);
    lh_ui_window_set_title(self, lh_null);
    lh_ui_window_set_title_length(self, 0);
    lh_ui_window_set_gap(self, gap);
    lh_ui_window_change_title(self, title, title_length);
}

lh_bool_t
lh_ui_window_resizable_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                               lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x,
                               lh_s16_t y)
{
    lh_ui_window_t *self = (lh_ui_window_t *)object;
    if (action == LH_UI_POINTER_DOWN &&
        lh_ui_window_try_start_resize(scene, self, pointer_id, x, y))
    {
        return lh_bool_true;
    }
    if (lh_ui_window_is_resizing(self) && lh_ui_window_get_resize_pointer_id(self) == pointer_id)
    {
        if (action == LH_UI_POINTER_MOVE)
        {
            const lh_ui_rect_t *current = lh_ui_object_get_bounds(object);
            lh_ui_rect_t resized;
            lh_s32_t width = (lh_s32_t)lh_ui_window_get_resize_start_width(self) + x -
                             lh_ui_window_get_resize_pointer_x(self);
            lh_s32_t height = (lh_s32_t)lh_ui_window_get_resize_start_height(self) + y -
                              lh_ui_window_get_resize_pointer_y(self);
            if (width < lh_ui_window_get_resize_minimum_width(self))
            {
                width = lh_ui_window_get_resize_minimum_width(self);
            }
            if (height < lh_ui_window_get_resize_minimum_height(self))
            {
                height = lh_ui_window_get_resize_minimum_height(self);
            }
            width = lh_math_min(width, LH_U16_T_MAX);
            height = lh_math_min(height, LH_U16_T_MAX);
            lh_ui_rect_set(&resized, lh_ui_rect_get_x(current), lh_ui_rect_get_y(current),
                           (lh_u16_t)width, (lh_u16_t)height);
            lh_ui_object_set_bounds(object, &resized);
            lh_ui_scene_layout(scene);
            return lh_bool_true;
        }
        if (action == LH_UI_POINTER_UP || action == LH_UI_POINTER_CANCEL)
        {
            lh_ui_window_set_resizing(self, lh_bool_false);
            return lh_bool_true;
        }
    }
    return lh_ui_window_pointer(scene, object, target, pointer_id, action, x, y);
}

lh_bool_t
lh_ui_window_close_pointer_route(lh_ui_scene_t *scene, lh_ui_object_t *object,
                                 lh_ui_object_t *target, lh_u8_t pointer_id,
                                 lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_window_t *self = (lh_ui_window_t *)object;
    if (lh_ui_window_close_pointer(scene, self, pointer_id, action, x, y))
    {
        return lh_bool_true;
    }
    if (lh_ui_window_is_resizable(self))
    {
        return lh_ui_window_resizable_pointer(scene, object, target, pointer_id, action, x, y);
    }
    return lh_ui_window_pointer(scene, object, target, pointer_id, action, x, y);
}
