/**
 * @file spinbox.c
 * @brief An OS-free integer spinbox widget.
 */

#include <lh/ui/spinbox.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/str/format/sint.h>
#include <lh/ui/label.h>

const lh_math_rect_t *
lh_ui_spinbox_get_rect(const lh_ui_spinbox_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_spinbox_set_rect(lh_ui_spinbox_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_s32_t
lh_ui_spinbox_get_min(const lh_ui_spinbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->min_value;
}

lh_s32_t
lh_ui_spinbox_get_max(const lh_ui_spinbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->max_value;
}

lh_void
lh_ui_spinbox_set_range(lh_ui_spinbox_t *self, lh_s32_t min_value, lh_s32_t max_value)
{
    lh_assert_runtime_ref(self);
    self->min_value = min_value;
    self->max_value = lh_math_max(min_value, max_value);
    lh_ui_spinbox_set_value(self, lh_ui_spinbox_get_value(self));
}

lh_s32_t
lh_ui_spinbox_get_value(const lh_ui_spinbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->value;
}

lh_void
lh_ui_spinbox_set_value(lh_ui_spinbox_t *self, lh_s32_t value)
{
    lh_assert_runtime_ref(self);
    self->value = lh_math_clamp(value, lh_ui_spinbox_get_min(self), lh_ui_spinbox_get_max(self));
}

lh_s32_t
lh_ui_spinbox_get_step(const lh_ui_spinbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->step;
}

lh_void
lh_ui_spinbox_set_step(lh_ui_spinbox_t *self, lh_s32_t step)
{
    lh_assert_runtime_ref(self);
    self->step = lh_math_max(1, step);
}

lh_bool_t
lh_ui_spinbox_is_active(const lh_ui_spinbox_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_spinbox_set_active(lh_ui_spinbox_t *self, lh_bool_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

lh_void
lh_ui_spinbox_set_colors(lh_ui_spinbox_t *self, lh_u32_t bg_color, lh_u32_t btn_color,
                         lh_u32_t border_color, lh_u32_t text_color, lh_u32_t focus_color)
{
    lh_assert_runtime_ref(self);
    self->bg_color = bg_color;
    self->btn_color = btn_color;
    self->border_color = border_color;
    self->text_color = text_color;
    self->focus_color = focus_color;
}

lh_void
lh_ui_spinbox_set_on_change(lh_ui_spinbox_t *self, lh_ui_spinbox_change_fn_ptr fn, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->change_fn = fn;
    self->change_context = context;
}

lh_void
lh_ui_spinbox_init(lh_ui_spinbox_t *self, const lh_math_rect_t *rect, lh_s32_t min_value,
                   lh_s32_t max_value, lh_s32_t value, const lh_font_t *font)
{
    lh_assert_runtime_ref(self);
    lh_ui_spinbox_set_rect(self, rect);
    self->value = value;
    lh_ui_spinbox_set_range(self, min_value, max_value);
    lh_ui_spinbox_set_step(self, 1);
    self->font = font;
    lh_ui_spinbox_set_active(self, lh_bool_false);
    lh_ui_spinbox_set_colors(self, 0x16202AFFU, 0x2E4257FFU, 0x4A5B6DFFU, 0xF0F4F8FFU, 0x7AB8FFFFU);
    lh_ui_spinbox_set_on_change(self, lh_null, lh_null);
}

lh_void
lh_ui_spinbox_paint(const lh_ui_spinbox_t *self, lh_draw_canvas_t *canvas)
{
    const lh_math_rect_t *rect = lh_ui_spinbox_get_rect(self);
    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(rect);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    if (w <= 0 || h <= 0)
    {
        return;
    }

    lh_draw_canvas_fill_rect(canvas, rect, self->bg_color);

    const lh_math_scalar_t btn_w = lh_math_max(1, lh_math_min(h, w / 3));
    lh_math_rect_t minus_r;
    lh_math_rect_t plus_r;
    lh_math_rect_init(lh_addr_of(minus_r), x, y, btn_w, h);
    lh_math_rect_init(lh_addr_of(plus_r), x + w - btn_w, y, btn_w, h);
    lh_draw_canvas_fill_rect(canvas, lh_addr_of(minus_r), self->btn_color);
    lh_draw_canvas_fill_rect(canvas, lh_addr_of(plus_r), self->btn_color);

    const lh_math_scalar_t bar_len = lh_math_max(2, btn_w / 2);
    const lh_math_scalar_t bar_t = lh_math_max(1, lh_math_min(2, h / 6));
    const lh_math_scalar_t cy = y + (h - bar_t) / 2;

    lh_math_rect_t glyph_bar;
    lh_math_rect_init(lh_addr_of(glyph_bar), x + (btn_w - bar_len) / 2, cy, bar_len, bar_t);
    lh_draw_canvas_fill_rect(canvas, lh_addr_of(glyph_bar), self->text_color);

    const lh_math_scalar_t px = x + w - btn_w;
    lh_math_rect_init(lh_addr_of(glyph_bar), px + (btn_w - bar_len) / 2, cy, bar_len, bar_t);
    lh_draw_canvas_fill_rect(canvas, lh_addr_of(glyph_bar), self->text_color);
    lh_math_rect_init(lh_addr_of(glyph_bar), px + (btn_w - bar_t) / 2, y + (h - bar_len) / 2, bar_t,
                      bar_len);
    lh_draw_canvas_fill_rect(canvas, lh_addr_of(glyph_bar), self->text_color);

    const lh_math_scalar_t mid_w = w - 2 * btn_w;
    if (lh_null_ne(self->font) && mid_w > 4)
    {
        lh_char_t buf[16];
        const lh_usize_t len =
            lh_str_ptr_format_sint(lh_ui_spinbox_get_value(self), buf, sizeof(buf));
        if (len > 0U)
        {
            lh_str_view_t text;
            lh_str_view_init_by_size(lh_addr_of(text), buf, len);
            lh_math_rect_t mid_r;
            lh_math_rect_init(lh_addr_of(mid_r), x + btn_w + 4, y + 2, mid_w - 8,
                              lh_math_max(0, h - 4));
            lh_ui_label_t lbl;
            lh_ui_label_init(lh_addr_of(lbl), lh_addr_of(mid_r), self->font, text,
                             self->text_color);
            lh_ui_label_set_align(lh_addr_of(lbl), lh_ui_align_center, lh_ui_align_center);
            lh_draw_canvas_clip(canvas, lh_addr_of(mid_r));
            lh_ui_label_paint(lh_addr_of(lbl), canvas);
            lh_draw_canvas_unclip(canvas);
        }
    }

    lh_draw_canvas_border(canvas, rect, lh_ui_spinbox_is_active(self) ? 2U : 1U,
                          lh_ui_spinbox_is_active(self) ? self->focus_color : self->border_color);
}

lh_bool_t
lh_ui_spinbox_try_handle(lh_ui_spinbox_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(event);
    const lh_input_kind_t kind = lh_input_event_get_kind(event);
    const lh_s32_t prev = lh_ui_spinbox_get_value(self);
    const lh_s32_t step = lh_ui_spinbox_get_step(self);
    lh_s32_t delta = 0;

    if (kind == lh_input_kind_navigate && lh_ui_spinbox_is_active(self))
    {
        const lh_s32_t dx = lh_input_event_get_dx(event);
        const lh_s32_t dy = lh_input_event_get_dy(event);
        const lh_s32_t dir = (dx != 0) ? dx : -dy;
        if (dir > 0)
        {
            delta = step;
        }
        else if (dir < 0)
        {
            delta = -step;
        }
    }
    else if (kind == lh_input_kind_click)
    {
        const lh_math_rect_t *rect = lh_ui_spinbox_get_rect(self);
        lh_math_point_t pt;
        lh_math_point_init(lh_addr_of(pt), lh_input_coord_to_int(lh_input_event_get_x(event)),
                           lh_input_coord_to_int(lh_input_event_get_y(event)));
        if (!lh_math_rect_contains_point(rect, pt))
        {
            return lh_bool_false;
        }

        const lh_math_scalar_t x = lh_math_rect_get_x(rect);
        const lh_math_scalar_t w = lh_math_rect_get_width(rect);
        const lh_math_scalar_t h = lh_math_rect_get_height(rect);
        const lh_math_scalar_t btn_w = lh_math_max(1, lh_math_min(h, w / 3));
        const lh_math_scalar_t px = lh_math_point_get_x(lh_addr_of(pt));

        if (px < x + btn_w)
        {
            delta = -step;
        }
        else if (px >= x + w - btn_w)
        {
            delta = step;
        }
    }

    if (delta == 0)
    {
        return lh_bool_false;
    }

    lh_ui_spinbox_set_value(self, prev + delta);
    const lh_s32_t next = lh_ui_spinbox_get_value(self);
    if (next == prev)
    {
        return lh_bool_false;
    }

    if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
    {
        self->change_fn(self, next, self->change_context);
    }
    return lh_bool_true;
}

const lh_math_rect_t *
lh_ui_spinbox_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_spinbox_get_rect(lh_cast_static(const lh_ui_spinbox_t *, instance));
}

lh_void
lh_ui_spinbox_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_spinbox_set_rect(lh_cast_static(lh_ui_spinbox_t *, instance), rect);
}

lh_void
lh_ui_spinbox_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_spinbox_paint(lh_cast_static(const lh_ui_spinbox_t *, instance), canvas);
}

lh_bool_t
lh_ui_spinbox_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_spinbox_try_handle(lh_cast_static(lh_ui_spinbox_t *, instance), event);
}

lh_void
lh_ui_spinbox_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_spinbox_set_active(lh_cast_static(lh_ui_spinbox_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_spinbox_widget_api = {
    lh_ui_spinbox_widget_get_rect,   lh_null,
    lh_ui_spinbox_widget_arrange,    lh_ui_spinbox_widget_paint,
    lh_ui_spinbox_widget_try_handle, lh_ui_spinbox_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_spinbox_get_widget_api(void)
{
    return lh_addr_of(lh_ui_spinbox_widget_api);
}
