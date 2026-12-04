/**
 * @file record.h
 * @brief One record of a CSV text (::lh_csv_record_t): its fields, by index or
 *        by name.
 *
 * A record is a view of one line of CSV — the fields with their commas, without
 * the line break that ended it. It owns nothing: the text it was read from must
 * outlive it and every field taken from it. Nothing is copied when a field is
 * asked for: reading one walks the record with ::lh_csv_reader_t and hands back
 * a view.
 *
 * Walking a record again for every field is what a CSV reader does — a record
 * is short, and a caller that wants each field once walks
 * ::lh_csv_reader_try_next_field over the record's text instead.
 *
 * The first record of a table is usually its header. Reading a column by name
 * is ::lh_csv_record_try_find_field on that header, which answers with the
 * index, and ::lh_csv_record_try_get_field on a data record with that index:
 *
 * @code{.c}
 * lh_usize_t column = 0U;
 * lh_csv_field_t value;
 *
 * lh_csv_record_find_field(&header, &name, &column);
 * lh_csv_record_get_field(&row, column, &value);
 * @endcode
 *
 * ::lh_csv_parser_t hands out records one at a time.
 */

#ifndef LH_CSV_RECORD_H
#define LH_CSV_RECORD_H

#include <lh/core/csv/field.h>
#include <lh/core/csv/record/fields.h>

/**
 * @struct lh_csv_record
 * @brief The text of one CSV record. Fields via ::lh_csv_record_fields.
 */
struct lh_csv_record
{
    /** Members: ::lh_csv_record_fields. */
    lh_csv_record_fields(lh_str_view_t);
};
/** @copybrief lh_csv_record */
typedef struct lh_csv_record lh_csv_record_t;

/* ── accessors ───────────────────────────────────────────────────────────── */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The text of @p self: the record as written, without its line break.
 *
 * @param self Record to read.
 * @return The record's text; borrowed from the CSV text, which must outlive it.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_str_view_t
lh_csv_record_get_text(const lh_csv_record_t *self);

/**
 * @brief Make @p text the text of @p self.
 *
 * @param self Record to update.
 * @param text New text; borrowed, and not copied.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_csv_record_set_text(lh_csv_record_t *self, lh_str_view_t text);

/* ── init / make ─────────────────────────────────────────────────────────── */

/**
 * @brief The record with @p text.
 *
 * @param text Text of the record; borrowed, and not copied.
 * @return The new record, by value. It borrows @p text.
 */
lh_csv_record_t
lh_csv_record_make(lh_str_view_t text);

/* ── fields ──────────────────────────────────────────────────────────────── */

/**
 * @brief How many fields @p self holds.
 *
 * The record is walked from its start; a field the reader cannot read ends the
 * count, so a malformed record is counted up to its first bad field.
 *
 * @param self Record to count.
 * @return Number of fields.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_csv_record_get_field_count(const lh_csv_record_t *self);

/**
 * @brief Read the field at @p index of @p self into @p out.
 *
 * @param self  Record to read.
 * @param index Zero-based index of the field.
 * @param out   Receives the field; a view into the text of @p self.
 *
 * @return ::lh_bool_true if @p out was filled; ::lh_bool_false if @p self has
 *         no field at @p index, or its text cannot be read up to it, with
 *         @p out untouched.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_bool_t
lh_csv_record_try_get_field(const lh_csv_record_t *self, lh_usize_t index, lh_csv_field_t *out);

/**
 * @brief ::lh_csv_record_try_get_field, checked: an index past the last field
 *        ends the program.
 *
 * @param self  Record to read.
 * @param index Zero-based index of the field; less than
 *              ::lh_csv_record_get_field_count of @p self.
 * @param out   Receives the field; a view into the text of @p self.
 *
 * @fails ::lh_runtime_error_code_out_of_range
 *        @p self has no field at @p index. Reported in every build.
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_void
lh_csv_record_get_field(const lh_csv_record_t *self, lh_usize_t index, lh_csv_field_t *out);

/**
 * @brief Find the first field of @p self whose value equals @p name, and give
 *        its index.
 *
 * The comparison is on values, not on text as written
 * (::lh_csv_field_equals), so a quoted name is found like any other. Meant for
 * a header record: it answers which column a name is in.
 *
 * @param self      Record to search; usually a header.
 * @param name      Value to look for; borrowed.
 * @param out_index Receives the zero-based index of the first field equal to
 *                  @p name.
 *
 * @return ::lh_bool_true if @p out_index was filled; ::lh_bool_false if no
 *         field of @p self equals @p name, or the record cannot be read, with
 *         @p out_index untouched.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self, @p name or @p out_index is ::lh_null.
 */
lh_bool_t
lh_csv_record_try_find_field(const lh_csv_record_t *self, const lh_str_view_t *name,
                             lh_usize_t *out_index);

/**
 * @brief ::lh_csv_record_try_find_field, checked: a name no field carries ends
 *        the program.
 *
 * @param self      Record to search; usually a header.
 * @param name      Value to look for; borrowed.
 * @param out_index Receives the zero-based index of the first field equal to
 *                  @p name.
 *
 * @fails ::lh_runtime_error_code_invalid_argument
 *        No field of @p self equals @p name. Reported in every build.
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self, @p name or @p out_index is ::lh_null.
 */
lh_void
lh_csv_record_find_field(const lh_csv_record_t *self, const lh_str_view_t *name,
                         lh_usize_t *out_index);

LH_COMPILER_EXTERN_C_END

#endif /* LH_CSV_RECORD_H */
