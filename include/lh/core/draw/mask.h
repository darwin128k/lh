/**
 * @file mask.h
 * @brief A non-owning 8-bit coverage mask: ::lh_draw_mask_t.
 *
 * Each pixel is one byte of coverage (`0` = transparent, `255` = full
 * coverage), laid out top-down with a row stride. Used by `blit_mask`
 * (lh/core/draw/command.h) to composite glyph or shape masks with a
 * caller-chosen colour without duplicating the pixel data per colour.
 */

#ifndef LH_DRAW_MASK_H
#define LH_DRAW_MASK_H

#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/draw/mask/fields.h>
#include <lh/core/size.h>

/**
 * @struct lh_draw_mask
 * @brief Top-down 8-bit coverage values and their layout.
 */
struct lh_draw_mask
{
    /** Members: ::lh_draw_mask_fields. */
    lh_draw_mask_fields(const lh_byte_t *, lh_u32_t, lh_u32_t, lh_usize_t);
};

/** @copybrief lh_draw_mask */
typedef struct lh_draw_mask lh_draw_mask_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The first byte of the mask's non-owned coverage storage. */
const lh_byte_t *
lh_draw_mask_get_pixels(const lh_draw_mask_t *self);

/** @brief Store the first byte of the mask's non-owned coverage storage. */
void
lh_draw_mask_set_pixels(lh_draw_mask_t *self, const lh_byte_t *pixels);

/** @brief The mask width in pixels. */
lh_u32_t
lh_draw_mask_get_width(const lh_draw_mask_t *self);

/** @brief Store the mask width in pixels. */
void
lh_draw_mask_set_width(lh_draw_mask_t *self, lh_u32_t width);

/** @brief The mask height in pixels. */
lh_u32_t
lh_draw_mask_get_height(const lh_draw_mask_t *self);

/** @brief Store the mask height in pixels. */
void
lh_draw_mask_set_height(lh_draw_mask_t *self, lh_u32_t height);

/** @brief The number of bytes from one mask row to the next. */
lh_usize_t
lh_draw_mask_get_stride(const lh_draw_mask_t *self);

/** @brief Store the number of bytes from one mask row to the next. */
void
lh_draw_mask_set_stride(lh_draw_mask_t *self, lh_usize_t stride);

/**
 * @brief Initialize @p self with a non-owning 8-bit coverage mask.
 *
 * @param self   Mask value to initialize.
 * @param pixels Top-down rows of one-byte coverage values (`0..255`); copied
 *               only as a pointer and not owned.
 * @param width  Width in pixels.
 * @param height Height in pixels.
 * @param stride Bytes in each row, including any padding.
 */
void
lh_draw_mask_init(lh_draw_mask_t *self, const lh_byte_t *pixels, lh_u32_t width, lh_u32_t height,
                  lh_usize_t stride);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_MASK_H */
