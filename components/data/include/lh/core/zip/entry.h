/**
 * @file entry.h
 * @brief One member of a ZIP archive (::lh_zip_entry_t).
 *
 * An entry is what the container hands out for every member it walks: the
 * member's name, its compression method, the sizes and CRC-32 the archive
 * records for it, where its local file header stands and its raw bytes.
 *
 * An entry owns nothing. The name and the data are views into the archive the
 * entry was read from, so the archive must outlive every entry taken from it,
 * and nothing is allocated or copied. The raw bytes are the member as stored:
 * for a stored member they are the member itself, for a deflated one they are
 * the compressed stream — ::lh_zip_inflate_try_entry turns them into the
 * member's bytes.
 *
 * Every field is read and written through its own accessor; the readers in
 * `lh/core/zip/local.h` and `lh/core/zip/central.h` fill an entry in one call to
 * ::lh_zip_entry_set.
 */

#ifndef LH_ZIP_ENTRY_H
#define LH_ZIP_ENTRY_H

#include <lh/core/str/view.h>
#include <lh/core/zip/entry/fields.h>
#include <lh/core/zip/method.h>

/**
 * @struct lh_zip_entry
 * @brief Name, method, sizes, CRC-32, local header offset and raw bytes of one
 *        member. Fields via ::lh_zip_entry_fields.
 */
struct lh_zip_entry
{
    /** Members: ::lh_zip_entry_fields. */
    lh_zip_entry_fields(lh_str_view_t, lh_u16_t, lh_u32_t, lh_usize_t, lh_usize_t, lh_memory_view_t,
                        lh_bool_t);
};
/** @copybrief lh_zip_entry */
typedef struct lh_zip_entry lh_zip_entry_t;

/* -- accessors: level 1 ---------------------------------------------------- */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Name of the member as the archive records it.
 * @param self Entry to read.
 * @return View of the name bytes inside the archive; the archive must outlive it.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_str_view_t
lh_zip_entry_get_name(const lh_zip_entry_t *self);

/**
 * @brief Store @p name as the member's name.
 * @param self Entry to update.
 * @param name View of the name; @p self does not own it.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_entry_set_name(lh_zip_entry_t *self, lh_str_view_t name);

/**
 * @brief Compression method code the archive records for the member.
 * @param self Entry to read.
 * @return The raw 16-bit code; ::lh_zip_method_stored and ::lh_zip_method_deflate
 *         are the two this library knows.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_u16_t
lh_zip_entry_get_method(const lh_zip_entry_t *self);

/**
 * @brief Store @p method as the member's compression method code.
 * @param self Entry to update.
 * @param method Raw 16-bit method code.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_entry_set_method(lh_zip_entry_t *self, lh_u16_t method);

/**
 * @brief CRC-32 the archive records for the member's uncompressed bytes.
 * @param self Entry to read.
 * @return Stored CRC-32; not authoritative when ::lh_zip_entry_needs_descriptor
 *         is true.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_u32_t
lh_zip_entry_get_crc(const lh_zip_entry_t *self);

/**
 * @brief Store @p crc as the member's CRC-32.
 * @param self Entry to update.
 * @param crc CRC-32 of the uncompressed member.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_entry_set_crc(lh_zip_entry_t *self, lh_u32_t crc);

/**
 * @brief Number of bytes the member occupies in the archive.
 * @param self Entry to read.
 * @return Stored compressed size; not authoritative when
 *         ::lh_zip_entry_needs_descriptor is true.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_zip_entry_get_compressed_size(const lh_zip_entry_t *self);

/**
 * @brief Store @p compressed_size as the member's size in the archive.
 * @param self Entry to update.
 * @param compressed_size Size in bytes.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_entry_set_compressed_size(lh_zip_entry_t *self, lh_usize_t compressed_size);

/**
 * @brief Number of bytes the member has once it is decompressed.
 * @param self Entry to read.
 * @return Stored uncompressed size; not authoritative when
 *         ::lh_zip_entry_needs_descriptor is true.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_zip_entry_get_uncompressed_size(const lh_zip_entry_t *self);

/**
 * @brief Store @p uncompressed_size as the member's decompressed size.
 * @param self Entry to update.
 * @param uncompressed_size Size in bytes.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_entry_set_uncompressed_size(lh_zip_entry_t *self, lh_usize_t uncompressed_size);

/**
 * @brief Offset of the member's local file header from the archive start.
 * @param self Entry to read.
 * @return Stored offset in bytes.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_zip_entry_get_local_offset(const lh_zip_entry_t *self);

/**
 * @brief Store @p local_offset as the offset of the member's local file header.
 * @param self Entry to update.
 * @param local_offset Offset in bytes.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_entry_set_local_offset(lh_zip_entry_t *self, lh_usize_t local_offset);

/**
 * @brief The member's raw bytes as the archive holds them.
 *
 * For a stored member these are the member's bytes; for a deflated one they are
 * the compressed stream. When ::lh_zip_entry_needs_descriptor is true the member's
 * extent is not known to the container, and the view runs from the member's data
 * to the end of the archive.
 *
 * @param self Entry to read.
 * @return View into the archive; the archive must outlive it.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_memory_view_t
lh_zip_entry_get_data(const lh_zip_entry_t *self);

/**
 * @brief Store @p data as the member's raw bytes.
 * @param self Entry to update.
 * @param data View of the bytes; @p self does not own it.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_entry_set_data(lh_zip_entry_t *self, lh_memory_view_t data);

/**
 * @brief True when the sizes and the CRC-32 are not in the record this entry was
 *        read from, and follow the data in a data descriptor.
 *
 * A writer that streams a member sets bit 3 of the general purpose flags and
 * leaves the sizes and the CRC-32 zero in the local file header, so a reader that
 * walks local headers alone cannot tell where the member ends. A central
 * directory record always carries them, so an entry read from one never needs a
 * descriptor.
 *
 * @param self Entry to inspect.
 * @return ::lh_bool_true when a data descriptor holds the sizes and the CRC-32.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_zip_entry_needs_descriptor(const lh_zip_entry_t *self);

/**
 * @brief Store @p needs_descriptor as the entry's data descriptor state.
 * @param self Entry to update.
 * @param needs_descriptor ::lh_bool_true when a data descriptor holds the sizes
 *        and the CRC-32.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_entry_set_needs_descriptor(lh_zip_entry_t *self, lh_bool_t needs_descriptor);

/* -- accessors: level 2 ---------------------------------------------------- */

/**
 * @brief Store every field of @p self in one go.
 *
 * The root the other setters, ::lh_zip_entry_init and the record readers are
 * built on. Nothing is validated: a view that points nowhere is stored as given.
 *
 * @param self Entry to update.
 * @param name Member name, a view the entry does not own.
 * @param method Raw 16-bit compression method code.
 * @param crc CRC-32 of the uncompressed member.
 * @param compressed_size Bytes the member occupies in the archive.
 * @param uncompressed_size Bytes the member has once decompressed.
 * @param local_offset Offset of the member's local file header.
 * @param data Raw member bytes, a view the entry does not own.
 * @param needs_descriptor ::lh_bool_true when the sizes and the CRC-32 are in a
 *        data descriptor.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_entry_set(lh_zip_entry_t *self, lh_str_view_t name, lh_u16_t method, lh_u32_t crc,
                 lh_usize_t compressed_size, lh_usize_t uncompressed_size, lh_usize_t local_offset,
                 lh_memory_view_t data, lh_bool_t needs_descriptor);

/**
 * @brief Set @p self to an empty stored member: no name, no data, zeros everywhere else.
 *
 * What it leaves: an empty name and an empty data view, method
 * ::lh_zip_method_stored, CRC-32 0, both sizes 0, local offset 0, and
 * ::lh_zip_entry_needs_descriptor ::lh_bool_false. That is a defined initial
 * state and not "no member": the entry has no state that says nothing was read,
 * and ::lh_zip_entry_is_crc_valid answers ::lh_bool_true for it, because the
 * CRC-32 of zero bytes is zero.
 *
 * @param self Entry to update.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_entry_init(lh_zip_entry_t *self);

/* -- predicates: level 3 --------------------------------------------------- */

/**
 * @brief True when the archive records @p method for the member.
 * @param self Entry to inspect.
 * @param method Method to compare the recorded code with.
 * @return ::lh_bool_true when the codes are equal.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_zip_entry_has_method(const lh_zip_entry_t *self, lh_zip_method_t method);

/**
 * @brief True when the member's bytes are stored as they are.
 * @param self Entry to inspect.
 * @return ::lh_bool_true for ::lh_zip_method_stored.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_zip_entry_is_stored(const lh_zip_entry_t *self);

/**
 * @brief True when the member's bytes are a raw DEFLATE stream.
 * @param self Entry to inspect.
 * @return ::lh_bool_true for ::lh_zip_method_deflate.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_zip_entry_is_deflated(const lh_zip_entry_t *self);

/**
 * @brief True when the CRC-32 of the member's raw bytes is the recorded CRC-32.
 *
 * Only a stored member can answer this: its raw bytes are its uncompressed
 * bytes. A deflated member's raw bytes are compressed, and a member whose CRC-32
 * lives in a data descriptor has none in the record — for both the answer is
 * ::lh_bool_false, and ::lh_zip_inflate_try_entry is the form that verifies them.
 *
 * An empty stored member that records CRC-32 0 answers ::lh_bool_true: the
 * CRC-32 of zero bytes is zero, and such a member is one an archive may really
 * hold. ::lh_zip_entry_init leaves exactly that member, so this predicate never
 * doubles as "nothing was read".
 *
 * @param self Entry to inspect.
 * @return ::lh_bool_true when the member is stored, its sizes are in the record
 *         and the CRC-32 of its raw bytes matches.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_zip_entry_is_crc_valid(const lh_zip_entry_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_ZIP_ENTRY_H */
