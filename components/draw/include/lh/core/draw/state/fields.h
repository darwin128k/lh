/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_state_t.
 */

#ifndef LH_DRAW_STATE_FIELDS_H
#define LH_DRAW_STATE_FIELDS_H

#include <lh/core/library/fallback.h>

/**
 * @def LH_DRAW_STATE_CLIP_DEPTH
 * @brief The most clips one state keeps open at once:
 *        ::LH_LIBRARY_OPTION_DRAW_CLIP_DEPTH (CMake, default 16).
 *
 * It sizes the state (and so the canvas and the machine) only; the stored
 * list does not depend on it. A list that opens more clips than a player's
 * depth is refused by that player. `+ 0U` makes it unsigned, like the counts
 * it is compared with.
 */
#define LH_DRAW_STATE_CLIP_DEPTH (LH_LIBRARY_OPTION_DRAW_CLIP_DEPTH + 0U)

/**
 * @def lh_draw_state_fields
 * @brief Where drawing goes at one point of a list:
 *
 * - `origin` — the sum of the translates so far;
 * - `clips` — the open clips in list coordinates, the latest last; each is
 *   already cut by the clips before it;
 * - `clip_depth` — how many of `clips` are open.
 *
 * @param point_type ::lh_math_point_t.
 * @param rect_type  ::lh_math_rect_t.
 * @param size_type  ::lh_usize_t.
 */
#define lh_draw_state_fields(point_type, rect_type, size_type)                                     \
    point_type origin;                                                                             \
    rect_type clips[LH_DRAW_STATE_CLIP_DEPTH];                                                     \
    size_type clip_depth

#endif /* LH_DRAW_STATE_FIELDS_H */
