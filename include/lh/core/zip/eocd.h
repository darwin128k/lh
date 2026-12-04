/**
 * @file eocd.h
 * @brief The end of central directory record of a ZIP archive (::lh_zip_eocd_t).
 *
 * The record is the last thing in a complete archive: 22 fixed bytes and a
 * comment of up to 65535 bytes. Because the comment may hold anything, the
 * signature is searched for from the end of the archive, and a candidate only
 * counts when the comment length it carries accounts for exactly the bytes that
 * follow it.
 *
 * A record owns nothing — it is four numbers. ::lh_zip_eocd_try_find reads them
 * out of a borrowed archive view, and ::lh_zip_t uses them to place its central
 * directory walk.
 */

#ifndef LH_ZIP_EOCD_H
#define LH_ZIP_EOCD_H

#include <lh/core/memory/view.h>
#include <lh/core/zip/eocd/fields.h>

/**
 * @struct lh_zip_eocd
 * @brief Where the end of central directory record is, and what it says about
 *        the central directory. Fields via ::lh_zip_eocd_fields.
 */
struct lh_zip_eocd
{
    /** Members: ::lh_zip_eocd_fields. */
    lh_zip_eocd_fields(lh_usize_t, lh_u16_t, lh_u32_t);
};
/** @copybrief lh_zip_eocd */
typedef struct lh_zip_eocd lh_zip_eocd_t;

/* -- accessors: level 1 ---------------------------------------------------- */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Offset of the record from the beginning of the archive.
 * @param self Record to read.
 * @return Stored offset in bytes.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_zip_eocd_get_offset(const lh_zip_eocd_t *self);

/**
 * @brief Store @p offset as the record's own offset in the archive.
 * @param self Record to update.
 * @param offset New offset in bytes.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_eocd_set_offset(lh_zip_eocd_t *self, lh_usize_t offset);

/**
 * @brief Number of records the central directory holds.
 * @param self Record to read.
 * @return Stored record count, as the 16-bit field of the format.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_u16_t
lh_zip_eocd_get_entries(const lh_zip_eocd_t *self);

/**
 * @brief Store @p entries as the number of central directory records.
 * @param self Record to update.
 * @param entries New record count.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_eocd_set_entries(lh_zip_eocd_t *self, lh_u16_t entries);

/**
 * @brief Size of the central directory in bytes.
 * @param self Record to read.
 * @return Stored size, as the 32-bit field of the format.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_u32_t
lh_zip_eocd_get_directory_size(const lh_zip_eocd_t *self);

/**
 * @brief Store @p directory_size as the size of the central directory.
 * @param self Record to update.
 * @param directory_size New size in bytes.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_eocd_set_directory_size(lh_zip_eocd_t *self, lh_u32_t directory_size);

/**
 * @brief Offset of the central directory from the beginning of the archive.
 * @param self Record to read.
 * @return Stored offset, as the 32-bit field of the format.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_u32_t
lh_zip_eocd_get_directory_offset(const lh_zip_eocd_t *self);

/**
 * @brief Store @p directory_offset as the offset of the central directory.
 * @param self Record to update.
 * @param directory_offset New offset in bytes.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_eocd_set_directory_offset(lh_zip_eocd_t *self, lh_u32_t directory_offset);

/* -- accessors: level 2 ---------------------------------------------------- */

/**
 * @brief Store every field of @p self in one go.
 *
 * The root the other setters and ::lh_zip_eocd_try_find are built on. Nothing
 * is validated: an offset or a count that points nowhere is stored as given.
 *
 * @param self Record to update.
 * @param offset Offset of the record in the archive, in bytes.
 * @param entries Number of central directory records.
 * @param directory_size Size of the central directory, in bytes.
 * @param directory_offset Offset of the central directory, in bytes.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_eocd_set(lh_zip_eocd_t *self, lh_usize_t offset, lh_u16_t entries, lh_u32_t directory_size,
                lh_u32_t directory_offset);

/* -- reading --------------------------------------------------------------- */

/**
 * @brief Find the end of central directory record of @p archive and read it.
 *
 * Candidates are taken from the end of the archive toward its start, and the
 * first one whose comment length covers exactly the bytes that follow it is the
 * record: that is what tells a real record from the same four bytes inside a
 * member's data or inside the comment itself.
 *
 * @param archive Borrowed archive bytes; nothing is retained.
 * @param self Receives the record on success, and is left untouched on failure.
 * @return ::lh_bool_true when a record was found and read; ::lh_bool_false when
 *         @p archive is not a valid view, is shorter than the fixed part of the
 *         record, or holds no candidate whose comment fits.
 *
 * @pre @p archive and @p self are not ::lh_null.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p archive or @p self is ::lh_null.
 */
lh_bool_t
lh_zip_eocd_try_find(const lh_memory_view_t *archive, lh_zip_eocd_t *self);

/**
 * @brief Checked form of ::lh_zip_eocd_try_find.
 * @copydetails lh_zip_eocd_try_find
 * @fails ::lh_runtime_error_code_invalid_range
 *        @p archive holds no end of central directory record.
 */
lh_void
lh_zip_eocd_find(const lh_memory_view_t *archive, lh_zip_eocd_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_ZIP_EOCD_H */
