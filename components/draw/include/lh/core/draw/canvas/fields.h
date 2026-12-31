/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_canvas_t.
 */

#ifndef LH_DRAW_CANVAS_FIELDS_H
#define LH_DRAW_CANVAS_FIELDS_H

/**
 * @def lh_draw_canvas_fields
 * @brief The recording state of one canvas:
 *
 * - `target` — the byte array the list is written to, not owned;
 * - `chunk_begin` — where the header of the open chunk starts in `target`;
 * - `open` — whether a chunk is open;
 * - `flags` — the flags of the open chunk;
 * - `ink` — what the open chunk has touched so far, in list coordinates;
 * - `state` — the translate and the open clips recorded so far.
 *
 * @param array_type ::lh_array_t.
 * @param size_type  ::lh_usize_t.
 * @param bool_type  ::lh_bool_t.
 * @param flags_type ::lh_draw_chunk_flags_t.
 * @param rect_type  ::lh_math_rect_t.
 * @param state_type ::lh_draw_state_t.
 */
#define lh_draw_canvas_fields(array_type, size_type, bool_type, flags_type, rect_type, state_type) \
    array_type *target;                                                                            \
    size_type chunk_begin;                                                                         \
    bool_type open;                                                                                \
    flags_type flags;                                                                              \
    rect_type ink;                                                                                 \
    state_type state

#endif /* LH_DRAW_CANVAS_FIELDS_H */
