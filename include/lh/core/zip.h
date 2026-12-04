/**
 * @file zip.h
 * @brief Walk the members of a ZIP archive held in memory (::lh_zip_t).
 *
 * The container is a pull reader over borrowed archive bytes: ::lh_zip_init gives
 * it the archive, one of the `open` forms tells it where the members are listed,
 * and ::lh_zip_next hands out one ::lh_zip_entry_t per call until the archive is
 * exhausted. Nothing is allocated, nothing is copied and no operating system is
 * involved — the archive is a view, and every entry points into it, so the
 * archive must outlive the container and every entry taken from it.
 *
 * A complete archive is walked through its central directory, which is the record
 * list at the end. An archive without one — cut short by a download, or written
 * by a streaming writer that never came back for the trailer — is walked through
 * its local file headers instead, which is all that is left of it; ::lh_zip_try_open
 * picks the first layout that works.
 *
 * Decompressing a member is a separate brick (`lh/core/zip/inflate.h`): this one
 * never needs a codec, so it is built in every configuration.
 */

#ifndef LH_ZIP_H
#define LH_ZIP_H

#include <lh/core/zip/entry.h>
#include <lh/core/zip/fields.h>
#include <lh/core/zip/layout.h>

/**
 * @struct lh_zip
 * @brief The archive being walked, the layout it is walked by and how far the
 *        walk has got. Fields via ::lh_zip_fields.
 */
struct lh_zip
{
    /** Members: ::lh_zip_fields. */
    lh_zip_fields(lh_memory_view_t, lh_zip_layout_t, lh_usize_t);
};
/** @copybrief lh_zip */
typedef struct lh_zip lh_zip_t;

/* -- accessors: level 1 ---------------------------------------------------- */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The archive @p self walks.
 * @param self Container to read.
 * @return View of the archive bytes; @p self does not own them.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_memory_view_t
lh_zip_get_archive(const lh_zip_t *self);

/**
 * @brief Store @p archive as the archive @p self walks.
 * @param self Container to update.
 * @param archive View of the archive bytes; @p self does not own them.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_set_archive(lh_zip_t *self, lh_memory_view_t archive);

/**
 * @brief Where @p self reads the members from.
 * @param self Container to read.
 * @return Stored layout; ::lh_zip_layout_none until one of the `open` forms ran.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_zip_layout_t
lh_zip_get_layout(const lh_zip_t *self);

/**
 * @brief Store @p layout as the layout @p self reads the members from.
 * @param self Container to update.
 * @param layout Layout to walk by.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_set_layout(lh_zip_t *self, lh_zip_layout_t layout);

/**
 * @brief Offset of the record ::lh_zip_next reads next.
 * @param self Container to read.
 * @return Stored offset in bytes from the begin of the archive.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_zip_get_cursor(const lh_zip_t *self);

/**
 * @brief Store @p cursor as the offset of the next record.
 * @param self Container to update.
 * @param cursor Offset in bytes from the begin of the archive.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_set_cursor(lh_zip_t *self, lh_usize_t cursor);

/**
 * @brief Central directory records ::lh_zip_next has still to hand out.
 * @param self Container to read.
 * @return Stored count; always zero for ::lh_zip_layout_local_headers, which does
 *         not know how many members an archive holds.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_zip_get_remaining(const lh_zip_t *self);

/**
 * @brief Store @p remaining as the number of records still to hand out.
 * @param self Container to update.
 * @param remaining Number of central directory records left.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_set_remaining(lh_zip_t *self, lh_usize_t remaining);

/* -- accessors: level 2 ---------------------------------------------------- */

/**
 * @brief Give @p self the archive to walk and leave it closed.
 *
 * Nothing is read here: the layout is ::lh_zip_layout_none until one of the
 * `open` forms runs, and ::lh_zip_next hands out nothing until then.
 *
 * @param self Container to initialize.
 * @param archive View of the archive bytes; it must outlive @p self and every
 *        entry taken from it.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_zip_init(lh_zip_t *self, lh_memory_view_t archive);

/**
 * @brief True when @p self walks a central directory.
 * @param self Container to inspect.
 * @return ::lh_bool_true for ::lh_zip_layout_central_directory.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_zip_has_central_directory(const lh_zip_t *self);

/**
 * @brief True when @p self walks local file headers.
 * @param self Container to inspect.
 * @return ::lh_bool_true for ::lh_zip_layout_local_headers.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_zip_has_local_headers(const lh_zip_t *self);

/* -- opening --------------------------------------------------------------- */

/**
 * @brief Open @p self on the central directory of its archive.
 *
 * Finds the end of central directory record and places the walk on the directory
 * it names, with as many records to hand out as the record counts. A directory
 * that exists only as a ZIP64 end of central directory record is not found: that
 * record and its locator are not read.
 *
 * @param self Container to open.
 * @return ::lh_bool_true when the archive has an end of central directory record
 *         whose directory lies inside the archive, before that record;
 *         ::lh_bool_false otherwise, with @p self left as it was.
 *
 * @pre @p self is not ::lh_null.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_zip_try_open_central(lh_zip_t *self);

/**
 * @brief Checked form of ::lh_zip_try_open_central.
 * @copydetails lh_zip_try_open_central
 * @fails ::lh_runtime_error_code_invalid_range
 *        The archive has no usable central directory.
 */
lh_void
lh_zip_open_central(lh_zip_t *self);

/**
 * @brief Open @p self on the local file headers of its archive.
 *
 * Places the walk at the beginning of the archive; whether a member is there is
 * ::lh_zip_next's business.
 *
 * @param self Container to open.
 * @return ::lh_bool_true when the archive is a view that can be read;
 *         ::lh_bool_false for an uninitialized or wrapping view, with @p self left
 *         as it was.
 *
 * @pre @p self is not ::lh_null.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_zip_try_open_local(lh_zip_t *self);

/**
 * @brief Checked form of ::lh_zip_try_open_local.
 * @copydetails lh_zip_try_open_local
 * @fails ::lh_runtime_error_code_invalid_range
 *        The archive is not a view that can be read.
 */
lh_void
lh_zip_open_local(lh_zip_t *self);

/**
 * @brief Open @p self on the central directory, or on the local file headers.
 *
 * Tries ::lh_zip_try_open_central first and falls back to
 * ::lh_zip_try_open_local, which is what an archive without a central directory
 * needs.
 *
 * @param self Container to open.
 * @return ::lh_bool_true when one of the two layouts was opened;
 *         ::lh_bool_false when neither was, with @p self left as it was.
 *
 * @pre @p self is not ::lh_null.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_zip_try_open(lh_zip_t *self);

/**
 * @brief Checked form of ::lh_zip_try_open.
 * @copydetails lh_zip_try_open
 * @fails ::lh_runtime_error_code_invalid_range
 *        The archive can be walked by neither layout.
 */
lh_void
lh_zip_open(lh_zip_t *self);

/* -- walking --------------------------------------------------------------- */

/**
 * @brief Read the next member of @p self into @p entry.
 *
 * Walks one record: a central directory record or a local file header, whichever
 * layout @p self was opened with. The entry's name and data point into the
 * archive, so the archive must outlive it.
 *
 * @param self Container to read from; its cursor and remaining count advance on
 *        success.
 * @param entry Receives the member on success, and is left untouched on failure.
 * @return ::lh_bool_true when a whole member was read; ::lh_bool_false when
 *         @p self is not open, the archive holds no further record, or the record
 *         at the cursor is not a whole member — a truncated archive, a member whose
 *         data runs past its end, or a record that is not one.
 *
 * @pre @p self and @p entry are not ::lh_null.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p entry is ::lh_null.
 */
lh_bool_t
lh_zip_next(lh_zip_t *self, lh_zip_entry_t *entry);

LH_COMPILER_EXTERN_C_END

#endif /* LH_ZIP_H */
