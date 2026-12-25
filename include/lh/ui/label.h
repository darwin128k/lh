/**
 * @file label.h
 * @brief An OS-free UI text label: ::lh_ui_label_t.
 *
 * A label owns neither its font nor its text bytes: it keeps a placement
 * rectangle, a pointer to a ::lh_font_t, a UTF-8 ::lh_str_view_t and a
 * `0xRRGGBBAA` colour, and emits one `blit_mask` command per visible glyph into
 * a ::lh_draw_canvas_t. It knows nothing about windows, OS handles, threads,
 * time or pixels.
 */

#ifndef LH_UI_LABEL_H
#define LH_UI_LABEL_H

#include <lh/core/font.h>
#include <lh/ui/align.h>
#include <lh/ui/label/fields.h>
#include <lh/ui/widget/api.h>

/** @copybrief lh_ui_label */
typedef struct lh_ui_label lh_ui_label_t;

struct lh_ui_label
{
    /** Members: ::lh_ui_label_fields. */
    lh_ui_label_fields(lh_math_rect_t, lh_font_t, lh_str_view_t, lh_u32_t, lh_ui_align_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_label_get_rect(const lh_ui_label_t *self);

/** @brief Store the placement rectangle of @p self. */
lh_void
lh_ui_label_set_rect(lh_ui_label_t *self, const lh_math_rect_t *rect);

/** @brief Non-owned font used by @p self, or ::lh_null. */
const lh_font_t *
lh_ui_label_get_font(const lh_ui_label_t *self);

/** @brief Store the non-owned font used by @p self. */
lh_void
lh_ui_label_set_font(lh_ui_label_t *self, const lh_font_t *font);

/** @brief Non-owned UTF-8 text view of @p self. */
const lh_str_view_t *
lh_ui_label_get_text(const lh_ui_label_t *self);

/** @brief Store the non-owned UTF-8 text view of @p self. */
lh_void
lh_ui_label_set_text(lh_ui_label_t *self, lh_str_view_t text);

/** @brief Text colour `0xRRGGBBAA` of @p self. */
lh_u32_t
lh_ui_label_get_color(const lh_ui_label_t *self);

/** @brief Store the text colour `0xRRGGBBAA` of @p self. */
lh_void
lh_ui_label_set_color(lh_ui_label_t *self, lh_u32_t color);

/** @brief Horizontal alignment of @p self. */
lh_ui_align_t
lh_ui_label_get_h_align(const lh_ui_label_t *self);

/** @brief Vertical alignment of @p self. */
lh_ui_align_t
lh_ui_label_get_v_align(const lh_ui_label_t *self);

/** @brief Set horizontal and vertical alignment of @p self. */
lh_void
lh_ui_label_set_align(lh_ui_label_t *self, lh_ui_align_t h_align, lh_ui_align_t v_align);

/** @brief Initialize @p self with placement @p rect, @p font, @p text and @p color. */
lh_void
lh_ui_label_init(lh_ui_label_t *self, const lh_math_rect_t *rect, const lh_font_t *font,
                 lh_str_view_t text, lh_u32_t color);

/**
 * @brief Paint @p self into @p canvas as `blit_mask` commands for each glyph.
 *
 * Does nothing when ::lh_ui_label_get_font is ::lh_null. The baseline is
 * placed at `rect.y + font->ascent`.
 */
lh_void
lh_ui_label_paint(const lh_ui_label_t *self, lh_draw_canvas_t *canvas);

/** @brief Shared widget contract table for ::lh_ui_label_t instances. */
const lh_ui_widget_api_t *
lh_ui_label_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_LABEL_H */
