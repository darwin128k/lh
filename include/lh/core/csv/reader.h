/**
 * @file reader.h
 * @brief Read a CSV text field by field, by RFC 4180 (::lh_csv_reader_t).
 *
 * The scanner under any CSV reader. It walks a text and hands out one field at
 * a time, with the three rules RFC 4180 gives a field: a comma separates
 * fields; a record ends at CRLF, LF or CR; a field may be quoted, and a quoted
 * field may then hold commas, line breaks and doubled quotes (`""`, which is
 * one `"` in the value). A field that was not quoted ends at the first comma or
 * record end, and a `"` inside it is an ordinary character.
 *
 * The reader owns nothing. The text is borrowed and must outlive the reader
 * and every field it hands out; nothing is allocated and nothing is copied — a
 * field is a view into the text.
 *
 * After a field the reader stands on what ended it — a record end or the end
 * of the text — except that a comma is stepped over, so the next field starts
 * right after it. A comma always means one more field follows, and that field
 * is empty when the text is over: `a,b,` has three fields, not two. One loop
 * therefore reads a record:
 *
 * @code{.c}
 * lh_csv_reader_t reader;
 * lh_csv_field_t field;
 *
 * lh_csv_reader_init(&reader, text);
 * while (lh_csv_reader_try_next_field(&reader, &field)) {
 *     if (lh_csv_reader_is_record_end(&reader) || lh_csv_reader_is_end(&reader)) {
 *         lh_csv_reader_skip_record_end(&reader); // the record is over
 *     }
 * }
 * @endcode
 *
 * A malformed text stops the reader: ::lh_csv_reader_get_error says why, and
 * every later ::lh_csv_reader_try_next_field returns ::lh_bool_false. A reader
 * that wants to go on clears the error (::lh_csv_reader_set_error with
 * ::lh_csv_error_none) and puts the position where it wants to resume.
 *
 * ::lh_csv_record_t reads the fields of one record by index, and
 * ::lh_csv_parser_t walks whole records; both are built on this.
 */

#ifndef LH_CSV_READER_H
#define LH_CSV_READER_H

#include <lh/core/csv/error.h>
#include <lh/core/csv/field.h>
#include <lh/core/csv/reader/fields.h>
#include <lh/core/str/cursor.h>

/**
 * @struct lh_csv_reader
 * @brief A cursor in a CSV text plus the error that stopped it. Fields via
 *        ::lh_csv_reader_fields.
 */
struct lh_csv_reader
{
    /** Members: ::lh_csv_reader_fields. */
    lh_csv_reader_fields(lh_str_cursor_t, lh_csv_error_t, lh_bool_t);
};
/** @copybrief lh_csv_reader */
typedef struct lh_csv_reader lh_csv_reader_t;

/* ── accessors ───────────────────────────────────────────────────────────── */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The cursor of @p self: the whole text and the reading position.
 *
 * @param self Reader to read.
 * @return The cursor; borrowed from @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
const lh_str_cursor_t *
lh_csv_reader_get_cursor(const lh_csv_reader_t *self);

/**
 * @brief The cursor of @p self, to change.
 *
 * What a caller moves to resume reading somewhere else, or to walk the text
 * with ::lh_str_cursor_t functions.
 *
 * @param self Reader to update.
 * @return The cursor; borrowed from @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_str_cursor_t *
lh_csv_reader_get_cursor_mut(lh_csv_reader_t *self);

/**
 * @brief The syntax error that stopped @p self, or ::lh_csv_error_none.
 *
 * @param self Reader to read.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_csv_error_t
lh_csv_reader_get_error(const lh_csv_reader_t *self);

/**
 * @brief Make @p error the error of @p self. The position is not touched.
 *
 * Anything but ::lh_csv_error_none stops the reading; ::lh_csv_error_none lets
 * it go on from where the cursor stands.
 *
 * @param self  Reader to update.
 * @param error New error.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_csv_reader_set_error(lh_csv_reader_t *self, lh_csv_error_t error);

/**
 * @brief True when a syntax error stopped @p self.
 *
 * @param self Reader to inspect.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_csv_reader_has_error(const lh_csv_reader_t *self);

/**
 * @brief True when a comma ended the last field read, so one more field is
 *        still owed.
 *
 * The owed field is the one after that comma: an ordinary field when the text
 * goes on, and an empty one when the text is over. ::lh_csv_reader_try_next_field
 * hands it out; ::lh_csv_reader_skip_record_end drops it, because the comma
 * that owed it belonged to the record that ends there.
 *
 * @param self Reader to inspect.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_csv_reader_has_pending(const lh_csv_reader_t *self);

/**
 * @brief Make @p pending whether one more field is owed. The position is not
 *        touched.
 *
 * ::lh_csv_reader_try_next_field keeps this up to date; a caller sets it by
 * hand only when it walks the text with ::lh_csv_reader_get_cursor_mut and
 * wants the reader to go on from there.
 *
 * @param self    Reader to update.
 * @param pending New flag.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_csv_reader_set_pending(lh_csv_reader_t *self, lh_bool_t pending);

/**
 * @brief Stop on @p error: this and every later field read returns false.
 *
 * @param self  Reader to stop.
 * @param error What stopped it.
 *
 * @return ::lh_bool_false, so a reader can `return lh_csv_reader_fail(...)`.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_csv_reader_fail(lh_csv_reader_t *self, lh_csv_error_t error);

/* ── init ────────────────────────────────────────────────────────────────── */

/**
 * @brief Start reading @p text from its first character, with no error.
 *
 * @param self Reader to initialize.
 * @param text CSV text to read; borrowed, and must outlive @p self and every
 *             field it hands out.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_csv_reader_init(lh_csv_reader_t *self, lh_str_view_t text);

/* ── position ────────────────────────────────────────────────────────────── */

/**
 * @brief True when @p self has nothing left to read.
 *
 * The text is over and no field is owed after a comma (::lh_csv_reader_has_pending).
 *
 * @param self Reader to inspect.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_csv_reader_is_end(const lh_csv_reader_t *self);

/**
 * @brief True when the cursor of @p self stands on a record end (CR or LF).
 *
 * What ends the record whose last field was just read. At the end of the text
 * there is no terminator to stand on, and this is false there: ask
 * ::lh_csv_reader_is_end for that.
 *
 * @param self Reader to inspect.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_csv_reader_is_record_end(const lh_csv_reader_t *self);

/**
 * @brief Move past the record end the cursor of @p self stands on.
 *
 * CRLF is taken as one end, and a lone CR or LF as one as well. A field owed
 * after a comma (::lh_csv_reader_has_pending) belongs to the record that ends
 * here and is dropped.
 *
 * @param self Reader to move.
 *
 * @return ::lh_bool_true if a record end was stepped over; ::lh_bool_false if
 *         there was none, with the position and the owed field untouched.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_csv_reader_skip_record_end(lh_csv_reader_t *self);

/* ── fields ──────────────────────────────────────────────────────────────── */

/**
 * @brief Read the field at the cursor of @p self as an unquoted one.
 *
 * The field runs from the cursor to the next comma, CR, LF or the end of the
 * text, and the cursor is left on what ended it. A `"` inside is an ordinary
 * character. This is the half of ::lh_csv_reader_try_next_field that reads a
 * field which does not start with a quote.
 *
 * @param self Reader to read from.
 * @param out  Receives the field; a view into the text of @p self.
 *
 * @return ::lh_bool_true if @p out was filled; ::lh_bool_false if @p self
 *         already holds an error, with @p out untouched.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_bool_t
lh_csv_reader_try_read_plain(lh_csv_reader_t *self, lh_csv_field_t *out);

/**
 * @brief Read the field at the cursor of @p self as a quoted one.
 *
 * The cursor must stand on the opening `"`. The field is what stands between
 * it and the closing quote, as written: a doubled quote inside (`""`) stays
 * doubled, and commas, CR and LF inside belong to the field. The cursor is
 * left on what follows the closing quote — a comma, a record end or the end of
 * the text.
 *
 * @param self Reader to read from.
 * @param out  Receives the field; a view into the text of @p self.
 *
 * @return ::lh_bool_true if @p out was filled; ::lh_bool_false on a syntax
 *         error, which is then held by @p self (::lh_csv_error_expected_quote
 *         when the cursor does not stand on a quote,
 *         ::lh_csv_error_unterminated_quote when the text ends before the
 *         closing quote, ::lh_csv_error_text_after_quote when characters
 *         follow the closing quote). @p out is untouched on false.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_bool_t
lh_csv_reader_try_read_quoted(lh_csv_reader_t *self, lh_csv_field_t *out);

/**
 * @brief Read the next field of @p self into @p out, and step over the comma
 *        that ends it.
 *
 * The field is read as quoted when the cursor stands on a `"`, and as plain
 * otherwise (::lh_csv_reader_try_read_quoted, ::lh_csv_reader_try_read_plain).
 * A comma after the field belongs to no field and is stepped over; a record end
 * and the end of the text are left for the caller to see
 * (::lh_csv_reader_is_record_end, ::lh_csv_reader_is_end).
 *
 * When a comma ended the previous field and the text is over, the field handed
 * out is the empty one that comma owes: `a,` reads two fields.
 *
 * @param self Reader to read from.
 * @param out  Receives the field; a view into the text of @p self.
 *
 * @return ::lh_bool_true if @p out was filled; ::lh_bool_false at the end of
 *         the text or on a syntax error (see ::lh_csv_reader_get_error), with
 *         @p out untouched.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_bool_t
lh_csv_reader_try_next_field(lh_csv_reader_t *self, lh_csv_field_t *out);

/**
 * @brief ::lh_csv_reader_try_next_field, checked: no field to read ends the
 *        program.
 *
 * @param self Reader to read from.
 * @param out  Receives the field; a view into the text of @p self.
 *
 * @fails ::lh_runtime_error_code_invalid_range
 *        There is no field to read — the text is over, or @p self holds a
 *        syntax error. Reported in every build.
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_void
lh_csv_reader_next_field(lh_csv_reader_t *self, lh_csv_field_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_CSV_READER_H */
