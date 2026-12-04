/**
 * @file fields.h
 * @brief Member fields of ::lh_zip_eocd_t.
 */

#ifndef LH_ZIP_EOCD_FIELDS_H
#define LH_ZIP_EOCD_FIELDS_H

/**
 * @def lh_zip_eocd_fields(offset_type, entries_type, size_type)
 * @brief Where the end of central directory record is, and what it says about
 *        the central directory.
 *
 * `offset` is the record's own position in the archive, `entries` how many
 * records the central directory holds, `directory_size` its length in bytes and
 * `directory_offset` where it starts.
 *
 * @param offset_type Type of `offset` (::lh_usize_t).
 * @param entries_type Type of `entries` (::lh_u16_t).
 * @param size_type Type of `directory_size` and `directory_offset` (::lh_u32_t).
 */
#define lh_zip_eocd_fields(offset_type, entries_type, size_type)                                   \
    offset_type offset;                                                                            \
    entries_type entries;                                                                          \
    size_type directory_size;                                                                      \
    size_type directory_offset

#endif /* LH_ZIP_EOCD_FIELDS_H */
