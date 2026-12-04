/**
 * @file header.h
 * @brief One `HEADER RECORD*******` line of a SAS XPORT v5 file, found by name.
 *
 * An XPORT file is a run of 80-byte records. Every record that introduces a
 * section starts with the 20 bytes `HEADER RECORD*******` and names itself
 * right after them, at offset 20 — `NAMESTR HEADER` for the variable
 * descriptors, `OBS     HEADER` for the observations. Nothing in the file says
 * how many records there are, so a reader finds a section by scanning for that
 * marker and looking at what follows it.
 *
 * The NAMESTR record carries one number of its own: how many variables the
 * dataset has, as a right-aligned decimal in the four bytes at offset 54
 * (::lh_xpt_header_get_nvars).
 *
 * These functions read the view they are given and answer; nothing is owned,
 * nothing is copied, and the view must outlive every result. The offsets they
 * return are byte offsets from the beginning of that view.
 */

#ifndef LH_XPT_HEADER_H
#define LH_XPT_HEADER_H

#include <lh/core/offset/limits.h>
#include <lh/core/str/view.h>

/**
 * @def LH_XPT_HEADER_RECORD_SIZE
 * @brief Bytes one header record takes: 80.
 */
#define LH_XPT_HEADER_RECORD_SIZE 80U

/**
 * @def LH_XPT_HEADER_NAME_OFFSET
 * @brief Where in a header record its name starts: byte 20, right after the
 *        `HEADER RECORD*******` marker.
 */
#define LH_XPT_HEADER_NAME_OFFSET 20U

/**
 * @def LH_XPT_HEADER_NVARS_OFFSET
 * @brief Where in the NAMESTR header record the variable count starts: byte 54.
 */
#define LH_XPT_HEADER_NVARS_OFFSET 54U

/**
 * @def LH_XPT_HEADER_NVARS_SIZE
 * @brief Bytes the variable-count field takes: four decimal digits.
 */
#define LH_XPT_HEADER_NVARS_SIZE 4U

/**
 * @def LH_XPT_HEADER_NVARS_MAX
 * @brief Largest value the four-digit count field can hold: 9999.
 */
#define LH_XPT_HEADER_NVARS_MAX 9999U

/**
 * @def LH_XPT_HEADER_INVALID
 * @brief What ::lh_xpt_header_find returns when no record carries the name.
 */
#define LH_XPT_HEADER_INVALID LH_UOFFSET_T_MAX

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief True when the record at @p offset is named @p name.
 *
 * Compares the bytes of @p name against the ones at
 * <tt>offset + ::LH_XPT_HEADER_NAME_OFFSET</tt>, as many bytes as @p name
 * holds. The name is not NUL-terminated in the file and is compared exactly,
 * so the 13 bytes `NAMESTR HEADE` and the 12 bytes `OBS     HEAD` — the
 * leading bytes of the two record names — are two different names, and one
 * is not a prefix of the other.
 *
 * @param self   Valid view over the file.
 * @param offset Offset of the record to look at; it is not checked to be a
 *               record at all, only to leave room for the name.
 * @param name   The name to look for.
 * @return ::lh_bool_true when the bytes match, ::lh_bool_false when they do
 *         not or when the record runs past the end of @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or the pointer behind @p name is ::lh_null.
 */
lh_bool_t
lh_xpt_header_has_name(const lh_memory_view_t *self, lh_uoffset_t offset, lh_str_view_t name);

/**
 * @brief Offset of the last record of @p self named @p name.
 *
 * Scans forward from the start for every `HEADER RECORD*******` marker and
 * keeps the last one whose name matches, which is the section a file with
 * several datasets ends on; a file with one dataset has exactly one such
 * record, so first and last are the same there.
 *
 * @param self Valid view over the file.
 * @param name The name to look for.
 * @return Byte offset of the record, or ::LH_XPT_HEADER_INVALID when @p self
 *         holds no record with that name.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or the pointer behind @p name is ::lh_null.
 */
lh_uoffset_t
lh_xpt_header_find(const lh_memory_view_t *self, lh_str_view_t name);

/**
 * @brief The variable count the NAMESTR record at @p offset declares.
 *
 * Reads the four bytes at <tt>offset + ::LH_XPT_HEADER_NVARS_OFFSET</tt>,
 * drops the spaces they are padded with and parses what is left as a decimal
 * integer.
 *
 * @param self   Valid view over the file.
 * @param offset Offset of the NAMESTR header record.
 * @return The declared count, `1..9999`; `0` when the field is not a decimal
 *         number or the record runs past the end of @p self. A field with a
 *         space between its digits counts as not a number, where a lenient
 *         `atoi` would have taken the leading digits.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_uint_t
lh_xpt_header_get_nvars(const lh_memory_view_t *self, lh_uoffset_t offset);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XPT_HEADER_H */
