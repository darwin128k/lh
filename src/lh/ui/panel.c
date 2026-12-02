/** @file panel.c @brief Palette-based panel background and shadow. */

#include <lh/ui/code.h>

#include <lh/ui/panel.h>
#if defined(LH_UI_CODE_BANKED)
typedef struct lh_ui_panel_paint_call
{
    const lh_ui_object_t *object;
    lh_ui_painter_t *painter;
    const lh_ui_rect_t *bounds;
    lh_bool_t focused;
} lh_ui_panel_paint_call_t;

static lh_ui_panel_paint_call_t lh_ui_panel_paint_call;
static void
lh_ui_panel_paint_banked(void);
#endif

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_2_NOINLINE
static void
lh_ui_panel_paint_impl(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_ui_rect_t *bounds, lh_bool_t focused)
#else
void
lh_ui_panel_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                  const lh_ui_rect_t *bounds, lh_bool_t focused)
#endif
{
    const lh_ui_panel_t *self = (const lh_ui_panel_t *)object;
    lh_u16_t width = lh_ui_rect_get_width(bounds);
    lh_u16_t height = lh_ui_rect_get_height(bounds);
    lh_s16_t x = lh_ui_rect_get_x(bounds);
    lh_s16_t y = lh_ui_rect_get_y(bounds);
    lh_ui_rect_t face;
    const lh_ui_style_t *style = lh_ui_object_get_style(object);

    (void)focused;

    if ((self->shadow_color & 0xFFu) == 0 && style != lh_null)
    {
        lh_s8_t shadow_x, shadow_y;
        lh_u32_t shadow_color;
        lh_ui_style_get_shadow(style, &shadow_x, &shadow_y, &shadow_color);
        lh_ui_painter_draw_shadow(painter, bounds, shadow_x, shadow_y, shadow_color);
    }

    if ((self->shadow_color & 0xFFu) != 0 && (self->shadow_x != 0 || self->shadow_y != 0) &&
        width > self->shadow_x && height > self->shadow_y)
    {
        lh_s32_t shadow_x = (lh_s32_t)x + self->shadow_x;
        lh_s32_t shadow_y = (lh_s32_t)y + self->shadow_y;
        width -= self->shadow_x;
        height -= self->shadow_y;
        if (shadow_x <= 32767L && shadow_y <= 32767L)
        {
            lh_ui_rect_t shadow;
            lh_ui_rect_set(&shadow, (lh_s16_t)shadow_x, (lh_s16_t)shadow_y, width, height);
            lh_ui_painter_fill_rect(painter, &shadow, self->shadow_color);
        }
    }

    if (self->color_count != 0)
    {
        lh_ui_rect_set(&face, x, y, width, height);
        lh_ui_painter_fill_gradient(painter, &face, self->palette, self->color_count);
    }
}

#if defined(LH_UI_CODE_BANKED)
static void
lh_ui_panel_paint_banked(void)
{
    lh_ui_panel_paint_impl(lh_ui_panel_paint_call.object, lh_ui_panel_paint_call.painter,
                           lh_ui_panel_paint_call.bounds, lh_ui_panel_paint_call.focused);
}

void
lh_ui_panel_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                  const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    lh_ui_panel_paint_call.object = object;
    lh_ui_panel_paint_call.painter = painter;
    lh_ui_panel_paint_call.bounds = bounds;
    lh_ui_panel_paint_call.focused = focused;
    LH_UI_CALL_CODE_BANK(2, lh_ui_panel_paint_banked);
}
#endif

static const lh_ui_object_class_t lh_ui_panel_class = {lh_ui_panel_paint, lh_null, lh_null, lh_null,
                                                       lh_null,           lh_null, lh_null, lh_null,
                                                       lh_null,           lh_null};

void
lh_ui_panel_init(lh_ui_panel_t *self, const lh_ui_rect_t *bounds)
{
    lh_ui_object_init(&self->object, bounds);
    lh_ui_object_set_class(&self->object, &lh_ui_panel_class);
    lh_ui_object_set_style_shadow_enabled(&self->object, lh_bool_true);
    self->palette = lh_null;
    self->color_count = 0;
    self->shadow_x = 0;
    self->shadow_y = 0;
    self->shadow_color = 0;
}

lh_ui_object_t *
lh_ui_panel_get_object(lh_ui_panel_t *self)
{
    return &self->object;
}

void
lh_ui_panel_set_background(lh_ui_panel_t *self, const lh_u32_t *palette, lh_u8_t color_count)
{
    self->palette = palette;
    self->color_count = color_count;
    lh_ui_object_invalidate(&self->object);
}

void
lh_ui_panel_set_shadow(lh_ui_panel_t *self, lh_u8_t x, lh_u8_t y, lh_u32_t rgba)
{
    const lh_ui_style_t *style;
    lh_s8_t style_x = 0, style_y = 0;
    lh_u32_t style_color = 0;

    if (self->shadow_x == x && self->shadow_y == y && self->shadow_color == rgba)
    {
        return;
    }
    self->shadow_x = x;
    self->shadow_y = y;
    self->shadow_color = rgba;
    if ((rgba & 0xFFu) != 0)
    {
        lh_ui_object_set_paint_outsets(&self->object, 0, x, y, 0);
    }
    else
    {
        style = lh_ui_object_get_style(&self->object);
        if (style != lh_null)
        {
            lh_ui_style_get_shadow(style, &style_x, &style_y, &style_color);
        }
        if ((style_color & 0xFFu) == 0)
        {
            style_x = style_y = 0;
        }
        lh_ui_object_set_paint_outsets(
            &self->object, style_y < 0 ? (lh_u8_t)-style_y : 0, style_x > 0 ? (lh_u8_t)style_x : 0,
            style_y > 0 ? (lh_u8_t)style_y : 0, style_x < 0 ? (lh_u8_t)-style_x : 0);
    }
    lh_ui_object_invalidate(&self->object);
}
