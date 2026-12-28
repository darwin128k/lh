/**
 * @file fields.h
 * @brief Members of ::lh_md_block_t.
 */

#ifndef LH_MD_BLOCK_FIELDS_H
#define LH_MD_BLOCK_FIELDS_H

/**
 * @def lh_md_block_fields
 * @brief Kind, source byte range `[start, end)`, inner content view,
 *        auxiliary info view (e.g. code fence language), heading level, and
 *        ordered-list flag.
 */
#define lh_md_block_fields(kind_type, size_type, view_type, u8_type, bool_type)                    \
    kind_type kind;                                                                                \
    size_type start;                                                                               \
    size_type end;                                                                                 \
    view_type content;                                                                             \
    view_type info;                                                                                \
    u8_type level;                                                                                 \
    bool_type ordered

#endif /* LH_MD_BLOCK_FIELDS_H */
