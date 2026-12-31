/**
 * @file fields.h
 * @brief Member fields of ::lh_zip_entry_t.
 */

#ifndef LH_ZIP_ENTRY_FIELDS_H
#define LH_ZIP_ENTRY_FIELDS_H

/**
 * @def lh_zip_entry_fields(name_type, method_type, crc_type, size_type, offset_type, data_type,
 *                          flag_type)
 * @brief Everything a ZIP archive records about one member.
 *
 * `name` and `data` are views into the archive the member was read from, so an
 * entry owns nothing. `method` is the raw 16-bit code; the two codes this
 * library knows are in `lh/core/zip/method.h`. `local_offset` is where the
 * member's local file header stands. `needs_descriptor` says that the sizes and
 * the CRC-32 were not in the record this entry came from and follow the data in
 * a data descriptor, so the values read from the record are not authoritative.
 *
 * @param name_type Type of `name` (::lh_str_view_t).
 * @param method_type Type of `method` (::lh_u16_t).
 * @param crc_type Type of `crc` (::lh_u32_t).
 * @param size_type Type of `compressed_size` and `uncompressed_size` (::lh_usize_t).
 * @param offset_type Type of `local_offset` (::lh_usize_t).
 * @param data_type Type of `data` (::lh_memory_view_t).
 * @param flag_type Type of `needs_descriptor` (::lh_bool_t).
 */
#define lh_zip_entry_fields(name_type, method_type, crc_type, size_type, offset_type, data_type,   \
                            flag_type)                                                             \
    name_type name;                                                                                \
    method_type method;                                                                            \
    crc_type crc;                                                                                  \
    size_type compressed_size;                                                                     \
    size_type uncompressed_size;                                                                   \
    offset_type local_offset;                                                                      \
    data_type data;                                                                                \
    flag_type needs_descriptor

#endif /* LH_ZIP_ENTRY_FIELDS_H */
