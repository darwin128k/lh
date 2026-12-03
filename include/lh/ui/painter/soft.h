/**
 * @file soft.h
 * @brief ::lh_ui_painter_soft_t — the software painter of `lh/ui`: it fills the
 *        painter contract by drawing into a buffer of `0xAARRGGBB` words.
 *
 * The scene draws through ::lh_ui_painter_t and does not know where the pixels
 * go; this is one place they can go, with no OS and no GPU: a buffer the caller
 * owns, which a window, a panel or a file then shows. It fills every slot of
 * ::lh_ui_painter_ops_t:
 *
 * - **clip** and **opacity** are state, kept until the next call sets them;
 * - **fill_rect** lays one colour over the clipped rectangle
 *   (::lh_pixel_span_blend_argb);
 * - **draw_text** draws UTF-8 in one of the fonts of its table (::lh_font_t), a
 *   line per `\n`, aligned left, centre or right in the rectangle and centred in
 *   its height, each glyph laid through its mask in one call
 *   (::lh_pixel_span_cover_rect_argb);
 * - **measure_text** is ::lh_ui_painter_try_measure_text_from_glyphs over the font
 *   and glyph metrics below, not a second walk of the text;
 * - **draw_image** scales one image of its table (::lh_ui_image_t) to the
 *   rectangle, nearest pixel, and lays it over;
 * - **get_image_size**, **get_font_metrics** and **get_glyph_metrics** read the
 *   tables.
 *
 * Colours come as `lh/ui` gives them, `0xRRGGBBAA`. Nothing is allocated; the
 * buffer, the fonts and the images are borrowed and must outlive their use.
 *
 * Use: ::lh_ui_painter_soft_init over the buffer, ::lh_ui_painter_soft_set_fonts
 * and ::lh_ui_painter_soft_set_images for the resources, ::lh_ui_painter_soft_bind
 * to get the ::lh_ui_painter_t the scene paints through.
 */

#ifndef LH_UI_PAINTER_SOFT_H
#define LH_UI_PAINTER_SOFT_H

#include <lh/core/font.h>
#include <lh/ui/image.h>
#include <lh/ui/painter.h>
#include <lh/ui/painter/soft/fields.h>

/**
 * @struct lh_ui_painter_soft
 * @brief The target buffer, the clip and opacity of the frame, and the font and
 *        image tables.
 */
struct lh_ui_painter_soft
{
    /** Members: ::lh_ui_painter_soft_fields. */
    lh_ui_painter_soft_fields(lh_u32_t *, lh_u16_t, lh_math_rect_t, lh_u8_t, const lh_font_t *const *,
                              const lh_ui_image_t *, lh_u16_t);
};

/** @copybrief lh_ui_painter_soft */
typedef struct lh_ui_painter_soft lh_ui_painter_soft_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The slot table every software painter shares: the `on_` functions below.
 */
extern const lh_ui_painter_ops_t lh_ui_painter_soft_ops;

/**
 * @brief The target buffer. @param self Not checked.
 * @return The first word of the first row.
 */
lh_u32_t *
lh_ui_painter_soft_get_pixels(const lh_ui_painter_soft_t *self);

/**
 * @brief Set the target buffer, as given. @param self Not checked. @param pixels Borrowed.
 */
lh_void
lh_ui_painter_soft_set_pixels(lh_ui_painter_soft_t *self, lh_u32_t *pixels);

/** @brief Pixels in a row of the target. @param self Not checked. */
lh_u16_t
lh_ui_painter_soft_get_width(const lh_ui_painter_soft_t *self);

/** @brief Set the pixels in a row of the target, as given. @param self Not checked. */
lh_void
lh_ui_painter_soft_set_width(lh_ui_painter_soft_t *self, lh_u16_t width);

/** @brief Rows of the target. @param self Not checked. */
lh_u16_t
lh_ui_painter_soft_get_height(const lh_ui_painter_soft_t *self);

/** @brief Set the rows of the target, as given. @param self Not checked. */
lh_void
lh_ui_painter_soft_set_height(lh_ui_painter_soft_t *self, lh_u16_t height);

/**
 * @brief Words from the start of one row of the target to the next, at least the
 *        width. @param self Not checked.
 */
lh_u16_t
lh_ui_painter_soft_get_stride(const lh_ui_painter_soft_t *self);

/** @brief Set the row stride, in words, as given. @param self Not checked. */
lh_void
lh_ui_painter_soft_set_stride(lh_ui_painter_soft_t *self, lh_u16_t stride);

/**
 * @brief Where drawing may land now, inside the target. @param self Not checked.
 */
const lh_math_rect_t *
lh_ui_painter_soft_get_clip(const lh_ui_painter_soft_t *self);

/**
 * @brief Set the clip, as given: not intersected with the target (that is
 *        ::lh_ui_painter_soft_on_set_clip). @param self Not checked. @param clip Copied.
 */
lh_void
lh_ui_painter_soft_set_clip(lh_ui_painter_soft_t *self, const lh_math_rect_t *clip);

/** @brief The opacity, 0..255, everything drawn now is multiplied by. @param self Not checked. */
lh_u8_t
lh_ui_painter_soft_get_opacity(const lh_ui_painter_soft_t *self);

/** @brief Set the opacity, as given. @param self Not checked. */
lh_void
lh_ui_painter_soft_set_opacity(lh_ui_painter_soft_t *self, lh_u8_t opacity);

/** @brief The font table; ::lh_null when there is none. @param self Not checked. */
const lh_font_t *const *
lh_ui_painter_soft_get_fonts(const lh_ui_painter_soft_t *self);

/** @brief Set the font table, as given. @param self Not checked. @param fonts Borrowed. */
lh_void
lh_ui_painter_soft_set_font_list(lh_ui_painter_soft_t *self, const lh_font_t *const *fonts);

/** @brief How many fonts the table has. @param self Not checked. */
lh_u16_t
lh_ui_painter_soft_get_font_count(const lh_ui_painter_soft_t *self);

/** @brief Set how many fonts the table has, as given. @param self Not checked. */
lh_void
lh_ui_painter_soft_set_font_count(lh_ui_painter_soft_t *self, lh_u16_t font_count);

/** @brief The image table; ::lh_null when there is none. @param self Not checked. */
const lh_ui_image_t *
lh_ui_painter_soft_get_images(const lh_ui_painter_soft_t *self);

/** @brief Set the image table, as given. @param self Not checked. @param images Borrowed. */
lh_void
lh_ui_painter_soft_set_image_list(lh_ui_painter_soft_t *self, const lh_ui_image_t *images);

/** @brief How many images the table has. @param self Not checked. */
lh_u16_t
lh_ui_painter_soft_get_image_count(const lh_ui_painter_soft_t *self);

/** @brief Set how many images the table has, as given. @param self Not checked. */
lh_void
lh_ui_painter_soft_set_image_count(lh_ui_painter_soft_t *self, lh_u16_t image_count);

/**
 * @brief Make @p painter paint through @p self: ::lh_ui_painter_init with
 *        ::lh_ui_painter_soft_ops and @p self as its context.
 *
 * @param self    Borrowed by @p painter; must outlive its use.
 * @param painter The painter the scene is given.
 */
lh_void
lh_ui_painter_soft_bind(lh_ui_painter_soft_t *self, lh_ui_painter_t *painter);

/**
 * @brief How far the pen moves over the @p length bytes of @p utf8 in @p font: the
 *        sum of the advances, a code the font has none for and a byte that does not
 *        decode moving it `0`.
 *
 * @param font   Not checked.
 * @param utf8   One line; read by length.
 * @param length Its bytes.
 * @return The width in pixels.
 */
lh_s32_t
lh_ui_painter_soft_get_run_width(const lh_font_t *font, const char *utf8, lh_u16_t length);

/**
 * @brief The font table and its length together: font index `i` is `fonts[i]`.
 *
 * @param self  Not checked.
 * @param fonts Borrowed; ::lh_null with @p count `0` for none.
 * @param count How many entries @p fonts has.
 */
lh_void
lh_ui_painter_soft_set_fonts(lh_ui_painter_soft_t *self, const lh_font_t *const *fonts,
                             lh_u16_t count);

/**
 * @brief The image table and its length together: image index `i` is `images[i]`,
 *        packed `0xRRGGBBAA` words.
 *
 * @param self   Not checked.
 * @param images Borrowed; ::lh_null with @p count `0` for none.
 * @param count  How many entries @p images has.
 */
lh_void
lh_ui_painter_soft_set_images(lh_ui_painter_soft_t *self, const lh_ui_image_t *images,
                              lh_u16_t count);

/**
 * @brief The whole target as a rectangle: `0, 0, width, height`.
 *
 * @param self Not checked.
 * @param out  Receives it; not checked.
 */
lh_void
lh_ui_painter_soft_get_target(const lh_ui_painter_soft_t *self, lh_math_rect_t *out);

/**
 * @brief The font at index @p font, or ::lh_null when the table has none there.
 * @param self Not checked.
 */
const lh_font_t *
lh_ui_painter_soft_get_font(const lh_ui_painter_soft_t *self, lh_u16_t font);

/**
 * @brief The image at index @p image, or ::lh_null when the table has none there.
 * @param self Not checked.
 */
const lh_ui_image_t *
lh_ui_painter_soft_get_image(const lh_ui_painter_soft_t *self, lh_u16_t image);

/**
 * @brief The first word of row @p y of the target, writable.
 *
 * @param self Not checked.
 * @param y    A row, `0` .. height - 1; not checked.
 */
lh_u32_t *
lh_ui_painter_soft_get_row_mut(const lh_ui_painter_soft_t *self, lh_s32_t y);

/**
 * @brief @p alpha, 0..255, multiplied by the painter's opacity (rounded).
 * @param self Not checked.
 */
lh_u32_t
lh_ui_painter_soft_scale_alpha(const lh_ui_painter_soft_t *self, lh_u32_t alpha);

/**
 * @brief Slot `set_opacity`: everything drawn after is multiplied by @p opacity.
 *
 * @param context The ::lh_ui_painter_soft_t.
 * @param opacity 0..255.
 */
lh_void
lh_ui_painter_soft_on_set_opacity(lh_void_ptr context, lh_u8_t opacity);

/**
 * @brief Slot `measure_text`: ::lh_ui_painter_try_measure_text_from_glyphs through a
 *        painter bound to @p context.
 *
 * @param context The ::lh_ui_painter_soft_t.
 * @param utf8    The text; read by length.
 * @param length  Its bytes.
 * @param font    Index in the font table.
 * @param width   Receives the width.
 * @param height  Receives the height.
 * @return What ::lh_ui_painter_try_measure_text_from_glyphs returns.
 */
lh_bool_t
lh_ui_painter_soft_on_measure_text(lh_void_ptr context, const char *utf8, lh_u16_t length,
                                   lh_u16_t font, lh_u16_t *width, lh_u16_t *height);

/**
 * @brief Start a painter over @p height rows of @p width words at @p pixels, rows
 *        @p stride words apart: the clip is the whole target, the opacity 255, and
 *        there are no fonts and no images.
 *
 * @param self   Not checked.
 * @param pixels The buffer, `0xAARRGGBB`; borrowed, at least `stride * height` words.
 * @param width  Pixels in a row.
 * @param height Rows.
 * @param stride Words from one row to the next, at least @p width.
 */
lh_void
lh_ui_painter_soft_init(lh_ui_painter_soft_t *self, lh_u32_t *pixels, lh_u16_t width,
                        lh_u16_t height, lh_u16_t stride);

/**
 * @brief Lay @p rgb at @p alpha over every pixel of @p area, row by row
 *        (::lh_pixel_span_blend_argb).
 *
 * @param self  Not checked.
 * @param area  Inside the target; not checked.
 * @param rgb   The colour, `0x..RRGGBB`.
 * @param alpha Its alpha, 0..255, already scaled by the opacity.
 */
lh_void
lh_ui_painter_soft_fill_area(lh_ui_painter_soft_t *self, const lh_math_rect_t *area, lh_u32_t rgb,
                             lh_u32_t alpha);

/**
 * @brief Lay @p rgb at @p alpha through @p mask, its top-left pixel at
 *        (@p x, @p y), on the part of it inside @p area
 *        (an 8-bit mask whole by ::lh_pixel_span_cover_rect_argb, any other a row
 *        at a time by ::lh_pixel_mask_get_row_coverage, ::lh_pixel_span_cover_argb).
 *
 * @param self  Not checked.
 * @param mask  The glyph; not checked.
 * @param x     Column of its left edge.
 * @param y     Row of its top edge.
 * @param area  Inside the target; nothing outside it is touched.
 * @param rgb   The colour, `0x..RRGGBB`.
 * @param alpha Its alpha, 0..255, already scaled by the opacity.
 */
lh_void
lh_ui_painter_soft_draw_mask(lh_ui_painter_soft_t *self, const lh_pixel_mask_t *mask, lh_s32_t x,
                             lh_s32_t y, const lh_math_rect_t *area, lh_u32_t rgb, lh_u32_t alpha);

/**
 * @brief Slot `set_clip`: the clip becomes @p clip inside the target — the whole
 *        target for ::lh_null, nothing when they do not meet.
 *
 * @param context The ::lh_ui_painter_soft_t.
 * @param clip    The new clip; copied.
 */
lh_void
lh_ui_painter_soft_on_set_clip(lh_void_ptr context, const lh_math_rect_t *clip);

/**
 * @brief Sample @p count pixels of one source row by the nearest pixel and turn them
 *        into `0xAARRGGBB` colours ready to lay over, the painter's opacity applied
 *        to their alpha.
 *
 * Column `i` comes from `source[(first + i * step) >> 16]`: @p first and @p step are
 * 16.16 fixed point, so a step of `1 << 16` copies the row and a larger one shrinks
 * it. At full opacity only the channels move; otherwise each alpha is scaled
 * (::lh_ui_painter_soft_scale_alpha).
 *
 * @param self   The painter; its opacity is read.
 * @param source The source row, `0xRRGGBBAA`; every sampled column must lie in it.
 * @param first  The source column of the first pixel, 16.16.
 * @param step   The source columns per pixel, 16.16.
 * @param count  How many pixels.
 * @param out    Receives @p count colours; not checked.
 */
lh_void
lh_ui_painter_soft_sample_row(const lh_ui_painter_soft_t *self, const lh_u32_t *source,
                              lh_u32_t first, lh_u32_t step, lh_u16_t count, lh_u32_t *out);

/**
 * @brief Slot `get_image_size`: the size of image @p image of the table.
 *
 * @param context The ::lh_ui_painter_soft_t.
 * @param image   Index in the image table.
 * @param width   Receives the width.
 * @param height  Receives the height.
 * @return ::lh_bool_false, outputs untouched, for no image there, an image of no
 *         size, or a null output.
 */
lh_bool_t
lh_ui_painter_soft_on_get_image_size(lh_void_ptr context, lh_u16_t image, lh_u16_t *width,
                                     lh_u16_t *height);

/**
 * @brief Slot `get_font_metrics`: the ascent of font @p font (::lh_font_get_ascent),
 *        its descent (the line height less the ascent, never below `0`) and no line
 *        gap.
 *
 * @param context  The ::lh_ui_painter_soft_t.
 * @param font     Index in the font table.
 * @param ascent   Receives the ascent.
 * @param descent  Receives the descent.
 * @param line_gap Receives `0`.
 * @return ::lh_bool_false, outputs untouched, for no font there or a null output.
 */
lh_bool_t
lh_ui_painter_soft_on_get_font_metrics(lh_void_ptr context, lh_u16_t font, lh_u16_t *ascent,
                                       lh_u16_t *descent, lh_u16_t *line_gap);

/**
 * @brief Slot `get_glyph_metrics`: the advance and the ink box of @p codepoint in
 *        font @p font. The ink starts at the pen (`bearing_x` is `0`: the font's
 *        masks start there) and `bearing_y` rows above the baseline. A code the font
 *        has no glyph for has advance `0` and no ink, and is not a failure.
 *
 * @param context   The ::lh_ui_painter_soft_t.
 * @param font      Index in the font table.
 * @param codepoint The character.
 * @param advance   Receives how far the pen moves.
 * @param bearing_x Receives `0`.
 * @param bearing_y Receives how far the top of the ink is above the baseline.
 * @param width     Receives the width of the ink.
 * @param height    Receives the height of the ink.
 * @return ::lh_bool_false, outputs untouched, for no font there or a null output.
 */
lh_bool_t
lh_ui_painter_soft_on_get_glyph_metrics(lh_void_ptr context, lh_u16_t font, lh_u32_t codepoint,
                                        lh_u16_t *advance, lh_s16_t *bearing_x, lh_s16_t *bearing_y,
                                        lh_u16_t *width, lh_u16_t *height);

/**
 * @brief Slot `draw_image`: image @p image of the table, scaled to @p bounds
 *        (nearest pixel), laid over inside the clip. Nothing for an index with no
 *        image, an image with no size or no pixels, or an empty box.
 *
 * @param context The ::lh_ui_painter_soft_t.
 * @param bounds  The box; not checked.
 * @param image   Index in the image table.
 */
lh_void
lh_ui_painter_soft_on_draw_image(lh_void_ptr context, const lh_math_rect_t *bounds, lh_u16_t image);

/**
 * @brief Draw one line, @p length bytes of @p utf8 in @p font, its pen starting at
 *        column @p x on the baseline row @p baseline, inside @p area. A carriage
 *        return, a code the font has no glyph for and a byte that does not decode
 *        draw nothing.
 *
 * @param self     Not checked.
 * @param font     Not checked.
 * @param utf8     The line; read by length.
 * @param length   Its bytes.
 * @param x        Column the pen starts at.
 * @param baseline Row of the baseline.
 * @param area     Inside the target; nothing outside it is touched.
 * @param rgb      The colour, `0x..RRGGBB`.
 * @param alpha    Its alpha, already scaled by the opacity.
 */
lh_void
lh_ui_painter_soft_draw_run(lh_ui_painter_soft_t *self, const lh_font_t *font, const char *utf8,
                            lh_u16_t length, lh_s32_t x, lh_s32_t baseline,
                            const lh_math_rect_t *area, lh_u32_t rgb, lh_u32_t alpha);

/**
 * @brief Slot `fill_rect`: lay @p rgba over @p bounds inside the clip.
 *
 * @param context The ::lh_ui_painter_soft_t.
 * @param bounds  The rectangle; not checked.
 * @param rgba    `0xRRGGBBAA`; its alpha is multiplied by the opacity.
 */
lh_void
lh_ui_painter_soft_on_fill_rect(lh_void_ptr context, const lh_math_rect_t *bounds, lh_u32_t rgba);

/**
 * @brief Slot `draw_text`: draw @p utf8 in font @p font inside @p bounds and the
 *        clip, a line per `\n`, each aligned by @p align (::lh_ui_text_align_t), the
 *        lines together centred in the height of @p bounds.
 *
 * Draws nothing for a font index the table has no font at, for no text, and for a
 * colour that ends fully transparent.
 *
 * @param context The ::lh_ui_painter_soft_t.
 * @param bounds  The box; not checked.
 * @param utf8    The text; read by length.
 * @param length  Its bytes.
 * @param font    Index in the font table.
 * @param rgba    `0xRRGGBBAA`; its alpha is multiplied by the opacity.
 * @param align   ::LH_UI_TEXT_ALIGN_LEFT, `_CENTER` or `_RIGHT`; anything else is left.
 */
lh_void
lh_ui_painter_soft_on_draw_text(lh_void_ptr context, const lh_math_rect_t *bounds, const char *utf8,
                                lh_u16_t length, lh_u16_t font, lh_u32_t rgba, lh_u8_t align);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_PAINTER_SOFT_H */
