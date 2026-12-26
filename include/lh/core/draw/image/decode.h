/**
 * @file decode.h
 * @brief Unified format detection, probe, and RGBA8888 decode over BMP, PNG, and JPEG.
 */

#ifndef LH_DRAW_IMAGE_DECODE_H
#define LH_DRAW_IMAGE_DECODE_H

#include <lh/core/bool.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/draw/image/format.h>
#include <lh/core/size.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Detect encoded image format from leading signature bytes. */
lh_draw_image_format_t
lh_draw_image_detect_format(const lh_byte_t *data, lh_usize_t size);

/**
 * @brief Detect format and validate header dimensions without decoding pixels.
 * @return ::lh_bool_true on recognized valid header, ::lh_bool_false otherwise.
 */
lh_bool_t
lh_draw_image_try_probe_any(const lh_byte_t *data, lh_usize_t size,
                            lh_draw_image_format_t *out_format, lh_u32_t *out_width,
                            lh_u32_t *out_height);

/**
 * @brief Detect format and decode BMP, PNG, or baseline JPEG into straight-alpha RGBA8888.
 * @return ::lh_bool_true on success, ::lh_bool_false on unknown/invalid image or small buffer.
 */
lh_bool_t
lh_draw_image_try_decode_any(const lh_byte_t *data, lh_usize_t size, lh_byte_t *out_rgba,
                             lh_usize_t out_capacity, lh_draw_image_format_t *out_format,
                             lh_u32_t *out_width, lh_u32_t *out_height);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_IMAGE_DECODE_H */
