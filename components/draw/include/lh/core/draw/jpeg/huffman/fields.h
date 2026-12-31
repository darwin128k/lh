/**
 * @file fields.h
 * @brief Members of ::lh_draw_jpeg_huffman_t.
 */

#ifndef LH_DRAW_JPEG_HUFFMAN_FIELDS_H
#define LH_DRAW_JPEG_HUFFMAN_FIELDS_H

/**
 * @def lh_draw_jpeg_huffman_fields
 * @brief Fast 8-bit LUT and canonical 16-bit fallback tables for JPEG Huffman decoding.
 */
#define lh_draw_jpeg_huffman_fields(byte_type, u16_type, s32_type, bool_type)                      \
    byte_type fast_sym[256];                                                                       \
    byte_type fast_len[256];                                                                       \
    s32_type maxcode[18];                                                                          \
    s32_type valoffset[17];                                                                        \
    u16_type code[256];                                                                            \
    byte_type size[257];                                                                           \
    byte_type symbols[256];                                                                        \
    bool_type valid

#endif /* LH_DRAW_JPEG_HUFFMAN_FIELDS_H */
