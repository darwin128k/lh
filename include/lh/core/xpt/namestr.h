/**
 * @file namestr.h
 * @brief One 140-byte NAMESTR record: what a single XPORT variable looks like.
 *
 * After the `NAMESTR HEADER` record an XPORT file lists one 140-byte record
 * per variable, in the order the variables appear in an observation. This brick
 * reads the two fields the format reader needs from one of them: the length of
 * the variable in bytes, a big-endian 16-bit number at offset 4, and the name,
 * eight bytes at offset 8 padded with spaces on the right. The rest of the
 * record (type, format, label, …) is left alone.
 *
 * The record is read in place out of the view it lives in, so the view must
 * outlive every name returned. Neither function copies anything.
 */

#ifndef LH_XPT_NAMESTR_H
#define LH_XPT_NAMESTR_H

#include <lh/core/str/view.h>

/**
 * @def LH_XPT_NAMESTR_RECORD_SIZE
 * @brief Bytes one NAMESTR record takes: 140.
 */
#define LH_XPT_NAMESTR_RECORD_SIZE 140U

/**
 * @def LH_XPT_NAMESTR_LENGTH_OFFSET
 * @brief Where in a NAMESTR record the variable length starts: byte 4.
 */
#define LH_XPT_NAMESTR_LENGTH_OFFSET 4U

/**
 * @def LH_XPT_NAMESTR_LENGTH_SIZE
 * @brief Bytes the variable length takes: two, big-endian.
 */
#define LH_XPT_NAMESTR_LENGTH_SIZE 2U

/**
 * @def LH_XPT_NAMESTR_NAME_OFFSET
 * @brief Where in a NAMESTR record the variable name starts: byte 8.
 */
#define LH_XPT_NAMESTR_NAME_OFFSET 8U

/**
 * @def LH_XPT_NAMESTR_NAME_SIZE
 * @brief Bytes the variable name takes: eight, padded with spaces.
 */
#define LH_XPT_NAMESTR_NAME_SIZE 8U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the length of the variable @p offset describes, if it is there.
 *
 * @param self   Valid view over the file.
 * @param offset Offset of the NAMESTR record.
 * @param out    Receives the big-endian 16-bit length on success; untouched on
 *               failure.
 * @return ::lh_bool_true when the field was read, ::lh_bool_false when the
 *         record runs past the end of @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_bool_t
lh_xpt_namestr_try_get_length(const lh_memory_view_t *self, lh_uoffset_t offset, lh_usize_t *out);

/**
 * @brief The length of the variable @p offset describes, in bytes.
 *
 * The checked form of ::lh_xpt_namestr_try_get_length.
 *
 * @param self   Valid view over the file.
 * @param offset Offset of the NAMESTR record.
 * @return The big-endian 16-bit length, `0..65535`.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 * @fails ::lh_runtime_error_code_out_of_range
 *        the record runs past the end of @p self.
 */
lh_usize_t
lh_xpt_namestr_get_length(const lh_memory_view_t *self, lh_uoffset_t offset);

/**
 * @brief Read the name of the variable @p offset describes, if it is there.
 *
 * The eight name bytes are narrowed past their trailing whitespace, so
 * `AGE     ` comes back as `AGE`. The returned view points into @p self.
 *
 * @param self   Valid view over the file.
 * @param offset Offset of the NAMESTR record.
 * @param out    Receives the name on success; untouched on failure.
 * @return ::lh_bool_true when the field was read, ::lh_bool_false when the
 *         record runs past the end of @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_bool_t
lh_xpt_namestr_try_get_name(const lh_memory_view_t *self, lh_uoffset_t offset, lh_str_view_t *out);

/**
 * @brief The name of the variable @p offset describes, without its padding.
 *
 * The checked form of ::lh_xpt_namestr_try_get_name.
 *
 * @param self   Valid view over the file.
 * @param offset Offset of the NAMESTR record.
 * @return The name, empty when it is all padding; it points into @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 * @fails ::lh_runtime_error_code_out_of_range
 *        the record runs past the end of @p self.
 */
lh_str_view_t
lh_xpt_namestr_get_name(const lh_memory_view_t *self, lh_uoffset_t offset);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XPT_NAMESTR_H */
