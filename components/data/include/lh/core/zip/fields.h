/**
 * @file fields.h
 * @brief Member fields of ::lh_zip_t.
 */

#ifndef LH_ZIP_FIELDS_H
#define LH_ZIP_FIELDS_H

/**
 * @def lh_zip_fields(archive_type, layout_type, size_type)
 * @brief What ::lh_zip_t walks and how far it has got.
 *
 * `archive` is the whole archive as borrowed bytes, `layout` which of the two
 * record chains is being read, `cursor` the offset of the next record and
 * `remaining` how many central directory records are still unread — always zero
 * for the local file header layout, which does not know how many members there
 * are.
 *
 * @param archive_type Type of `archive` (::lh_memory_view_t).
 * @param layout_type Type of `layout` (::lh_zip_layout_t).
 * @param size_type Type of `cursor` and `remaining` (::lh_usize_t).
 */
#define lh_zip_fields(archive_type, layout_type, size_type)                                        \
    archive_type archive;                                                                          \
    layout_type layout;                                                                            \
    size_type cursor;                                                                              \
    size_type remaining

#endif /* LH_ZIP_FIELDS_H */
