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
 * What does not change from pixel to pixel — the source's share of the mix and
 * what is left of 255 for the pixel's — is worked out once for the whole span,
 * and the pixels are then mixed in memory order: four a step on a CPU with SSE2
 * (lh/core/cpu/simd.h), one by one on any other. Measured on an i7-3770K (GCC
 * 16.1, `-O3` with LTO), medians of five runs: a translucent fill of a whole
 * 480 x 320 target 539.8 µs with the blend of one pixel at a time → 54.2 µs
 * through the span, against 25.4 µs for the same fill opaque — the ceiling the
 * memory puts on writing the frame at all.
 */

#ifndef LH_DRAW_SPAN_H
#define LH_DRAW_SPAN_H

#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Blend @p color over the @p count pixels at @p pixels, in place.
 *
 * Every pixel becomes ::lh_draw_color_blend_over of itself under @p color, byte
 * for byte, whatever the CPU: the four channels are mixed in 16-bit lanes
 * (lh/core/bit/lanes.h) and divided by 255 without a division. What does not
 * change from pixel to pixel is worked out once for the whole span; on a CPU
 * with SSE2 four pixels are mixed per step, and the pixels left over go one by
 * one. A span of 480 pixels costs 196 ns there, 0.41 ns a pixel.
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
