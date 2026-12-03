/** @file style.c @brief Accessors, inheritance, and setup for shared UI styles. */

#include <lh/ui/style.h>

#define LH_UI_STYLE_OVERRIDE_COLOR(state) ((lh_u8_t)(1u << (state)))
#define LH_UI_STYLE_OVERRIDE_TEXT ((lh_u8_t)1u)
#define LH_UI_STYLE_OVERRIDE_PADDING ((lh_u8_t)2u)
#define LH_UI_STYLE_OVERRIDE_SHADOW ((lh_u8_t)4u)
#define LH_UI_STYLE_OVERRIDE_BORDER ((lh_u8_t)8u)
#define LH_UI_STYLE_OVERRIDE_OPACITY ((lh_u8_t)16u)

static lh_u16_t lh_ui_style_revision_clock = 1;

const lh_ui_style_t *
lh_ui_style_get_parent(const lh_ui_style_t *self)
{
    return self->parent;
}

lh_ui_style_t *
lh_ui_style_get_parent_mut(lh_ui_style_t *self)
{
    return self->parent;
}

lh_u8_t
lh_ui_style_get_opacity(const lh_ui_style_t *self)
{
    return self->opacity;
}

lh_u32_t *
lh_ui_style_get_foreground_mut(lh_ui_style_t *self)
{
    return self->foreground;
}

lh_u32_t *
lh_ui_style_get_background_mut(lh_ui_style_t *self)
{
    return self->background;
}

void
lh_ui_style_set_font(lh_ui_style_t *self, lh_u16_t font)
{
    self->font = font;
}

void
lh_ui_style_set_align(lh_ui_style_t *self, lh_ui_text_align_t align)
{
    self->align = align;
}

void
lh_ui_style_set_padding_top(lh_ui_style_t *self, lh_u8_t padding_top)
{
    self->padding_top = padding_top;
}

void
lh_ui_style_set_padding_right(lh_ui_style_t *self, lh_u8_t padding_right)
{
    self->padding_right = padding_right;
}

void
lh_ui_style_set_padding_bottom(lh_ui_style_t *self, lh_u8_t padding_bottom)
{
    self->padding_bottom = padding_bottom;
}

void
lh_ui_style_set_padding_left(lh_ui_style_t *self, lh_u8_t padding_left)
{
    self->padding_left = padding_left;
}

lh_s8_t
lh_ui_style_get_shadow_x(const lh_ui_style_t *self)
{
    return self->shadow_x;
}

void
lh_ui_style_set_shadow_x(lh_ui_style_t *self, lh_s8_t shadow_x)
{
    self->shadow_x = shadow_x;
}

lh_s8_t
lh_ui_style_get_shadow_y(const lh_ui_style_t *self)
{
    return self->shadow_y;
}

void
lh_ui_style_set_shadow_y(lh_ui_style_t *self, lh_s8_t shadow_y)
{
    self->shadow_y = shadow_y;
}

lh_u32_t
lh_ui_style_get_shadow_color(const lh_ui_style_t *self)
{
    return self->shadow_color;
}

void
lh_ui_style_set_shadow_color(lh_ui_style_t *self, lh_u32_t shadow_color)
{
    self->shadow_color = shadow_color;
}

lh_u8_t
lh_ui_style_get_border_width(const lh_ui_style_t *self)
{
    return self->border_width;
}

void
lh_ui_style_set_border_width(lh_ui_style_t *self, lh_u8_t border_width)
{
    self->border_width = border_width;
}

lh_u32_t
lh_ui_style_get_border_color(const lh_ui_style_t *self)
{
    return self->border_color;
}

void
lh_ui_style_set_border_color(lh_ui_style_t *self, lh_u32_t border_color)
{
    self->border_color = border_color;
}

void
lh_ui_style_set_revision(lh_ui_style_t *self, lh_u16_t revision)
{
    self->revision = revision;
}

void
lh_ui_style_set_parent(lh_ui_style_t *self, lh_ui_style_t *parent)
{
    self->parent = parent;
}

lh_u8_t
lh_ui_style_get_color_overrides(const lh_ui_style_t *self)
{
    return self->color_overrides;
}

void
lh_ui_style_set_color_overrides(lh_ui_style_t *self, lh_u8_t color_overrides)
{
    self->color_overrides = color_overrides;
}

lh_u8_t
lh_ui_style_get_overrides(const lh_ui_style_t *self)
{
    return self->overrides;
}

void
lh_ui_style_set_overrides(lh_ui_style_t *self, lh_u8_t overrides)
{
    self->overrides = overrides;
}

const lh_u32_t *
lh_ui_style_get_foreground(const lh_ui_style_t *self)
{
    return self->foreground;
}

const lh_u32_t *
lh_ui_style_get_background(const lh_ui_style_t *self)
{
    return self->background;
}

lh_u16_t
lh_ui_style_get_font(const lh_ui_style_t *self)
{
    return self->font;
}

lh_ui_text_align_t
lh_ui_style_get_align(const lh_ui_style_t *self)
{
    return self->align;
}

lh_u8_t
lh_ui_style_get_padding_top(const lh_ui_style_t *self)
{
    return self->padding_top;
}

lh_u8_t
lh_ui_style_get_padding_right(const lh_ui_style_t *self)
{
    return self->padding_right;
}

lh_u8_t
lh_ui_style_get_padding_bottom(const lh_ui_style_t *self)
{
    return self->padding_bottom;
}

lh_u8_t
lh_ui_style_get_padding_left(const lh_ui_style_t *self)
{
    return self->padding_left;
}

void
lh_ui_style_set_opacity(lh_ui_style_t *self, lh_u8_t opacity)
{
    self->opacity = opacity;
}

lh_u16_t
lh_ui_style_get_revision(const lh_ui_style_t *self)
{
    return self->revision;
}

void
lh_ui_style_touch(lh_ui_style_t *self)
{
    ++lh_ui_style_revision_clock;
    if (lh_ui_style_revision_clock == 0)
    {
        ++lh_ui_style_revision_clock;
    }
    lh_ui_style_set_revision(self, lh_ui_style_revision_clock);
}

static const lh_ui_style_t *
lh_ui_style_find_override(const lh_ui_style_t *self, lh_u8_t override)
{
    while (self != lh_null)
    {
        if (lh_ui_style_get_parent(self) == lh_null ||
            (lh_ui_style_get_overrides(self) & override) != 0)
        {
            return self;
        }
        self = lh_ui_style_get_parent(self);
    }
    return self;
}

static const lh_ui_style_t *
lh_ui_style_find_color_override(const lh_ui_style_t *self, lh_u8_t color_override)
{
    while (self != lh_null)
    {
        if (lh_ui_style_get_parent(self) == lh_null ||
            (lh_ui_style_get_color_overrides(self) & color_override) != 0)
        {
            return self;
        }
        self = lh_ui_style_get_parent(self);
    }
    return self;
}

lh_u16_t
lh_ui_style_resolve_revision(const lh_ui_style_t *self)
{
    lh_u16_t revision = lh_ui_style_get_revision(self);
    lh_u16_t distance;

    for (self = lh_ui_style_get_parent(self); self != lh_null; self = lh_ui_style_get_parent(self))
    {
        distance = (lh_u16_t)(lh_ui_style_get_revision(self) - revision);
        if (distance != 0 && distance < 0x8000u)
        {
            revision = lh_ui_style_get_revision(self);
        }
    }
    return revision;
}

void
lh_ui_style_init(lh_ui_style_t *self)
{
    for (lh_u8_t i = 0; i < LH_UI_STYLE_STATE_COUNT; ++i)
    {
        lh_ui_style_get_foreground_mut(self)[i] = 0xFFFFFFFFu;
        lh_ui_style_get_background_mut(self)[i] = 0x00000000u;
    }
    lh_ui_style_set_font(self, 0);
    lh_ui_style_set_align(self, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_style_set_padding_top(self, 0);
    lh_ui_style_set_padding_right(self, 0);
    lh_ui_style_set_padding_bottom(self, 0);
    lh_ui_style_set_padding_left(self, 0);
    lh_ui_style_set_shadow_x(self, 0);
    lh_ui_style_set_shadow_y(self, 0);
    lh_ui_style_set_shadow_color(self, 0);
    lh_ui_style_set_border_width(self, 0);
    lh_ui_style_set_border_color(self, 0);
    lh_ui_style_set_opacity(self, 255);
    lh_ui_style_set_revision(self, lh_ui_style_revision_clock);
    lh_ui_style_set_parent(self, lh_null);
    lh_ui_style_set_color_overrides(self, 0);
    lh_ui_style_set_overrides(self, 0);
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
    /* A state no style of the chain gives colours to looks as the normal state does,
       as a CSS :hover with no rule of its own: a pressed or hovered widget does not
       turn transparent. */
    if (index != LH_UI_STYLE_STATE_NORMAL &&
        (lh_ui_style_get_color_overrides(source) & LH_UI_STYLE_OVERRIDE_COLOR(index)) == 0)
    {
        index = LH_UI_STYLE_STATE_NORMAL;
        source = lh_ui_style_find_color_override(self, LH_UI_STYLE_OVERRIDE_COLOR(index));
    }
    if (foreground != lh_null)
    {
        *foreground = lh_ui_style_get_foreground(source)[index];
    }
    if (background != lh_null)
    {
        *background = lh_ui_style_get_background(source)[index];
    }
}

lh_u16_t
lh_ui_style_resolve_font(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_override(self, LH_UI_STYLE_OVERRIDE_TEXT);
    return lh_ui_style_get_font(source);
}

lh_ui_text_align_t
lh_ui_style_resolve_align(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_override(self, LH_UI_STYLE_OVERRIDE_TEXT);
    return lh_ui_style_get_align(source);
}

static const lh_ui_style_t *
lh_ui_style_find_padding(const lh_ui_style_t *self)
{
    return lh_ui_style_find_override(self, LH_UI_STYLE_OVERRIDE_PADDING);
}

void
lh_ui_style_get_shadow(const lh_ui_style_t *self, lh_s8_t *x, lh_s8_t *y, lh_u32_t *rgba)
{
    const lh_ui_style_t *source = lh_ui_style_find_override(self, LH_UI_STYLE_OVERRIDE_SHADOW);
    if (x != lh_null)
    {
        *x = lh_ui_style_get_shadow_x(source);
    }
    if (y != lh_null)
    {
        *y = lh_ui_style_get_shadow_y(source);
    }
    if (rgba != lh_null)
    {
        *rgba = lh_ui_style_get_shadow_color(source);
    }
}

void
lh_ui_style_get_border(const lh_ui_style_t *self, lh_u8_t *width, lh_u32_t *rgba)
{
    const lh_ui_style_t *source = lh_ui_style_find_override(self, LH_UI_STYLE_OVERRIDE_BORDER);
    if (width != lh_null)
    {
        *width = lh_ui_style_get_border_width(source);
    }
    if (rgba != lh_null)
    {
        *rgba = lh_ui_style_get_border_color(source);
    }
}

void
lh_ui_style_reset(lh_ui_style_t *self)
{
    lh_ui_style_t *parent;
    if (lh_ui_style_get_color_overrides(self) == 0 && lh_ui_style_get_overrides(self) == 0 &&
        lh_ui_style_get_opacity(self) == 255)
    {
        return;
    }
    parent = lh_ui_style_get_parent_mut(self);
    lh_ui_style_init(self);
    lh_ui_style_set_parent(self, parent);
    lh_ui_style_touch(self);
}

void
lh_ui_style_set_border(lh_ui_style_t *self, lh_u8_t width, lh_u32_t rgba)
{
    if ((lh_ui_style_get_overrides(self) & LH_UI_STYLE_OVERRIDE_BORDER) != 0 &&
        lh_ui_style_get_border_width(self) == width && lh_ui_style_get_border_color(self) == rgba)
    {
        return;
    }
    lh_ui_style_set_border_width(self, width);
    lh_ui_style_set_border_color(self, rgba);
    lh_ui_style_set_overrides(self,
                              lh_ui_style_get_overrides(self) | (LH_UI_STYLE_OVERRIDE_BORDER));
    lh_ui_style_touch(self);
}

void
lh_ui_style_change_opacity(lh_ui_style_t *self, lh_u8_t opacity)
{
    if ((lh_ui_style_get_overrides(self) & LH_UI_STYLE_OVERRIDE_OPACITY) != 0 &&
        lh_ui_style_get_opacity(self) == opacity)
    {
        return;
    }
    lh_ui_style_set_opacity(self, opacity);
    lh_ui_style_set_overrides(self,
                              lh_ui_style_get_overrides(self) | (LH_UI_STYLE_OVERRIDE_OPACITY));
    lh_ui_style_touch(self);
}

lh_bool_t
lh_ui_style_try_set_parent(lh_ui_style_t *self, lh_ui_style_t *parent)
{
    lh_ui_style_t *ancestor;

    for (ancestor = parent; ancestor != lh_null; ancestor = lh_ui_style_get_parent_mut(ancestor))
    {
        if (ancestor == self)
        {
            return lh_bool_false;
        }
    }
    if (lh_ui_style_get_parent(self) == parent)
    {
        return lh_bool_true;
    }
    lh_ui_style_set_parent(self, parent);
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
    if ((lh_ui_style_get_color_overrides(self) & override) != 0 &&
        lh_ui_style_get_foreground(self)[index] == foreground &&
        lh_ui_style_get_background(self)[index] == background)
    {
        return;
    }
    lh_ui_style_get_foreground_mut(self)[index] = foreground;
    lh_ui_style_get_background_mut(self)[index] = background;
    lh_ui_style_set_color_overrides(self, lh_ui_style_get_color_overrides(self) | (override));
    lh_ui_style_touch(self);
}

void
lh_ui_style_set_text(lh_ui_style_t *self, lh_u16_t font, lh_ui_text_align_t align)
{
    if ((lh_ui_style_get_overrides(self) & LH_UI_STYLE_OVERRIDE_TEXT) != 0 &&
        lh_ui_style_get_font(self) == font && lh_ui_style_get_align(self) == align)
    {
        return;
    }
    lh_ui_style_set_font(self, font);
    lh_ui_style_set_align(self, align);
    lh_ui_style_set_overrides(self, lh_ui_style_get_overrides(self) | (LH_UI_STYLE_OVERRIDE_TEXT));
    lh_ui_style_touch(self);
}

void
lh_ui_style_set_padding(lh_ui_style_t *self, lh_u8_t top, lh_u8_t right, lh_u8_t bottom,
                        lh_u8_t left)
{
    if ((lh_ui_style_get_overrides(self) & LH_UI_STYLE_OVERRIDE_PADDING) != 0 &&
        lh_ui_style_get_padding_top(self) == top && lh_ui_style_get_padding_right(self) == right &&
        lh_ui_style_get_padding_bottom(self) == bottom &&
        lh_ui_style_get_padding_left(self) == left)
    {
        return;
    }
    lh_ui_style_set_padding_top(self, top);
    lh_ui_style_set_padding_right(self, right);
    lh_ui_style_set_padding_bottom(self, bottom);
    lh_ui_style_set_padding_left(self, left);
    lh_ui_style_set_overrides(self,
                              lh_ui_style_get_overrides(self) | (LH_UI_STYLE_OVERRIDE_PADDING));
    lh_ui_style_touch(self);
}

void
lh_ui_style_set_shadow(lh_ui_style_t *self, lh_s8_t x, lh_s8_t y, lh_u32_t rgba)
{
    if ((lh_ui_style_get_overrides(self) & LH_UI_STYLE_OVERRIDE_SHADOW) != 0 &&
        lh_ui_style_get_shadow_x(self) == x && lh_ui_style_get_shadow_y(self) == y &&
        lh_ui_style_get_shadow_color(self) == rgba)
    {
        return;
    }
    lh_ui_style_set_shadow_x(self, x);
    lh_ui_style_set_shadow_y(self, y);
    lh_ui_style_set_shadow_color(self, rgba);
    lh_ui_style_set_overrides(self,
                              lh_ui_style_get_overrides(self) | (LH_UI_STYLE_OVERRIDE_SHADOW));
    lh_ui_style_touch(self);
}

lh_u32_t
lh_ui_style_resolve_foreground(const lh_ui_style_t *self, lh_ui_style_state_t state)
{
    lh_u32_t foreground;
    lh_ui_style_get_colors(self, state, &foreground, lh_null);
    return foreground;
}

lh_u32_t
lh_ui_style_resolve_background(const lh_ui_style_t *self, lh_ui_style_state_t state)
{
    lh_u32_t background;
    lh_ui_style_get_colors(self, state, lh_null, &background);
    return background;
}

lh_u8_t
lh_ui_style_resolve_padding_top(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_padding(self);
    return lh_ui_style_get_padding_top(source);
}

lh_u8_t
lh_ui_style_resolve_padding_right(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_padding(self);
    return lh_ui_style_get_padding_right(source);
}

lh_u8_t
lh_ui_style_resolve_padding_bottom(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_padding(self);
    return lh_ui_style_get_padding_bottom(source);
}

lh_u8_t
lh_ui_style_resolve_padding_left(const lh_ui_style_t *self)
{
    const lh_ui_style_t *source = lh_ui_style_find_padding(self);
    return lh_ui_style_get_padding_left(source);
}

void
lh_ui_style_get_padding(const lh_ui_style_t *self, lh_u8_t *top, lh_u8_t *right, lh_u8_t *bottom,
                        lh_u8_t *left)
{
    const lh_ui_style_t *source = lh_ui_style_find_padding(self);
    if (top != lh_null)
    {
        *top = lh_ui_style_get_padding_top(source);
    }
    if (right != lh_null)
    {
        *right = lh_ui_style_get_padding_right(source);
    }
    if (bottom != lh_null)
    {
        *bottom = lh_ui_style_get_padding_bottom(source);
    }
    if (left != lh_null)
    {
        *left = lh_ui_style_get_padding_left(source);
    }
}
