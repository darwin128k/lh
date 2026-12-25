/**
 * @file tabs.c
 * @brief An OS-free tabbed container widget.
 */

#include <lh/ui/tabs.h>

#include <lh/core/assert/runtime.h>
#include <lh/ui/label.h>

const lh_math_rect_t *
lh_ui_tabs_get_rect(const lh_ui_tabs_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_tabs_set_rect(lh_ui_tabs_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

lh_usize_t
lh_ui_tabs_get_count(const lh_ui_tabs_t *self)
{
    lh_assert_runtime_ref(self);
    return self->count;
}

lh_sindex_t
lh_ui_tabs_get_active_tab(const lh_ui_tabs_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active_tab;
}

lh_void
lh_ui_tabs_set_active_tab(lh_ui_tabs_t *self, lh_sindex_t index)
{
    lh_assert_runtime_ref(self);
    const lh_usize_t count = lh_ui_tabs_get_count(self);
    if (count == 0U)
    {
        self->active_tab = -1;
        return;
    }
    const lh_sindex_t max_idx = lh_cast_static(lh_sindex_t, count - 1U);
    self->active_tab = lh_math_clamp(index, 0, max_idx);
}

lh_math_scalar_t
lh_ui_tabs_get_tab_height(const lh_ui_tabs_t *self)
{
    lh_assert_runtime_ref(self);
    return self->tab_height;
}

lh_void
lh_ui_tabs_set_tab_height(lh_ui_tabs_t *self, lh_math_scalar_t height)
{
    lh_assert_runtime_ref(self);
    self->tab_height = lh_math_max(1, height);
}

const lh_font_t *
lh_ui_tabs_get_font(const lh_ui_tabs_t *self)
{
    lh_assert_runtime_ref(self);
    return self->font;
}

lh_void
lh_ui_tabs_set_font(lh_ui_tabs_t *self, const lh_font_t *font)
{
    lh_assert_runtime_ref(self);
    self->font = font;
}

lh_bool_t
lh_ui_tabs_is_active(const lh_ui_tabs_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_tabs_set_active(lh_ui_tabs_t *self, lh_bool_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

lh_void
lh_ui_tabs_set_colors(lh_ui_tabs_t *self, lh_u32_t bar_color, lh_u32_t tab_color,
                      lh_u32_t active_tab_color, lh_u32_t indicator_color, lh_u32_t text_color)
{
    lh_assert_runtime_ref(self);
    self->bar_color = bar_color;
    self->tab_color = tab_color;
    self->active_tab_color = active_tab_color;
    self->indicator_color = indicator_color;
    self->text_color = text_color;
}

lh_void
lh_ui_tabs_set_on_change(lh_ui_tabs_t *self, lh_ui_tabs_change_fn_ptr fn, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->change_fn = fn;
    self->change_context = context;
}

lh_void
lh_ui_tabs_init(lh_ui_tabs_t *self, const lh_math_rect_t *rect, const lh_str_view_t *titles,
                lh_ui_widget_t *const *pages, lh_usize_t count, lh_math_scalar_t tab_height)
{
    lh_assert_runtime_ref(self);
    lh_ui_tabs_set_rect(self, rect);
    self->titles = titles;
    self->pages = pages;
    self->count = count;
    self->active_tab = (count > 0U) ? 0 : -1;
    self->hovered_tab = -1;
    lh_ui_tabs_set_tab_height(self, tab_height);
    lh_ui_tabs_set_font(self, lh_null);
    lh_ui_tabs_set_active(self, lh_bool_false);
    lh_ui_tabs_set_colors(self, 0x16202AFFU, 0x22303FFFU, 0x2E4257FFU, 0x4EA1FFFFU, 0xF0F4F8FFU);
    lh_ui_tabs_set_on_change(self, lh_null, lh_null);
}

lh_void
lh_ui_tabs_arrange(lh_ui_tabs_t *self, const lh_math_rect_t *rect)
{
    lh_ui_tabs_set_rect(self, rect);
    if (lh_ptr_is_null(self->pages))
    {
        return;
    }

    const lh_math_scalar_t tab_h =
        lh_math_min(lh_ui_tabs_get_tab_height(self), lh_math_rect_get_height(rect));
    const lh_math_scalar_t content_h = lh_math_max(0, lh_math_rect_get_height(rect) - tab_h);
    lh_math_rect_t content_rect;
    lh_math_rect_init(lh_addr_of(content_rect), lh_math_rect_get_x(rect),
                      lh_math_rect_get_y(rect) + tab_h, lh_math_rect_get_width(rect), content_h);

    const lh_usize_t count = lh_ui_tabs_get_count(self);
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        if (lh_null_ne(self->pages[i]))
        {
            lh_ui_widget_arrange(self->pages[i], lh_addr_of(content_rect));
        }
    }
}

lh_void
lh_ui_tabs_paint(const lh_ui_tabs_t *self, lh_draw_canvas_t *canvas)
{
    const lh_math_rect_t *rect = lh_ui_tabs_get_rect(self);
    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(rect);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    if (w <= 0 || h <= 0)
    {
        return;
    }

    const lh_math_scalar_t tab_h = lh_math_min(lh_ui_tabs_get_tab_height(self), h);
    lh_math_rect_t bar_rect;
    lh_math_rect_init(lh_addr_of(bar_rect), x, y, w, tab_h);
    lh_draw_canvas_fill_rect(canvas, lh_addr_of(bar_rect), self->bar_color);

    const lh_usize_t count = lh_ui_tabs_get_count(self);
    const lh_sindex_t active_tab = lh_ui_tabs_get_active_tab(self);
    if (count > 0U)
    {
        const lh_math_scalar_t base_w = w / lh_cast_static(lh_math_scalar_t, count);
        lh_math_scalar_t cur_x = x;
        for (lh_usize_t i = 0U; i < count; ++i)
        {
            const lh_math_scalar_t tab_w = (i + 1U == count) ? (x + w - cur_x) : base_w;
            const lh_bool_t is_selected = (lh_cast_static(lh_sindex_t, i) == active_tab);
            lh_math_rect_t tab_rect;
            lh_math_rect_init(lh_addr_of(tab_rect), cur_x, y, tab_w, tab_h);
            lh_draw_canvas_fill_rect(canvas, lh_addr_of(tab_rect),
                                     is_selected ? self->active_tab_color : self->tab_color);

            if (is_selected && tab_h >= 2)
            {
                lh_math_rect_t ind;
                lh_math_rect_init(lh_addr_of(ind), cur_x, y + tab_h - 2, tab_w, 2);
                lh_draw_canvas_fill_rect(canvas, lh_addr_of(ind), self->indicator_color);
            }

            if (lh_null_ne(self->font) && lh_null_ne(self->titles) && tab_w > 8)
            {
                lh_math_rect_t lbl_rect;
                lh_math_rect_init(lh_addr_of(lbl_rect), cur_x + 6, y + 4, tab_w - 12,
                                  lh_math_max(0, tab_h - 6));
                lh_ui_label_t lbl;
                lh_ui_label_init(lh_addr_of(lbl), lh_addr_of(lbl_rect), self->font, self->titles[i],
                                 self->text_color);
                lh_draw_canvas_clip(canvas, lh_addr_of(tab_rect));
                lh_ui_label_paint(lh_addr_of(lbl), canvas);
                lh_draw_canvas_unclip(canvas);
            }

            cur_x += tab_w;
        }
    }

    if (lh_ui_tabs_is_active(self))
    {
        lh_draw_canvas_border(canvas, lh_addr_of(bar_rect), 1U, self->indicator_color);
    }

    if (lh_null_ne(self->pages) && active_tab >= 0 &&
        lh_cast_static(lh_usize_t, active_tab) < count && lh_null_ne(self->pages[active_tab]))
    {
        lh_ui_widget_paint(self->pages[active_tab], canvas);
    }
}

lh_bool_t
lh_ui_tabs_try_handle(lh_ui_tabs_t *self, const lh_input_event_t *event)
{
    lh_assert_runtime_ref(event);
    const lh_input_kind_t kind = lh_input_event_get_kind(event);
    const lh_usize_t count = lh_ui_tabs_get_count(self);
    const lh_sindex_t active_tab = lh_ui_tabs_get_active_tab(self);

    if (kind == lh_input_kind_navigate && lh_ui_tabs_is_active(self) && count > 0U)
    {
        const lh_s32_t dx = lh_input_event_get_dx(event);
        if (dx != 0)
        {
            const lh_sindex_t prev = active_tab;
            lh_ui_tabs_set_active_tab(self, active_tab + ((dx > 0) ? 1 : -1));
            const lh_sindex_t next = lh_ui_tabs_get_active_tab(self);
            if (next != prev)
            {
                if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
                {
                    self->change_fn(self, lh_cast_static(lh_usize_t, next), self->change_context);
                }
                return lh_bool_true;
            }
        }
        return lh_bool_false;
    }

    if (kind == lh_input_kind_click && count > 0U)
    {
        const lh_math_rect_t *rect = lh_ui_tabs_get_rect(self);
        const lh_math_scalar_t tab_h =
            lh_math_min(lh_ui_tabs_get_tab_height(self), lh_math_rect_get_height(rect));
        lh_math_rect_t bar_rect;
        lh_math_rect_init(lh_addr_of(bar_rect), lh_math_rect_get_x(rect), lh_math_rect_get_y(rect),
                          lh_math_rect_get_width(rect), tab_h);

        lh_math_point_t pt;
        lh_math_point_init(lh_addr_of(pt), lh_input_coord_to_int(lh_input_event_get_x(event)),
                           lh_input_coord_to_int(lh_input_event_get_y(event)));
        if (lh_math_rect_contains_point(lh_addr_of(bar_rect), pt))
        {
            const lh_math_scalar_t rel_x =
                lh_math_point_get_x(lh_addr_of(pt)) - lh_math_rect_get_x(rect);
            const lh_math_scalar_t w = lh_math_rect_get_width(rect);
            const lh_math_scalar_t base_w =
                lh_math_max(1, w / lh_cast_static(lh_math_scalar_t, count));
            const lh_sindex_t idx = lh_math_min(lh_cast_static(lh_sindex_t, rel_x / base_w),
                                                lh_cast_static(lh_sindex_t, count - 1U));
            if (idx != active_tab)
            {
                lh_ui_tabs_set_active_tab(self, idx);
                if (lh_null_ne(lh_ptr_rcast(lh_void, self->change_fn)))
                {
                    self->change_fn(self, lh_cast_static(lh_usize_t, idx), self->change_context);
                }
                return lh_bool_true;
            }
            return lh_bool_false;
        }
    }

    if (lh_null_ne(self->pages) && active_tab >= 0 &&
        lh_cast_static(lh_usize_t, active_tab) < count && lh_null_ne(self->pages[active_tab]))
    {
        return lh_ui_widget_try_handle(self->pages[active_tab], event);
    }
    return lh_bool_false;
}

const lh_math_rect_t *
lh_ui_tabs_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_tabs_get_rect(lh_cast_static(const lh_ui_tabs_t *, instance));
}

lh_void
lh_ui_tabs_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_tabs_arrange(lh_cast_static(lh_ui_tabs_t *, instance), rect);
}

lh_void
lh_ui_tabs_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_tabs_paint(lh_cast_static(const lh_ui_tabs_t *, instance), canvas);
}

lh_bool_t
lh_ui_tabs_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    return lh_ui_tabs_try_handle(lh_cast_static(lh_ui_tabs_t *, instance), event);
}

lh_void
lh_ui_tabs_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_tabs_set_active(lh_cast_static(lh_ui_tabs_t *, instance), active);
}

static const lh_ui_widget_api_t lh_ui_tabs_widget_api = {
    lh_ui_tabs_widget_get_rect,   lh_null,
    lh_ui_tabs_widget_arrange,    lh_ui_tabs_widget_paint,
    lh_ui_tabs_widget_try_handle, lh_ui_tabs_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_tabs_get_widget_api(void)
{
    return lh_addr_of(lh_ui_tabs_widget_api);
}
