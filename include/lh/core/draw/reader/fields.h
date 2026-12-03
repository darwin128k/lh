/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_reader_t.
 */

#ifndef LH_DRAW_READER_FIELDS_H
#define LH_DRAW_READER_FIELDS_H

/**
 * @def lh_draw_reader_fields
 * @brief Where one reader stands in a display list:
 *
 * - `data` — the stored list, not owned;
 * - `size` — bytes of the list;
 * - `offset` — where the next command starts;
 * - `chunk_end` — where the current chunk ends and the next header starts.
 *
 * @param data_type ::lh_byte_t.
 * @param size_type ::lh_usize_t.
 */
#define lh_draw_reader_fields(data_type, size_type)                                                \
    const data_type *data;                                                                         \
    size_type size;                                                                                \
    size_type offset;                                                                              \
    size_type chunk_end

#endif /* LH_DRAW_READER_FIELDS_H */
