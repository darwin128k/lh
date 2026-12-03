/**
 * @file palette.h
 * @brief Up to 16 colours a 4-bit pixel names by index: ::lh_draw_palette_t.
 *
 * A display list carries colours as `0xRRGGBBAA` (lh/core/draw/color.h). A
 * backend whose pixels are indices (the Mega Drive's 4-bit tiles,
 * lh/core/draw/tiles.h) turns each colour into the index of the palette
 * colour nearest to it (::lh_draw_palette_find_nearest). The list does not
 * change when the palette does: a theme is a different palette under the
 * same list.
 *
 * The palette owns its colours (a small array inside it) and needs no deinit.
 */

#ifndef LH_DRAW_PALETTE_H
#define LH_DRAW_PALETTE_H

#include <lh/core/bool.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/palette/fields.h>
#include <lh/core/size.h>

/**
 * @struct lh_draw_palette
 * @brief Up to ::LH_DRAW_PALETTE_SIZE colours, by index.
 */
struct lh_draw_palette
{
    /** Members: ::lh_draw_palette_fields. */
    lh_draw_palette_fields(lh_u32_t, lh_usize_t);
};

/** @copybrief lh_draw_palette */
typedef struct lh_draw_palette lh_draw_palette_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The colour at @p index.
 *
 * @p index is not checked. It must be below ::LH_DRAW_PALETTE_SIZE.
 */
lh_u32_t
lh_draw_palette_get_color(const lh_draw_palette_t *self, lh_usize_t index);

/**
 * @brief Store the colour at @p index.
 *
 * @p index is not checked. It must be below ::LH_DRAW_PALETTE_SIZE.
 */
lh_void
lh_draw_palette_set_color(lh_draw_palette_t *self, lh_usize_t index, lh_u32_t color);

/** @brief How many colours are in use, from index 0. */
lh_usize_t
lh_draw_palette_get_count(const lh_draw_palette_t *self);

/** @brief Store how many colours are in use. */
lh_void
lh_draw_palette_set_count(lh_draw_palette_t *self, lh_usize_t count);

/** @brief No colours. */
lh_void
lh_draw_palette_init(lh_draw_palette_t *self);

/**
 * @brief Append @p color as the next index.
 *
 * @return ::lh_bool_false when ::LH_DRAW_PALETTE_SIZE colours are already in
 *         use (nothing changes); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_palette_try_add(lh_draw_palette_t *self, lh_u32_t color);

/**
 * @brief The index of the colour that looks nearest to @p color
 *        (::lh_draw_color_get_distance); the lowest index wins a tie.
 *
 * An exact colour is always found. The palette must not be empty.
 */
lh_usize_t
lh_draw_palette_find_nearest(const lh_draw_palette_t *self, lh_u32_t color);

/** @brief ::lh_draw_palette_try_add, checked (::lh_runtime_error_code_not_accepted). */
lh_void
lh_draw_palette_add(lh_draw_palette_t *self, lh_u32_t color);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_PALETTE_H */
