/**
 * @file fields.h
 * @brief Members of ::lh_md_inline_t.
 */

#ifndef LH_MD_INLINE_FIELDS_H
#define LH_MD_INLINE_FIELDS_H

/**
 * @def lh_md_inline_fields
 * @brief Kind, source byte range `[start, end)`, inner content view, and
 *        optional target URL view (for links and images).
 */
#define lh_md_inline_fields(kind_type, size_type, view_type)                                       \
    kind_type kind;                                                                                \
    size_type start;                                                                               \
    size_type end;                                                                                 \
    view_type content;                                                                             \
    view_type target

#endif /* LH_MD_INLINE_FIELDS_H */
