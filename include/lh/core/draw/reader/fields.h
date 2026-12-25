/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_reader_t.
 */

#ifndef LH_DRAW_READER_FIELDS_H
#define LH_DRAW_READER_FIELDS_H

/**
 * @def lh_draw_reader_fields
 * @brief Borrowed VM program/counter and the drawing chunk's exclusive end.
 */
#define lh_draw_reader_fields(vm_type, size_type)                                                  \
    vm_type vm;                                                                                    \
    size_type chunk_end

#endif /* LH_DRAW_READER_FIELDS_H */
