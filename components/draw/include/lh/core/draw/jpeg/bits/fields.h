/**
 * @file fields.h
 * @brief Members of ::lh_draw_jpeg_bits_t.
 */

#ifndef LH_DRAW_JPEG_BITS_FIELDS_H
#define LH_DRAW_JPEG_BITS_FIELDS_H

/**
 * @def lh_draw_jpeg_bits_fields
 * @brief Borrowed byte stream, MSB-first bit accumulator, and marker state.
 */
#define lh_draw_jpeg_bits_fields(byte_type, size_type, u32_type, u8_type, bool_type)               \
    const byte_type *data;                                                                         \
    size_type size;                                                                                \
    size_type pos;                                                                                 \
    u32_type buf;                                                                                  \
    u8_type count;                                                                                 \
    u8_type marker;                                                                                \
    bool_type has_marker

#endif /* LH_DRAW_JPEG_BITS_FIELDS_H */
