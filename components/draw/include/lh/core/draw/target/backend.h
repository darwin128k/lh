/**
 * @file backend.h
 * @brief The memory target as a backend of the machine.
 *
 * Fills an ::lh_draw_backend_t with the target's own calls, so the machine
 * (lh/core/draw/machine.h) plays a display list into a pixel buffer: the
 * reference backend. The context of the table is the ::lh_draw_target_t.
 *
 * The target needs no `begin` and no `end`: a frame is the pixels left in the
 * buffer, and showing them is the host's.
 */

#ifndef LH_DRAW_TARGET_BACKEND_H
#define LH_DRAW_TARGET_BACKEND_H

#include <lh/core/draw/backend.h>
#include <lh/core/draw/target.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The `fill_rect` slot over a target: ::lh_draw_target_fill_rect.
 *
 * Matches ::lh_draw_backend_fill_rect_fn.
 *
 * @param context The ::lh_draw_target_t; must not be null.
 * @param rect    Rectangle to fill.
 * @param color   `0xRRGGBBAA`.
 */
lh_void
lh_draw_target_backend_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color);

/**
 * @brief The `blit` slot over a target: composite an image rectangle.
 *
 * Matches ::lh_draw_backend_blit_fn. The target is the context; pixels are
 * clipped to its bounds and composited with ::lh_draw_target_fill_rect.
 *
 * @param context The ::lh_draw_target_t; must not be null.
 * @param image   Image with packed RGBA pixels.
 * @param src     Source rectangle in image coordinates.
 * @param dst     Matching destination rectangle in target coordinates.
 */
lh_void
lh_draw_target_backend_blit(lh_ptr context, const lh_draw_image_t *image, const lh_math_rect_t *src,
                            const lh_math_rect_t *dst);

/**
 * @brief The `blit_mask` slot over a target: composite an 8-bit coverage mask
 *        with @p color.
 *
 * Matches ::lh_draw_backend_blit_mask_fn. The target is the context; pixels are
 * clipped to its bounds, coverage modulates the alpha of @p color, and
 * non-zero pixels are composited with ::lh_draw_target_fill_rect.
 *
 * @param context The ::lh_draw_target_t; must not be null.
 * @param mask    8-bit coverage mask (`0..255` per pixel).
 * @param src     Source rectangle in mask coordinates.
 * @param dst     Matching destination rectangle in target coordinates.
 * @param color   Tint colour `0xRRGGBBAA`.
 */
lh_void
lh_draw_target_backend_blit_mask(lh_ptr context, const lh_draw_mask_t *mask,
                                 const lh_math_rect_t *src, const lh_math_rect_t *dst,
                                 lh_u32_t color);

/**
 * @brief The `fill_round` slot over a target: integer rounded-rectangle fill
 *        clipped to @p clip.
 */
lh_void
lh_draw_target_backend_fill_round(lh_ptr context, const lh_math_rect_t *rect,
                                  const lh_math_rect_t *clip, lh_u16_t radius, lh_u32_t color);

/**
 * @brief Anti-aliased `fill_round` slot over a target: integer sub-pixel
 *        coverage along rounded corners, clipped to @p clip.
 */
lh_void
lh_draw_target_backend_fill_round_aa(lh_ptr context, const lh_math_rect_t *rect,
                                     const lh_math_rect_t *clip, lh_u16_t radius, lh_u32_t color);

/**
 * @brief The `border` slot over a target: draw a rectangular border of
 *        @p thickness pixels inside @p rect, clipped to @p clip.
 */
lh_void
lh_draw_target_backend_border(lh_ptr context, const lh_math_rect_t *rect,
                              const lh_math_rect_t *clip, lh_u16_t thickness, lh_u32_t color);

/**
 * @brief Fill @p backend with the target's slots: `fill_rect`, `blit`,
 *        `blit_mask`, `fill_round`, `border`, no `begin`, no `end`.
 *
 * Pass the ::lh_draw_target_t as the context when binding the machine
 * (::lh_draw_machine_init).
 */
lh_void
lh_draw_target_backend_init(lh_draw_backend_t *backend);

/**
 * @brief Like ::lh_draw_target_backend_init, but installs
 *        ::lh_draw_target_backend_fill_round_aa for anti-aliased corners.
 */
lh_void
lh_draw_target_backend_init_aa(lh_draw_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_TARGET_BACKEND_H */
