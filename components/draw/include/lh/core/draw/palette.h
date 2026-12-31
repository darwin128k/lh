/**
 * @file palette.h
 * @brief Colours a pixel names by index: ::lh_draw_palette_t.
 *
 * A display list carries colours as `0xRRGGBBAA` (lh/core/draw/color.h). A
 * device whose pixels are indices into a table of colours needs each one
 * turned into the index of the nearest colour of its table
 * (::lh_draw_palette_find_nearest). The list does not change when the table
 * does: a theme is a different palette under the same list.
 *
 * The palette is a view: it looks at the caller's array of colours and owns
 * nothing, so its size is the device's (16, 256, ...) and it needs no deinit.
 * The array must outlive the palette and may change between frames.
 *
 * ::lh_draw_palette_try_convert makes the palette a colour converter
 * (lh/core/draw/converter.h): the link a host puts between the machine and a
 * backend of indices.
 */

#ifndef LH_DRAW_PALETTE_H
#define LH_DRAW_PALETTE_H

#include <lh/core/attribute/no_inline.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/palette/fields.h>
#include <lh/core/size.h>

/**
 * @struct lh_draw_palette
 * @brief A view of colours, by index.
 */
struct lh_draw_palette
{
    /** Members: ::lh_draw_palette_fields. */
    lh_draw_palette_fields(lh_u32_t, lh_usize_t);
};

/** @copybrief lh_draw_palette */
typedef struct lh_draw_palette lh_draw_palette_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The caller's colours the palette looks at. */
const lh_u32_t *
lh_draw_palette_get_colors(const lh_draw_palette_t *self);

/** @brief Look at @p colors; the count is not changed. */
lh_void
lh_draw_palette_set_colors(lh_draw_palette_t *self, const lh_u32_t *colors);

/** @brief How many colours there are, from index 0. */
lh_usize_t
lh_draw_palette_get_count(const lh_draw_palette_t *self);

/** @brief Store how many colours there are. */
lh_void
lh_draw_palette_set_count(lh_draw_palette_t *self, lh_usize_t count);

/**
 * @brief Look at @p count colours from @p colors.
 *
 * @param self   Palette to set up.
 * @param colors `0xRRGGBBAA` per index, owned by the caller; not null unless
 *               @p count is `0`.
 * @param count  How many entries @p colors has.
 */
lh_void
lh_draw_palette_init(lh_draw_palette_t *self, const lh_u32_t *colors, lh_usize_t count);

/**
 * @brief The colour at @p index.
 *
 * @p index is not checked. It must be below ::lh_draw_palette_get_count.
 */
lh_u32_t
lh_draw_palette_get_color(const lh_draw_palette_t *self, lh_usize_t index);

/**
 * @brief Find @p color itself in the palette: the lowest index of a colour
 *        with the same red, green and blue (::lh_draw_color_is_same_rgb).
 *
 * Plain comparisons, no distance: a list whose colours are the palette's own
 * (the usual case on a device of indices) is converted at the cost of a
 * scan.
 *
 * @param self  The palette.
 * @param color `0xRRGGBBAA`; alpha is not compared.
 * @param out   Receives the index when the colour is there.
 * @return ::lh_bool_false when no colour of the palette is @p color (@p out is
 *         then unchanged); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_palette_try_find(const lh_draw_palette_t *self, lh_u32_t color, lh_usize_t *out);

/**
 * @brief The index of the colour that looks nearest to @p color
 *        (::lh_draw_color_get_distance); the lowest index wins a tie.
 *
 * An exact colour is found first by ::lh_draw_palette_try_find, without a
 * distance; only a colour the palette does not hold is measured against
 * every one. Alpha is not compared. The palette must not be empty.
 */
LH_ATTRIBUTE_NO_INLINE
lh_usize_t
lh_draw_palette_find_nearest(const lh_draw_palette_t *self, lh_u32_t color);

/**
 * @brief The palette as a colour converter: @p color becomes the index of
 *        its nearest colour.
 *
 * Matches ::lh_draw_converter_fn. Indices do not blend, so a colour that is
 * not ::lh_draw_color_is_mostly_opaque is not drawn.
 *
 * @param context The ::lh_draw_palette_t; must not be null and not empty.
 * @param color   `0xRRGGBBAA`.
 * @param out     Receives the index when the colour is drawn.
 * @return ::lh_bool_false when the colour is not drawn (@p out is then
 *         unchanged); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_palette_try_convert(lh_ptr context, lh_u32_t color, lh_u32_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_PALETTE_H */
