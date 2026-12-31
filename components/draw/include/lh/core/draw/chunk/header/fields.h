/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_chunk_header_t.
 */

#ifndef LH_DRAW_CHUNK_HEADER_FIELDS_H
#define LH_DRAW_CHUNK_HEADER_FIELDS_H

/**
 * @def lh_draw_chunk_header_fields
 * @brief The header in front of one chunk of commands:
 *
 * - `size` — bytes of the commands after the header;
 * - `ink` — the rectangle the commands can touch, in list coordinates;
 * - `flags` — ::lh_draw_chunk_flags_t.
 *
 * @param size_type  ::lh_u16_t.
 * @param rect_type  ::lh_math_rect_t.
 * @param flags_type ::lh_draw_chunk_flags_t.
 */
#define lh_draw_chunk_header_fields(size_type, rect_type, flags_type)                              \
    size_type size;                                                                                \
    rect_type ink;                                                                                 \
    flags_type flags

#endif /* LH_DRAW_CHUNK_HEADER_FIELDS_H */
