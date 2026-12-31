/**
 * @file ttf.h
 * @brief Non-owning TrueType (SFNT) font parser and 8-bit AA rasterizer: ::lh_font_ttf_t.
 *
 * Pure data core without OS or file I/O dependencies. Parses in-memory TTF
 * bytes (`head`, `maxp`, `hhea`, `hmtx`, `loca`, `glyf`, `cmap`), looks up
 * Unicode code points, rasterizes quadratic Bezier glyph outlines into 8-bit
 * coverage masks (::lh_draw_mask_t), and populates an ::lh_font_t inside a
 * caller-supplied ::lh_memory_arena_t.
 */

#ifndef LH_FONT_TTF_H
#define LH_FONT_TTF_H

#include <lh/core/font.h>
#include <lh/core/font/ttf/fields.h>
#include <lh/core/memory/arena.h>

/**
 * @struct lh_font_ttf
 * @brief Parsed non-owning TrueType font directory and vertical metrics.
 */
struct lh_font_ttf
{
    /** Members: ::lh_font_ttf_fields. */
    lh_font_ttf_fields(const lh_byte_t *, lh_usize_t, lh_u16_t, lh_s16_t);
};

/** @copybrief lh_font_ttf */
typedef struct lh_font_ttf lh_font_ttf_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Non-owned TTF byte buffer of @p self. */
const lh_byte_t *
lh_font_ttf_get_data(const lh_font_ttf_t *self);

/** @brief Store non-owned TTF byte buffer of @p self. */
lh_void
lh_font_ttf_set_data(lh_font_ttf_t *self, const lh_byte_t *data);

/** @brief Byte length of @p self. */
lh_usize_t
lh_font_ttf_get_size(const lh_font_ttf_t *self);

/** @brief Store byte length of @p self. */
lh_void
lh_font_ttf_set_size(lh_font_ttf_t *self, lh_usize_t size);

/** @brief Byte offset of the `cmap` table. */
lh_usize_t
lh_font_ttf_get_cmap_offset(const lh_font_ttf_t *self);

/** @brief Store byte offset of the `cmap` table. */
lh_void
lh_font_ttf_set_cmap_offset(lh_font_ttf_t *self, lh_usize_t cmap_offset);

/** @brief Byte length of the `cmap` table. */
lh_usize_t
lh_font_ttf_get_cmap_length(const lh_font_ttf_t *self);

/** @brief Store byte length of the `cmap` table. */
lh_void
lh_font_ttf_set_cmap_length(lh_font_ttf_t *self, lh_usize_t cmap_length);

/** @brief Byte offset of the `hmtx` table. */
lh_usize_t
lh_font_ttf_get_hmtx_offset(const lh_font_ttf_t *self);

/** @brief Store byte offset of the `hmtx` table. */
lh_void
lh_font_ttf_set_hmtx_offset(lh_font_ttf_t *self, lh_usize_t hmtx_offset);

/** @brief Byte length of the `hmtx` table. */
lh_usize_t
lh_font_ttf_get_hmtx_length(const lh_font_ttf_t *self);

/** @brief Store byte length of the `hmtx` table. */
lh_void
lh_font_ttf_set_hmtx_length(lh_font_ttf_t *self, lh_usize_t hmtx_length);

/** @brief Byte offset of the `loca` table. */
lh_usize_t
lh_font_ttf_get_loca_offset(const lh_font_ttf_t *self);

/** @brief Store byte offset of the `loca` table. */
lh_void
lh_font_ttf_set_loca_offset(lh_font_ttf_t *self, lh_usize_t loca_offset);

/** @brief Byte length of the `loca` table. */
lh_usize_t
lh_font_ttf_get_loca_length(const lh_font_ttf_t *self);

/** @brief Store byte length of the `loca` table. */
lh_void
lh_font_ttf_set_loca_length(lh_font_ttf_t *self, lh_usize_t loca_length);

/** @brief Byte offset of the `glyf` table. */
lh_usize_t
lh_font_ttf_get_glyf_offset(const lh_font_ttf_t *self);

/** @brief Store byte offset of the `glyf` table. */
lh_void
lh_font_ttf_set_glyf_offset(lh_font_ttf_t *self, lh_usize_t glyf_offset);

/** @brief Byte length of the `glyf` table. */
lh_usize_t
lh_font_ttf_get_glyf_length(const lh_font_ttf_t *self);

/** @brief Store byte length of the `glyf` table. */
lh_void
lh_font_ttf_set_glyf_length(lh_font_ttf_t *self, lh_usize_t glyf_length);

/** @brief Design units per EM (`head.unitsPerEm`). */
lh_u16_t
lh_font_ttf_get_units_per_em(const lh_font_ttf_t *self);

/** @brief Store design units per EM. */
lh_void
lh_font_ttf_set_units_per_em(lh_font_ttf_t *self, lh_u16_t units_per_em);

/** @brief Typographic ascent in font units (`hhea.ascent`). */
lh_s16_t
lh_font_ttf_get_ascent(const lh_font_ttf_t *self);

/** @brief Store typographic ascent in font units. */
lh_void
lh_font_ttf_set_ascent(lh_font_ttf_t *self, lh_s16_t ascent);

/** @brief Typographic descent in font units (`hhea.descent`). */
lh_s16_t
lh_font_ttf_get_descent(const lh_font_ttf_t *self);

/** @brief Store typographic descent in font units. */
lh_void
lh_font_ttf_set_descent(lh_font_ttf_t *self, lh_s16_t descent);

/** @brief Line gap in font units (`hhea.lineGap`). */
lh_s16_t
lh_font_ttf_get_line_gap(const lh_font_ttf_t *self);

/** @brief Store line gap in font units. */
lh_void
lh_font_ttf_set_line_gap(lh_font_ttf_t *self, lh_s16_t line_gap);

/** @brief Total glyph count (`maxp.numGlyphs`). */
lh_u16_t
lh_font_ttf_get_num_glyphs(const lh_font_ttf_t *self);

/** @brief Store total glyph count. */
lh_void
lh_font_ttf_set_num_glyphs(lh_font_ttf_t *self, lh_u16_t num_glyphs);

/** @brief Number of long horizontal metrics (`hhea.numberOfHMetrics`). */
lh_u16_t
lh_font_ttf_get_num_hmetrics(const lh_font_ttf_t *self);

/** @brief Store number of long horizontal metrics. */
lh_void
lh_font_ttf_set_num_hmetrics(lh_font_ttf_t *self, lh_u16_t num_hmetrics);

/** @brief `head.indexToLocFormat` (`0` = 16-bit/2, `1` = 32-bit). */
lh_s16_t
lh_font_ttf_get_index_to_loc_format(const lh_font_ttf_t *self);

/** @brief Store `head.indexToLocFormat`. */
lh_void
lh_font_ttf_set_index_to_loc_format(lh_font_ttf_t *self, lh_s16_t index_to_loc_format);

/**
 * @brief Locate an SFNT table by its 4-byte big-endian @p tag.
 *
 * @return ::lh_bool_true when found and within @p size; ::lh_bool_false otherwise.
 */
lh_bool_t
lh_font_ttf_try_find_table(const lh_byte_t *data, lh_usize_t size, lh_u32_t tag,
                           lh_usize_t *out_offset, lh_usize_t *out_length);

/**
 * @brief Parse an in-memory TTF file into @p self.
 *
 * Validates the SFNT header and required tables (`head`, `maxp`, `hhea`,
 * `hmtx`, `loca`, `glyf`, `cmap`). Does not copy @p data.
 */
lh_bool_t
lh_font_ttf_try_init(lh_font_ttf_t *self, const lh_byte_t *data, lh_usize_t size);

/**
 * @brief Map Unicode code point @p code to its TTF glyph index via `cmap`.
 *
 * Supports Format 4 (BMP) and Format 12 (UCS-4) Unicode subtables.
 */
lh_bool_t
lh_font_ttf_try_find_glyph(const lh_font_ttf_t *self, lh_u32_t code, lh_u16_t *out_glyph_id);

/**
 * @brief Read horizontal advance width and left side bearing in font units.
 */
lh_bool_t
lh_font_ttf_try_get_hmetrics(const lh_font_ttf_t *self, lh_u16_t glyph_id, lh_s16_t *out_advance,
                             lh_s16_t *out_lsb);

/**
 * @brief Rasterize @p glyph_id at @p pixel_height into 8-bit coverage @p out_mask.
 *
 * Allocates pixel bytes inside @p arena (1-byte tight stride) and populates
 * @p out_glyph (`left`, `top`, `advance` in pixels). Empty glyphs (such as space)
 * succeed with a `0 x 0` mask and valid `advance`.
 * Borrow temporary storage from the separate, non-overlapping @p scratch
 * arena; its allocation state is unchanged, and no output refers to it.
 * 48 KiB permits the full supported outline capacity; smaller scratch arenas
 * reduce the number of edges available. Returns false if storage is insufficient,
 * the glyph is invalid or composite expansion exceeds its depth/work bounds.
 */
lh_bool_t
lh_font_ttf_try_rasterize_glyph(const lh_font_ttf_t *self, lh_u16_t glyph_id, lh_s32_t pixel_height,
                                lh_memory_arena_t *arena, const lh_memory_arena_t *scratch,
                                lh_font_glyph_t *out_glyph, lh_draw_mask_t *out_mask);

/**
 * @brief Build a complete ::lh_font_t for @p ranges at @p pixel_height in @p arena.
 *
 * Allocates a normalized copy of @p ranges (assigning sequential `base` offsets),
 * the parallel ::lh_font_glyph_t and ::lh_draw_mask_t arrays, and all glyph
 * coverage buffers inside @p arena. Reuses @p scratch for each glyph with
 * the same requirements as ::lh_font_ttf_try_rasterize_glyph.
 */
lh_bool_t
lh_font_ttf_try_build_font(const lh_font_ttf_t *self, lh_s32_t pixel_height,
                           const lh_font_range_t *ranges, lh_usize_t range_count,
                           lh_memory_arena_t *arena, const lh_memory_arena_t *scratch,
                           lh_font_t *out_font);

LH_COMPILER_EXTERN_C_END

#endif /* LH_FONT_TTF_H */
