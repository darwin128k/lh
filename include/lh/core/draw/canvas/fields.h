/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_canvas_t.
 */

#ifndef LH_DRAW_CANVAS_FIELDS_H
#define LH_DRAW_CANVAS_FIELDS_H

#include <lh/core/library/fallback.h>

/**
 * @def LH_DRAW_CANVAS_CLIP_DEPTH
 * @brief The most clips a canvas keeps open at once:
 *        ::LH_LIBRARY_OPTION_DRAW_CANVAS_CLIP_DEPTH (CMake, default 16).
 *
 * It sizes the canvas only; the stored list does not depend on it. `+ 0U`
 * makes it unsigned, like the counts it is compared with.
 */
#define LH_DRAW_CANVAS_CLIP_DEPTH (LH_LIBRARY_OPTION_DRAW_CANVAS_CLIP_DEPTH + 0U)

/**
 * @def lh_draw_canvas_fields
 * @brief The recording state of one canvas:
 *
 * - `target` — the byte array the list is written to, not owned;
 * - `chunk_begin` — where the header of the open chunk starts in `target`;
 * - `open` — whether a chunk is open;
 * - `flags` — the flags of the open chunk;
 * - `origin` — the sum of the translates recorded so far;
 * - `ink` — what the open chunk has touched so far, in list coordinates;
 * - `clips` — the open clips in list coordinates, the latest last;
 * - `clip_depth` — how many of `clips` are open.
 *
 * @param array_type ::lh_array_t.
 * @param size_type  ::lh_usize_t.
 * @param bool_type  ::lh_bool_t.
 * @param flags_type ::lh_draw_chunk_flags_t.
 * @param point_type ::lh_math_point_t.
 * @param rect_type  ::lh_math_rect_t.
 */
#define lh_draw_canvas_fields(array_type, size_type, bool_type, flags_type, point_type, rect_type) \
    array_type *target;                                                                            \
    size_type chunk_begin;                                                                         \
    bool_type open;                                                                                \
    flags_type flags;                                                                              \
    point_type origin;                                                                             \
    rect_type ink;                                                                                 \
    rect_type clips[LH_DRAW_CANVAS_CLIP_DEPTH];                                                    \
    size_type clip_depth

#endif /* LH_DRAW_CANVAS_FIELDS_H */
