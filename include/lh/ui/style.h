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

/** @brief Foreground for @p state; invalid states use normal. @param self Not ::lh_null. */
lh_u32_t
lh_ui_style_get_foreground(const lh_ui_style_t *self, lh_ui_style_state_t state);

/** @brief Background for @p state; invalid states use normal. @param self Not ::lh_null. */
lh_u32_t
lh_ui_style_get_background(const lh_ui_style_t *self, lh_ui_style_state_t state);

/** @brief Read foreground and background together with one inheritance lookup.
 * @param self Not ::lh_null. Either output pointer may be ::lh_null.
 */
void
lh_ui_style_get_colors(const lh_ui_style_t *self, lh_ui_style_state_t state, lh_u32_t *foreground,
                       lh_u32_t *background);
lh_u16_t
lh_ui_style_get_font(const lh_ui_style_t *self);

lh_ui_text_align_t
lh_ui_style_get_align(const lh_ui_style_t *self);

lh_u8_t
lh_ui_style_get_padding_top(const lh_ui_style_t *self);

lh_u8_t
lh_ui_style_get_padding_right(const lh_ui_style_t *self);

lh_u8_t
lh_ui_style_get_padding_bottom(const lh_ui_style_t *self);

lh_u8_t
lh_ui_style_get_padding_left(const lh_ui_style_t *self);

/** @brief Local compositing opacity; 255 is opaque and it is not inherited. */
lh_u8_t
lh_ui_style_get_opacity(const lh_ui_style_t *self);

/** @brief Read all four padding values with one inheritance lookup.
 * @param self Not ::lh_null. Any output pointer may be ::lh_null.
 */
void
lh_ui_style_get_padding(const lh_ui_style_t *self, lh_u8_t *top, lh_u8_t *right, lh_u8_t *bottom,
                        lh_u8_t *left);
/** @brief Read the inherited rectangular shadow offset and RGBA colour. */
void
lh_ui_style_get_shadow(const lh_ui_style_t *self, lh_s8_t *x, lh_s8_t *y, lh_u32_t *rgba);

/** @brief Read the inherited button border width in pixels and RGBA colour. */
void
lh_ui_style_get_border(const lh_ui_style_t *self, lh_u8_t *width, lh_u32_t *rgba);

/** @brief Effective revision: the newest revision in @p self's parent chain. */
lh_u16_t
lh_ui_style_get_revision(const lh_ui_style_t *self);

/** @brief Initialize defaults and start the style revision. */
void
lh_ui_style_init(lh_ui_style_t *self);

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
lh_ui_style_set_opacity(lh_ui_style_t *self, lh_u8_t opacity);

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

LH_COMPILER_EXTERN_C_END

#endif
