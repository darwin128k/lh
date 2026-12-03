/** @file keyboard.c @brief Retained virtual-keyboard grid. */

#include <lh/ui/keyboard.h>

#include <lh/core/util/addr.h>
#include <lh/ui/box.h>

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

const lh_ui_style_t *
lh_ui_keyboard_get_key_style(const lh_ui_keyboard_t *self)
{
    return self->key_style;
}

void
lh_ui_keyboard_set_key_style(lh_ui_keyboard_t *self, const lh_ui_style_t *style)
{
    self->key_style = style;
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
    return self->selected_index;
}

void
lh_ui_keyboard_set_selected_index(lh_ui_keyboard_t *self, lh_u8_t index)
{
    self->selected_index = index;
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
    lh_ui_keyboard_set_key_style(self, lh_null);
    lh_ui_keyboard_set_activate(self, activate);
    lh_ui_keyboard_set_context(self, context);
    lh_ui_keyboard_set_key_count(self, count);
    lh_ui_keyboard_set_columns(self, columns);
    lh_ui_keyboard_set_selected_index(self, first);
    return lh_bool_true;
}

void
lh_ui_keyboard_change_key_style(lh_ui_keyboard_t *self, const lh_ui_style_t *style)
{
    if (lh_ui_keyboard_get_key_style(self) == style)
    {
        return;
    }
    lh_ui_keyboard_set_key_style(self, style);
    lh_ui_object_invalidate(lh_ui_keyboard_get_object_mut(self));
}

void
lh_ui_keyboard_get_content(const lh_ui_keyboard_t *self, const lh_math_rect_t *bounds,
                           lh_math_rect_t *content)
{
    const lh_ui_style_t *style = lh_ui_object_get_style(lh_ui_keyboard_get_object(self));

    if (lh_null_eq(style))
    {
        *content = *bounds;
        return;
    }
    lh_ui_box_get_content(bounds, style, content);
}

lh_bool_t
lh_ui_keyboard_try_get_key_bounds(const lh_ui_keyboard_t *self, const lh_math_rect_t *content,
                                  lh_u8_t index, lh_math_rect_t *key)
{
    const lh_s64_t columns = lh_ui_keyboard_get_columns(self);
    const lh_s64_t rows = (lh_ui_keyboard_get_key_count(self) + columns - 1) / columns;
    const lh_s64_t width = lh_math_rect_get_width(content);
    const lh_s64_t height = lh_math_rect_get_height(content);
    const lh_s64_t column = index % columns;
    const lh_s64_t row = index / columns;
    /* Each edge is its share of the content, so the cells tile it with no gap. */
    const lh_math_scalar_t left = lh_cast_static(lh_math_scalar_t, width * column / columns);
    const lh_math_scalar_t right = lh_cast_static(lh_math_scalar_t, width * (column + 1) / columns);
    const lh_math_scalar_t top = lh_cast_static(lh_math_scalar_t, height * row / rows);
    const lh_math_scalar_t bottom = lh_cast_static(lh_math_scalar_t, height * (row + 1) / rows);

    if (right <= left || bottom <= top)
    {
        return lh_bool_false;
    }
    lh_math_rect_init(key, lh_math_rect_get_x(content) + left, lh_math_rect_get_y(content) + top,
                      right - left, bottom - top);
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

lh_bool_t
lh_ui_keyboard_try_find_key(const lh_ui_keyboard_t *self, const lh_math_rect_t *content,
                            lh_math_point_t point, lh_u8_t *index)
{
    for (lh_u8_t candidate = 0; candidate < lh_ui_keyboard_get_key_count(self); ++candidate)
    {
        lh_math_rect_t key;

        /* The cells are the paint's own (::lh_ui_keyboard_try_get_key_bounds). */
        if (lh_ui_keyboard_try_get_key_bounds(self, content, candidate, &key) &&
            lh_math_rect_contains_point(&key, point))
        {
            *index = candidate;
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

void
lh_ui_keyboard_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                     const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_keyboard_t *self = (const lh_ui_keyboard_t *)object;
    lh_math_rect_t content;

    if (!lh_ui_box_try_paint_object(painter, object, bounds, focused, &content))
    {
        return;
    }
    const lh_ui_style_t *key_style = lh_ui_keyboard_get_key_style(self);

    if (lh_null_eq(key_style))
    {
        return;
    }
    const lh_ui_keyboard_key_t *keys = lh_ui_keyboard_get_keys(self);
    const lh_u16_t font = lh_ui_style_resolve_font(key_style);

    for (lh_u8_t index = 0; index < lh_ui_keyboard_get_key_count(self); ++index)
    {
        lh_math_rect_t key;

        if (lh_ui_keyboard_key_get_value(&keys[index]) == 0 ||
            !lh_ui_keyboard_try_get_key_bounds(self, &content, index, &key))
        {
            continue;
        }
        const lh_ui_style_state_t state = lh_ui_object_get_style_state(
            object, focused && index == lh_ui_keyboard_get_selected_index(self));
        lh_math_rect_t label;
        lh_u32_t foreground;

        lh_ui_box_paint(painter, &key, key_style, state, lh_bool_false);
        lh_ui_box_get_content(&key, key_style, &label);
        lh_ui_style_get_colors(key_style, state, &foreground, lh_null);
        lh_ui_painter_draw_text(painter, &label, lh_ui_keyboard_key_get_label(&keys[index]),
                                lh_ui_keyboard_key_get_label_length(&keys[index]), font, foreground,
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
    lh_math_rect_t bounds;

    (void)target;
    (void)pointer_id;
    if (action == LH_UI_POINTER_CANCEL ||
        !lh_ui_scene_try_get_absolute_bounds(scene, handler, &bounds))
    {
        return lh_bool_true;
    }
    lh_math_rect_t content;

    lh_ui_keyboard_get_content(self, &bounds, &content);
    lh_math_point_t point;

    lh_math_point_init(&point, x, y);
    lh_u8_t index;

    if (!lh_ui_keyboard_try_find_key(self, &content, point, &index) ||
        !lh_ui_keyboard_try_set_selected_index(self, index))
    {
        return lh_bool_true;
    }
    if (action == LH_UI_POINTER_UP)
    {
        lh_ui_keyboard_activate(self);
    }
    return lh_bool_true;
}
