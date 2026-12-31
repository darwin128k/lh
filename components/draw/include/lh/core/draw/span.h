/**
 * @file span.h
 * @brief A span of packed pixels in memory, and the blend of one colour over it.
 *
 * A span is a run of pixels side by side in a pixel buffer, four bytes R, G, B, A
 * each (lh/core/draw/color.h) and nothing between them: one row of a
 * ::lh_draw_target_t, or any run of pixels a caller holds. It is the unit the
 * reference rasterizer draws into — an opaque colour writes its bytes through
 * the memory kernels, a translucent one blends over them, and
 * ::lh_draw_span_blend is that blend for a whole span at once.
 *
 * The span owns nothing: the pixels are the caller's and must outlive the call.
 * Nothing here knows about rows, strides or targets;
 * ::lh_draw_target_blend_span finds the first pixel of a row and hands the run
 * over.
 *
 * Opaque destinations retain the 16-bit lane fast path, four pixels per SSE2
 * step. A translucent destination is normalized by the resulting coverage
 * using the same scalar source-over kernel as an individual pixel.
 */

#ifndef LH_DRAW_SPAN_H
#define LH_DRAW_SPAN_H

#include <lh/core/bool.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Blend a color into a span, optionally skipping destination-alpha checks.
 *
 * When @p dst_opaque is true, the caller guarantees that every destination
 * pixel has alpha 255; no per-pixel alpha scan is needed. When false, the
 * function handles arbitrary straight RGBA pixels. The result is identical
 * for opaque destinations in either mode.
 */
lh_void
lh_draw_span_blend_with_opaque_destination(lh_byte_ptr pixels, lh_usize_t count, lh_u32_t color,
                                           lh_bool_t dst_opaque);

/**
 * @brief Blend @p color over the @p count pixels at @p pixels, in place.
 *
 * Every pixel becomes ::lh_draw_color_blend_over of itself under @p color, byte
 * for byte, whatever the CPU. Opaque destinations use division-free 16-bit
 * lanes; groups containing translucent pixels use the general color kernel.
 * Opaque source colors use the memory pattern kernel.
 *
 * @param pixels First byte of the first pixel; `count * ::LH_DRAW_COLOR_PACKED_SIZE`
 *               bytes must be readable and writable. Not checked — the fast form.
 * @param count  Pixels to blend; 0 does nothing.
 * @param color  Colour to draw. An opaque one leaves the pixels holding its own
 *               bytes, a transparent one leaves them as they were.
 */
lh_void
lh_draw_span_blend(lh_byte_ptr pixels, lh_usize_t count, lh_u32_t color);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_SPAN_H */
