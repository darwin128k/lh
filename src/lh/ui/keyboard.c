/** @file keyboard.c @brief Retained virtual-keyboard grid. */

#include <lh/ui/keyboard.h>

#include <lh/core/util/addr.h>
#include <lh/core/util/interval.h>

static const lh_ui_object_class_t lh_ui_keyboard_class = {lh_ui_keyboard_paint,
                                                          lh_null,
                                                          lh_ui_keyboard_activate_object,
                                                          lh_ui_keyboard_move_focus,
                                                          lh_ui_keyboard_pointer,
                                                          lh_null,
                                                          lh_null,
                                                          lh_null,
                                                          lh_null,
                                                          lh_null};

lh_ui_object_t *
lh_ui_keyboard_get_object_mut(lh_ui_keyboard_t *self)
{
    return &self->object;
}

const lh_ui_keyboard_key_t *
lh_ui_keyboard_get_keys(const lh_ui_keyboard_t *self)
{
    return self->keys;
}

void
lh_ui_keyboard_set_keys(lh_ui_keyboard_t *self, const lh_ui_keyboard_key_t *keys)
{
    self->keys = keys;
}

lh_ui_keyboard_activate_cb
lh_ui_keyboard_get_activate(const lh_ui_keyboard_t *self)
{
    return self->activate;
}

void
lh_ui_keyboard_set_activate(lh_ui_keyboard_t *self, lh_ui_keyboard_activate_cb activate)
{
    self->activate = activate;
}

void *
lh_ui_keyboard_get_context(const lh_ui_keyboard_t *self)
{
    return self->context;
}

void
lh_ui_keyboard_set_context(lh_ui_keyboard_t *self, void *context)
{
    self->context = context;
}

lh_u8_t
lh_ui_keyboard_get_key_count(const lh_ui_keyboard_t *self)
{
    return self->key_count;
}

void
lh_ui_keyboard_set_key_count(lh_ui_keyboard_t *self, lh_u8_t count)
{
    self->key_count = count;
}

lh_u8_t
lh_ui_keyboard_get_columns(const lh_ui_keyboard_t *self)
{
    return self->columns;
}

void
lh_ui_keyboard_set_columns(lh_ui_keyboard_t *self, lh_u8_t columns)
{
    self->columns = columns;
}

lh_u8_t
lh_ui_keyboard_get_selected_index(const lh_ui_keyboard_t *self)
{
    return self->selected;
}

void
lh_ui_keyboard_set_selected_index(lh_ui_keyboard_t *self, lh_u8_t index)
{
    self->selected = index;
}

const lh_ui_object_t *
lh_ui_keyboard_get_object(const lh_ui_keyboard_t *self)
{
    return lh_addr_of(self->object);
}

const lh_ui_object_t *
lh_ui_keyboard_get_object_const(const lh_ui_keyboard_t *self)
{
    return lh_ui_keyboard_get_object(self);
}

lh_bool_t
lh_ui_keyboard_try_init(lh_ui_keyboard_t *self, const lh_math_rect_t *bounds,
                        const lh_ui_keyboard_key_t *keys, lh_u8_t count, lh_u8_t columns,
                        const lh_ui_style_t *style, lh_ui_keyboard_activate_cb activate,
                        void *context)
{
    lh_u8_t first = count;
    if (keys == lh_null || count == 0 || columns == 0)
    {
        return lh_bool_false;
    }
    for (lh_u8_t index = 0; index < count; ++index)
    {
        if (lh_ui_keyboard_key_get_value(&keys[index]) == 0)
        {
            continue;
        }
        if (lh_ui_keyboard_key_get_label(&keys[index]) == lh_null ||
            lh_ui_keyboard_key_get_label_length(&keys[index]) == 0)
        {
            return lh_bool_false;
        }
        if (first == count)
        {
            first = index;
        }
    }
    if (first == count)
    {
        return lh_bool_false;
    }

    lh_ui_object_init(lh_ui_keyboard_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_keyboard_get_object_mut(self), &lh_ui_keyboard_class);
    lh_ui_object_change_style(lh_ui_keyboard_get_object_mut(self), style);
    lh_ui_object_set_focusable(lh_ui_keyboard_get_object_mut(self), lh_bool_true);
    lh_ui_keyboard_set_keys(self, keys);
    lh_ui_keyboard_set_activate(self, activate);
    lh_ui_keyboard_set_context(self, context);
    lh_ui_keyboard_set_key_count(self, count);
    lh_ui_keyboard_set_columns(self, columns);
    lh_ui_keyboard_set_selected_index(self, first);
    return lh_bool_true;
}

lh_bool_t
lh_ui_keyboard_try_set_selected_index(lh_ui_keyboard_t *self, lh_u8_t index)
{
    const lh_ui_keyboard_key_t *keys = lh_ui_keyboard_get_keys(self);
    if (index >= lh_ui_keyboard_get_key_count(self) ||
        lh_ui_keyboard_key_get_value(&keys[index]) == 0)
    {
        return lh_bool_false;
    }
    if (lh_ui_keyboard_get_selected_index(self) != index)
    {
        lh_ui_keyboard_set_selected_index(self, index);
        lh_ui_object_invalidate(lh_ui_keyboard_get_object_mut(self));
    }
    return lh_bool_true;
}

void
lh_ui_keyboard_activate(lh_ui_keyboard_t *self)
{
    lh_ui_keyboard_activate_cb activate = lh_ui_keyboard_get_activate(self);
    const lh_ui_keyboard_key_t *keys = lh_ui_keyboard_get_keys(self);
    lh_u8_t selected = lh_ui_keyboard_get_selected_index(self);
    if (activate != lh_null && selected < lh_ui_keyboard_get_key_count(self) &&
        lh_ui_keyboard_key_get_value(&keys[selected]) != 0 &&
        lh_ui_object_is_enabled(lh_ui_keyboard_get_object_mut(self)))
    {
        activate(lh_ui_keyboard_get_context(self), self,
                 lh_ui_keyboard_key_get_value(&keys[selected]));
    }
}

void
lh_ui_keyboard_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                     const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_keyboard_t *self = (const lh_ui_keyboard_t *)object;
    const lh_ui_keyboard_key_t *keys = lh_ui_keyboard_get_keys(self);
    lh_u8_t key_count = lh_ui_keyboard_get_key_count(self);
    lh_u8_t columns = lh_ui_keyboard_get_columns(self);
    lh_u8_t selected_index = lh_ui_keyboard_get_selected_index(self);
    const lh_ui_style_t *style = lh_ui_object_get_style(object);
    lh_u16_t width = lh_math_rect_get_width(bounds);
    lh_u16_t height = lh_math_rect_get_height(bounds);
    lh_u16_t rows = (lh_u16_t)((key_count + columns - 1u) / columns);
    lh_u8_t padding_top, padding_right, padding_bottom, padding_left;
    if (style == lh_null || width == 0 || height == 0)
    {
        return;
    }
    lh_ui_style_get_padding(style, &padding_top, &padding_right, &padding_bottom, &padding_left);
    for (lh_u8_t index = 0; index < key_count; ++index)
    {
        lh_u16_t row = index / columns;
        lh_u16_t column = index % columns;
        lh_u16_t left = (lh_u32_t)width * column / columns;
        lh_u16_t right = (lh_u32_t)width * (column + 1u) / columns;
        lh_u16_t top = (lh_u32_t)height * row / rows;
        lh_u16_t bottom = (lh_u32_t)height * (row + 1u) / rows;
        lh_s32_t x = (lh_s32_t)lh_math_rect_get_x(bounds) + left;
        lh_s32_t y = (lh_s32_t)lh_math_rect_get_y(bounds) + top;
        lh_math_rect_t cell, text;
        lh_u32_t foreground, background;
        lh_ui_style_state_t state;
        lh_bool_t selected = (lh_bool_t)(focused && index == selected_index);

        if (lh_ui_keyboard_key_get_value(&keys[index]) == 0 || right <= left || bottom <= top ||
            !lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, x) ||
            !lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
        {
            continue;
        }
        lh_math_rect_init(&cell, (lh_s16_t)x, (lh_s16_t)y, right - left, bottom - top);
        state = lh_ui_object_get_style_state(object, selected);
        lh_ui_style_get_colors(style, state, &foreground, &background);
        if ((background & 0xFFu) != 0)
        {
            lh_ui_painter_fill_rect(painter, &cell, background);
        }
        x += padding_left;
        y += padding_top;
        if (!lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, x) ||
            !lh_interval_closed_contains_value(LH_S16_T_MIN, LH_S16_T_MAX, y))
        {
            continue;
        }
        lh_math_rect_init(&text, (lh_s16_t)x, (lh_s16_t)y,
                       right - left > (lh_u16_t)(padding_left + padding_right)
                           ? right - left - padding_left - padding_right
                           : 0,
                       bottom - top > (lh_u16_t)(padding_top + padding_bottom)
                           ? bottom - top - padding_top - padding_bottom
                           : 0);
        lh_ui_painter_draw_text(painter, &text, lh_ui_keyboard_key_get_label(&keys[index]),
                                lh_ui_keyboard_key_get_label_length(&keys[index]),
                                lh_ui_style_resolve_font(style), foreground,
                                LH_UI_TEXT_ALIGN_CENTER);
    }
}

void
lh_ui_keyboard_activate_object(lh_ui_object_t *object)
{
    lh_ui_keyboard_activate((lh_ui_keyboard_t *)object);
}

lh_ui_object_t *
lh_ui_keyboard_move_focus(lh_ui_object_t *scope, const lh_ui_object_t *focused, lh_u8_t direction)
{
    lh_ui_keyboard_t *self = (lh_ui_keyboard_t *)scope;
    const lh_ui_keyboard_key_t *keys = lh_ui_keyboard_get_keys(self);
    lh_u8_t columns = lh_ui_keyboard_get_columns(self);
    lh_u8_t key_count = lh_ui_keyboard_get_key_count(self);
    lh_s16_t selected = lh_ui_keyboard_get_selected_index(self);
    lh_s16_t row = (lh_s16_t)(selected / columns);
    lh_s16_t column = (lh_s16_t)(selected % columns);
    lh_s16_t rows = (lh_s16_t)((key_count + columns - 1u) / columns);
    (void)focused;

    if (direction == LH_UI_INPUT_LEFT)
    {
        --column;
    }
    else if (direction == LH_UI_INPUT_RIGHT)
    {
        ++column;
    }
    else if (direction == LH_UI_INPUT_UP)
    {
        --row;
    }
    else if (direction == LH_UI_INPUT_DOWN)
    {
        ++row;
    }
    else
    {
        return lh_null;
    }
    if (row < 0 || row >= rows || column < 0 || column >= columns)
    {
        return lh_null;
    }

    if (direction == LH_UI_INPUT_UP || direction == LH_UI_INPUT_DOWN)
    {
        while (row >= 0 && row < rows)
        {
            lh_u16_t index = (lh_u16_t)row * columns + (lh_u16_t)column;
            if (index < key_count && lh_ui_keyboard_key_get_value(&keys[index]) != 0)
            {
                lh_ui_keyboard_try_set_selected_index(self, (lh_u8_t)index);
                return scope;
            }
            row += direction == LH_UI_INPUT_UP ? -1 : 1;
        }
        return lh_null;
    }

    while (column >= 0 && column < columns)
    {
        lh_u16_t index = (lh_u16_t)row * columns + (lh_u16_t)column;
        if (index < key_count && lh_ui_keyboard_key_get_value(&keys[index]) != 0)
        {
            lh_ui_keyboard_try_set_selected_index(self, (lh_u8_t)index);
            return scope;
        }
        column += direction == LH_UI_INPUT_LEFT ? -1 : 1;
    }
    return lh_null;
}

lh_bool_t
lh_ui_keyboard_pointer(lh_ui_scene_t *scene, lh_ui_object_t *handler, lh_ui_object_t *target,
                       lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y)
{
    lh_ui_keyboard_t *self = (lh_ui_keyboard_t *)handler;
    const lh_ui_keyboard_key_t *keys = lh_ui_keyboard_get_keys(self);
    lh_u8_t columns = lh_ui_keyboard_get_columns(self);
    lh_u8_t key_count = lh_ui_keyboard_get_key_count(self);
    lh_math_rect_t bounds;
    lh_u16_t width, height, rows, index;
    lh_s32_t relative_x, relative_y;
    lh_u8_t column = 0, row = 0;
    (void)target;
    (void)pointer_id;

    if (action == LH_UI_POINTER_CANCEL)
    {
        return lh_bool_true;
    }
    if (!lh_ui_scene_try_get_absolute_bounds(scene, handler, &bounds))
    {
        return lh_bool_true;
    }
    width = lh_math_rect_get_width(&bounds);
    height = lh_math_rect_get_height(&bounds);
    rows = (lh_u16_t)((key_count + columns - 1u) / columns);
    if (width == 0 || height == 0)
    {
        return lh_bool_true;
    }
    relative_x = (lh_s32_t)x - lh_math_rect_get_x(&bounds);
    relative_y = (lh_s32_t)y - lh_math_rect_get_y(&bounds);
    if (relative_x < 0 || relative_y < 0 || relative_x >= width || relative_y >= height)
    {
        return lh_bool_true;
    }
    column = (lh_u8_t)((lh_u32_t)relative_x * columns / width);
    row = (lh_u8_t)((lh_u32_t)relative_y * rows / height);
    index = (lh_u16_t)row * columns + column;
    if (index >= key_count)
    {
        return lh_bool_true;
    }
    if (lh_ui_keyboard_key_get_value(&keys[index]) == 0)
    {
        return lh_bool_true;
    }
    lh_ui_keyboard_try_set_selected_index(self, (lh_u8_t)index);
    if (action == LH_UI_POINTER_UP)
    {
        lh_ui_keyboard_activate(self);
    }
    return lh_bool_true;
}
