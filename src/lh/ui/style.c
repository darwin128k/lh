/** @file style.c @brief Accessors, inheritance, and setup for shared UI styles. */

#include <lh/ui/style.h>

#define LH_UI_STYLE_OVERRIDE_COLOR(state) ((lh_u8_t)(1u << (state)))
#define LH_UI_STYLE_OVERRIDE_TEXT ((lh_u8_t)1u)
#define LH_UI_STYLE_OVERRIDE_PADDING ((lh_u8_t)2u)
#define LH_UI_STYLE_OVERRIDE_SHADOW ((lh_u8_t)4u)
#define LH_UI_STYLE_OVERRIDE_BORDER ((lh_u8_t)8u)
#define LH_UI_STYLE_OVERRIDE_OPACITY ((lh_u8_t)16u)

static lh_u16_t lh_ui_style_revision_clock = 1;

void
lh_ui_style_touch(lh_ui_style_t *self)
{
    ++lh_ui_style_revision_clock;
    if (lh_ui_style_revision_clock == 0)
    {
        ++lh_ui_style_revision_clock;
    }
    self->revision = lh_ui_style_revision_clock;
}

static const lh_ui_style_t *
lh_ui_style_find_override(const lh_ui_style_t *self, lh_u8_t override)
{
    while (self != lh_null)
    {
        if (self->parent == lh_null || (self->overrides & override) != 0)
        {
            return self;
        }
        self = self->parent;
    }
    return self;
}

static const lh_ui_style_t *
lh_ui_style_find_color_override(const lh_ui_style_t *self, lh_u8_t color_override)
{
    while (self != lh_null)
    {
        if (self->parent == lh_null || (self->color_overrides & color_override) != 0)
        {
            return self;
        }
        self = self->parent;
    }
    return self;
}

const lh_ui_style_t *
lh_ui_style_get_parent(const lh_ui_style_t *self)
{
    return self->parent;
}

lh_u32_t
lh_ui_style_get_foreground(const lh_ui_style_t *self, lh_ui_style_state_t state)
{
    lh_u32_t foreground;
    lh_ui_style_get_colors(self, state, &foreground, lh_null);
    return foreground;
}

lh_u32_t
lh_ui_style_get_background(const lh_ui_style_t *self, lh_ui_style_state_t state)
{
    lh_u32_t background;
    lh_ui_style_get_colors(self, state, lh_null, &background);
    return background;
}

void
lh_ui_style_get_colors(const lh_ui_style_t *self, lh_ui_style_state_t state, lh_u32_t *foreground,
                       lh_u32_t *background)
{
    lh_u8_t index = (lh_u8_t)state;
    const lh_ui_style_t *source;

    if (index >= LH_UI_STYLE_STATE_COUNT)
    {
        index = LH_UI_STYLE_STATE_NORMAL;
    }
    source = lh_ui_style_find_color_override(self, LH_UI_STYLE_OVERRIDE_COLOR(index));
    if (foreground != lh_null)
    {
        *foreground = source->foreground[index];
    }
    if (background != lh_null)
    {
        *background = source->background[index];
    }
}

lh_u16_t
lh_ui_style_get_font(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_override(self, LH_UI_STYLE_OVERRIDE_TEXT);
    return source->font;
}

lh_ui_text_align_t
lh_ui_style_get_align(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_override(self, LH_UI_STYLE_OVERRIDE_TEXT);
    return source->align;
}

static const lh_ui_style_t *
lh_ui_style_find_padding(const lh_ui_style_t *self)
{
    return lh_ui_style_find_override(self, LH_UI_STYLE_OVERRIDE_PADDING);
}

lh_u8_t
lh_ui_style_get_padding_top(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_padding(self);
    return source->padding_top;
}

lh_u8_t
lh_ui_style_get_padding_right(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_padding(self);
    return source->padding_right;
}

lh_u8_t
lh_ui_style_get_padding_bottom(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_padding(self);
    return source->padding_bottom;
}

lh_u8_t
lh_ui_style_get_padding_left(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_padding(self);
    return source->padding_left;
}

lh_u8_t
lh_ui_style_get_opacity(const lh_ui_style_t *self)
{
    return self->opacity;
}

void
lh_ui_style_get_padding(const lh_ui_style_t *self, lh_u8_t *top, lh_u8_t *right, lh_u8_t *bottom,
                        lh_u8_t *left)
{
    const lh_ui_style_t *source = lh_ui_style_find_padding(self);
    if (top != lh_null)
    {
        *top = source->padding_top;
    }
    if (right != lh_null)
    {
        *right = source->padding_right;
    }
    if (bottom != lh_null)
    {
        *bottom = source->padding_bottom;
    }
    if (left != lh_null)
    {
        *left = source->padding_left;
    }
}

void
lh_ui_style_get_shadow(const lh_ui_style_t *self, lh_s8_t *x, lh_s8_t *y, lh_u32_t *rgba)
{
    const lh_ui_style_t *source = lh_ui_style_find_override(self, LH_UI_STYLE_OVERRIDE_SHADOW);
    if (x != lh_null)
    {
        *x = source->shadow_x;
    }
    if (y != lh_null)
    {
        *y = source->shadow_y;
    }
    if (rgba != lh_null)
    {
        *rgba = source->shadow_color;
    }
}

void
lh_ui_style_get_border(const lh_ui_style_t *self, lh_u8_t *width, lh_u32_t *rgba)
{
    const lh_ui_style_t *source = lh_ui_style_find_override(self, LH_UI_STYLE_OVERRIDE_BORDER);
    if (width != lh_null)
    {
        *width = source->border_width;
    }
    if (rgba != lh_null)
    {
        *rgba = source->border_color;
    }
}

lh_u16_t
lh_ui_style_get_revision(const lh_ui_style_t *self)
{
    lh_u16_t revision = self->revision;
    lh_u16_t distance;

    for (self = self->parent; self != lh_null; self = self->parent)
    {
        distance = (lh_u16_t)(self->revision - revision);
        if (distance != 0 && distance < 0x8000u)
        {
            revision = self->revision;
        }
    }
    return revision;
}

void
lh_ui_style_init(lh_ui_style_t *self)
{
    for (lh_u8_t i = 0; i < LH_UI_STYLE_STATE_COUNT; ++i)
    {
        self->foreground[i] = 0xFFFFFFFFu;
        self->background[i] = 0x00000000u;
    }
    self->font = 0;
    self->align = LH_UI_TEXT_ALIGN_LEFT;
    self->padding_top = 0;
    self->padding_right = 0;
    self->padding_bottom = 0;
    self->padding_left = 0;
    self->shadow_x = 0;
    self->shadow_y = 0;
    self->shadow_color = 0;
    self->border_width = 0;
    self->border_color = 0;
    self->opacity = 255;
    self->revision = lh_ui_style_revision_clock;
    self->parent = lh_null;
    self->color_overrides = 0;
    self->overrides = 0;
}

void
lh_ui_style_reset(lh_ui_style_t *self)
{
    lh_ui_style_t *parent;
    if (self->color_overrides == 0 && self->overrides == 0 && self->opacity == 255)
    {
        return;
    }
    parent = self->parent;
    lh_ui_style_init(self);
    self->parent = parent;
    lh_ui_style_touch(self);
}

void
lh_ui_style_set_border(lh_ui_style_t *self, lh_u8_t width, lh_u32_t rgba)
{
    if ((self->overrides & LH_UI_STYLE_OVERRIDE_BORDER) != 0 && self->border_width == width &&
        self->border_color == rgba)
    {
        return;
    }
    self->border_width = width;
    self->border_color = rgba;
    self->overrides |= LH_UI_STYLE_OVERRIDE_BORDER;
    lh_ui_style_touch(self);
}

void
lh_ui_style_set_opacity(lh_ui_style_t *self, lh_u8_t opacity)
{
    if ((self->overrides & LH_UI_STYLE_OVERRIDE_OPACITY) != 0 && self->opacity == opacity)
    {
        return;
    }
    self->opacity = opacity;
    self->overrides |= LH_UI_STYLE_OVERRIDE_OPACITY;
    lh_ui_style_touch(self);
}

lh_bool_t
lh_ui_style_try_set_parent(lh_ui_style_t *self, lh_ui_style_t *parent)
{
    lh_ui_style_t *ancestor;

    for (ancestor = parent; ancestor != lh_null; ancestor = ancestor->parent)
    {
        if (ancestor == self)
        {
            return lh_bool_false;
        }
    }
    if (self->parent == parent)
    {
        return lh_bool_true;
    }
    self->parent = parent;
    lh_ui_style_touch(self);
    return lh_bool_true;
}

void
lh_ui_style_set_colors(lh_ui_style_t *self, lh_ui_style_state_t state, lh_u32_t foreground,
                       lh_u32_t background)
{
    lh_u8_t index = (lh_u8_t)state;
    lh_u8_t override;

    if (index >= LH_UI_STYLE_STATE_COUNT)
    {
        return;
    }
    override = LH_UI_STYLE_OVERRIDE_COLOR(index);
    if ((self->color_overrides & override) != 0 && self->foreground[index] == foreground &&
        self->background[index] == background)
    {
        return;
    }
    self->foreground[index] = foreground;
    self->background[index] = background;
    self->color_overrides |= override;
    lh_ui_style_touch(self);
}

void
lh_ui_style_set_text(lh_ui_style_t *self, lh_u16_t font, lh_ui_text_align_t align)
{
    if ((self->overrides & LH_UI_STYLE_OVERRIDE_TEXT) != 0 && self->font == font &&
        self->align == align)
    {
        return;
    }
    self->font = font;
    self->align = align;
    self->overrides |= LH_UI_STYLE_OVERRIDE_TEXT;
    lh_ui_style_touch(self);
}

void
lh_ui_style_set_padding(lh_ui_style_t *self, lh_u8_t top, lh_u8_t right, lh_u8_t bottom,
                        lh_u8_t left)
{
    if ((self->overrides & LH_UI_STYLE_OVERRIDE_PADDING) != 0 && self->padding_top == top &&
        self->padding_right == right && self->padding_bottom == bottom &&
        self->padding_left == left)
    {
        return;
    }
    self->padding_top = top;
    self->padding_right = right;
    self->padding_bottom = bottom;
    self->padding_left = left;
    self->overrides |= LH_UI_STYLE_OVERRIDE_PADDING;
    lh_ui_style_touch(self);
}

void
lh_ui_style_set_shadow(lh_ui_style_t *self, lh_s8_t x, lh_s8_t y, lh_u32_t rgba)
{
    if ((self->overrides & LH_UI_STYLE_OVERRIDE_SHADOW) != 0 && self->shadow_x == x &&
        self->shadow_y == y && self->shadow_color == rgba)
    {
        return;
    }
    self->shadow_x = x;
    self->shadow_y = y;
    self->shadow_color = rgba;
    self->overrides |= LH_UI_STYLE_OVERRIDE_SHADOW;
    lh_ui_style_touch(self);
}
