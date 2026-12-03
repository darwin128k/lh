/**
 * @file style.h
 * @brief ::lh_ui_style_t — caller-owned, shareable and inheritable UI settings.
 */

#ifndef LH_UI_STYLE_H
#define LH_UI_STYLE_H

#include <lh/core/bool.h>
#include <lh/core/null.h>
#include <lh/ui/painter/text/align.h>
#include <lh/ui/style/fields.h>
#include <lh/core/compiler/extern/c.h>

/** @brief Caller-owned shared settings. Colours are 0xRRGGBBAA. */
typedef struct lh_ui_style
{
    lh_ui_style_fields(lh_u32_t, lh_u16_t, lh_ui_text_align_t, lh_u8_t, lh_u16_t,
                       struct lh_ui_style *, lh_u8_t);
} lh_ui_style_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Parent style whose values fill properties not set on @p self. */
const lh_ui_style_t *
lh_ui_style_get_parent(const lh_ui_style_t *self);

/** @brief The parent style, to change: what ::lh_ui_style_get_parent returns, mutable. @param self
 * Not ::lh_null. */
lh_ui_style_t *
lh_ui_style_get_parent_mut(lh_ui_style_t *self);

/** @brief Local compositing opacity; 255 is opaque and it is not inherited. */
lh_u8_t
lh_ui_style_get_opacity(const lh_ui_style_t *self);

/** @brief The foreground of the style, to change in place. @param self Not ::lh_null. */
lh_u32_t *
lh_ui_style_get_foreground_mut(lh_ui_style_t *self);

/** @brief The background of the style, to change in place. @param self Not ::lh_null. */
lh_u32_t *
lh_ui_style_get_background_mut(lh_ui_style_t *self);

/** @brief Store @p font as the font of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_font(lh_ui_style_t *self, lh_u16_t font);

/** @brief Store @p align as the align of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_align(lh_ui_style_t *self, lh_ui_text_align_t align);

/** @brief Store @p padding_top as the padding top of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_padding_top(lh_ui_style_t *self, lh_u8_t padding_top);

/** @brief Store @p padding_right as the padding right of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_padding_right(lh_ui_style_t *self, lh_u8_t padding_right);

/** @brief Store @p padding_bottom as the padding bottom of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_padding_bottom(lh_ui_style_t *self, lh_u8_t padding_bottom);

/** @brief Store @p padding_left as the padding left of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_padding_left(lh_ui_style_t *self, lh_u8_t padding_left);

/** @brief The shadow x of the style. @param self Not ::lh_null. */
lh_s8_t
lh_ui_style_get_shadow_x(const lh_ui_style_t *self);

/** @brief Store @p shadow_x as the shadow x of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_shadow_x(lh_ui_style_t *self, lh_s8_t shadow_x);

/** @brief The shadow y of the style. @param self Not ::lh_null. */
lh_s8_t
lh_ui_style_get_shadow_y(const lh_ui_style_t *self);

/** @brief Store @p shadow_y as the shadow y of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_shadow_y(lh_ui_style_t *self, lh_s8_t shadow_y);

/** @brief The shadow color of the style. @param self Not ::lh_null. */
lh_u32_t
lh_ui_style_get_shadow_color(const lh_ui_style_t *self);

/** @brief Store @p shadow_color as the shadow color of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_shadow_color(lh_ui_style_t *self, lh_u32_t shadow_color);

/** @brief The border width of the style. @param self Not ::lh_null. */
lh_u8_t
lh_ui_style_get_border_width(const lh_ui_style_t *self);

/** @brief Store @p border_width as the border width of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_border_width(lh_ui_style_t *self, lh_u8_t border_width);

/** @brief The border color of the style. @param self Not ::lh_null. */
lh_u32_t
lh_ui_style_get_border_color(const lh_ui_style_t *self);

/** @brief Store @p border_color as the border color of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_border_color(lh_ui_style_t *self, lh_u32_t border_color);

/** @brief Store @p revision as the revision of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_revision(lh_ui_style_t *self, lh_u16_t revision);

/** @brief Store @p parent as the parent of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_parent(lh_ui_style_t *self, lh_ui_style_t *parent);

/** @brief The color overrides of the style. @param self Not ::lh_null. */
lh_u8_t
lh_ui_style_get_color_overrides(const lh_ui_style_t *self);

/** @brief Store @p color_overrides as the color overrides of the style. @param self Not ::lh_null.
 */
void
lh_ui_style_set_color_overrides(lh_ui_style_t *self, lh_u8_t color_overrides);

/** @brief The overrides of the style. @param self Not ::lh_null. */
lh_u8_t
lh_ui_style_get_overrides(const lh_ui_style_t *self);

/** @brief Store @p overrides as the overrides of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_overrides(lh_ui_style_t *self, lh_u8_t overrides);

/** @brief The foreground of the style. @param self Not ::lh_null. */
const lh_u32_t *
lh_ui_style_get_foreground(const lh_ui_style_t *self);

/** @brief The background of the style. @param self Not ::lh_null. */
const lh_u32_t *
lh_ui_style_get_background(const lh_ui_style_t *self);

/** @brief The font of the style. @param self Not ::lh_null. */
lh_u16_t
lh_ui_style_get_font(const lh_ui_style_t *self);

/** @brief The align of the style. @param self Not ::lh_null. */
lh_ui_text_align_t
lh_ui_style_get_align(const lh_ui_style_t *self);

/** @brief The padding top of the style. @param self Not ::lh_null. */
lh_u8_t
lh_ui_style_get_padding_top(const lh_ui_style_t *self);

/** @brief The padding right of the style. @param self Not ::lh_null. */
lh_u8_t
lh_ui_style_get_padding_right(const lh_ui_style_t *self);

/** @brief The padding bottom of the style. @param self Not ::lh_null. */
lh_u8_t
lh_ui_style_get_padding_bottom(const lh_ui_style_t *self);

/** @brief The padding left of the style. @param self Not ::lh_null. */
lh_u8_t
lh_ui_style_get_padding_left(const lh_ui_style_t *self);

/** @brief Store @p opacity as the opacity of the style. @param self Not ::lh_null. */
void
lh_ui_style_set_opacity(lh_ui_style_t *self, lh_u8_t opacity);

/** @brief The revision of the style. @param self Not ::lh_null. */
lh_u16_t
lh_ui_style_get_revision(const lh_ui_style_t *self);

/** @brief Effective revision: the newest revision in @p self's parent chain. */
lh_u16_t
lh_ui_style_resolve_revision(const lh_ui_style_t *self);

/** @brief Initialize defaults and start the style revision. */
void
lh_ui_style_init(lh_ui_style_t *self);

/**
 * @brief Mark the style as changed, so the objects using it repaint.
 *
 * Every setter calls it when a value changed; call it after changing the
 * style behind the setters.
 *
 * @param self Not ::lh_null.
 */
void
lh_ui_style_touch(lh_ui_style_t *self);

/**
 * @brief Read the foreground and the background of @p state, through the parents.
 *
 * A state that neither the style nor any parent gives colours to
 * (::lh_ui_style_set_colors) takes the normal state's, as CSS does for a `:hover` or
 * `:active` with no rule: a pressed or hovered widget keeps its normal look rather
 * than turning transparent.
 *
 * @param self Not ::lh_null. Either output pointer may be ::lh_null.
 */
void
lh_ui_style_get_colors(const lh_ui_style_t *self, lh_ui_style_state_t state, lh_u32_t *foreground,
                       lh_u32_t *background);

lh_u16_t
lh_ui_style_resolve_font(const lh_ui_style_t *self);

lh_ui_text_align_t
lh_ui_style_resolve_align(const lh_ui_style_t *self);

/** @brief Read the inherited rectangular shadow offset and RGBA colour. */
void
lh_ui_style_get_shadow(const lh_ui_style_t *self, lh_s8_t *x, lh_s8_t *y, lh_u32_t *rgba);

/** @brief Read the inherited button border width in pixels and RGBA colour. */
void
lh_ui_style_get_border(const lh_ui_style_t *self, lh_u8_t *width, lh_u32_t *rgba);

/**
 * @brief Clear local overrides and restore default values without changing the parent.
 *
 * Unset property groups then resolve from the parent. A root style resolves to
 * the same defaults as a newly initialized style.
 */
void
lh_ui_style_reset(lh_ui_style_t *self);

/**
 * @brief Set or clear the inherited style.
 *
 * Local colours, text settings, or padding override the parent only after
 * their corresponding setter is called. The parent and all ancestors must
 * outlive @p self. Cycles and self-parenting are rejected.
 *
 * @return ::lh_bool_true when the parent was accepted; ::lh_bool_false on a cycle.
 */
lh_bool_t
lh_ui_style_try_set_parent(lh_ui_style_t *self, lh_ui_style_t *parent);

/** @brief Set foreground/background colours; invalid states are ignored. */
void
lh_ui_style_set_colors(lh_ui_style_t *self, lh_ui_style_state_t state, lh_u32_t foreground,
                       lh_u32_t background);

/** @brief Set the backend font resource and text alignment. */
void
lh_ui_style_set_text(lh_ui_style_t *self, lh_u16_t font, lh_ui_text_align_t align);

/** @brief Set inner spacing shared by text and content. */
void
lh_ui_style_set_padding(lh_ui_style_t *self, lh_u8_t top, lh_u8_t right, lh_u8_t bottom,
                        lh_u8_t left);

/** @brief Set a flat shadow offset in pixels; transparent colour disables it. */
void
lh_ui_style_set_shadow(lh_ui_style_t *self, lh_s8_t x, lh_s8_t y, lh_u32_t rgba);

/** @brief Set the button's solid border; zero alpha disables it. */
void
lh_ui_style_set_border(lh_ui_style_t *self, lh_u8_t width, lh_u32_t rgba);

/** @brief Set opacity for this object's paint subtree; parent and child values multiply. */
void
lh_ui_style_change_opacity(lh_ui_style_t *self, lh_u8_t opacity);

/** @brief Foreground for @p state; invalid states use normal. @param self Not ::lh_null. */
lh_u32_t
lh_ui_style_resolve_foreground(const lh_ui_style_t *self, lh_ui_style_state_t state);

/** @brief Background for @p state; invalid states use normal. @param self Not ::lh_null. */
lh_u32_t
lh_ui_style_resolve_background(const lh_ui_style_t *self, lh_ui_style_state_t state);

lh_u8_t
lh_ui_style_resolve_padding_top(const lh_ui_style_t *self);

lh_u8_t
lh_ui_style_resolve_padding_right(const lh_ui_style_t *self);

lh_u8_t
lh_ui_style_resolve_padding_bottom(const lh_ui_style_t *self);

lh_u8_t
lh_ui_style_resolve_padding_left(const lh_ui_style_t *self);

/** @brief Read all four padding values with one inheritance lookup.
 * @param self Not ::lh_null. Any output pointer may be ::lh_null.
 */
void
lh_ui_style_get_padding(const lh_ui_style_t *self, lh_u8_t *top, lh_u8_t *right, lh_u8_t *bottom,
                        lh_u8_t *left);

LH_COMPILER_EXTERN_C_END

#endif
