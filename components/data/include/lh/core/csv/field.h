/**
 * @file field.h
 * @brief One field of a CSV record (::lh_csv_field_t): its text as written, and
 *        what quoting did to it.
 *
 * A field is a view into the CSV text it was read from: it copies nothing and
 * owns nothing, so that text must outlive every field taken from it. For a
 * field that was not quoted, the text is the value. For a quoted field, the
 * text is what stands between the quotes, as written — a doubled quote inside
 * it (`""`) is still doubled. That is what lets a reader hand out fields
 * without touching the text, and ::lh_csv_field_needs_unescape says whether the
 * text can be used as it is; when it cannot, ::lh_csv_field_try_unescape writes
 * the value into a buffer the caller owns.
 *
 * The escaping rule itself lives in ::lh_csv_field_next_run, the one walk that
 * ::lh_csv_field_get_unescaped_size, ::lh_csv_field_try_unescape and
 * ::lh_csv_field_equals are built on.
 *
 * A field comes out of ::lh_csv_reader_try_next_field or
 * ::lh_csv_record_try_get_field; ::lh_csv_field_make builds one by hand.
 */

#ifndef LH_CSV_FIELD_H
#define LH_CSV_FIELD_H

#include <lh/core/csv/field/fields.h>
#include <lh/core/str/view.h>

/**
 * @struct lh_csv_field
 * @brief The text of one CSV field as written, and whether it was quoted.
 *        Fields via ::lh_csv_field_fields.
 */
struct lh_csv_field
{
    /** Members: ::lh_csv_field_fields. */
    lh_csv_field_fields(lh_str_view_t, lh_bool_t);
};
/** @copybrief lh_csv_field */
typedef struct lh_csv_field lh_csv_field_t;

/* ── accessors ───────────────────────────────────────────────────────────── */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The text of @p self, as written in the CSV text it came from.
 *
 * @param self Field to read.
 * @return The field's text; borrowed from the CSV text, which must outlive it.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_str_view_t
lh_csv_field_get_text(const lh_csv_field_t *self);

/**
 * @brief Make @p text the text of @p self. The `quoted` flag is not touched.
 *
 * @param self Field to update.
 * @param text New text; borrowed, and not copied.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_csv_field_set_text(lh_csv_field_t *self, lh_str_view_t text);

/**
 * @brief True when @p self was read as a quoted field.
 *
 * @param self Field to inspect.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_csv_field_is_quoted(const lh_csv_field_t *self);

/**
 * @brief Make @p quoted the quoted flag of @p self. The text is not touched.
 *
 * @param self   Field to update.
 * @param quoted New flag.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_csv_field_set_quoted(lh_csv_field_t *self, lh_bool_t quoted);

/* ── init / make ─────────────────────────────────────────────────────────── */

/**
 * @brief Set the @p text and the @p quoted flag of @p self in one go.
 *
 * @param self   Field to update.
 * @param text   New text; borrowed, and not copied.
 * @param quoted New flag.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_csv_field_set(lh_csv_field_t *self, lh_str_view_t text, lh_bool_t quoted);

/**
 * @brief The field with @p text and the @p quoted flag.
 *
 * @param text   Text of the field; borrowed, and not copied.
 * @param quoted Whether the field is to be read as a quoted one.
 * @return The new field, by value. It borrows @p text.
 */
lh_csv_field_t
lh_csv_field_make(lh_str_view_t text, lh_bool_t quoted);

/**
 * @brief Copy @p other into @p self.
 *
 * @param self  Field to update.
 * @param other Field to copy from.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p other is ::lh_null.
 */
lh_void
lh_csv_field_assign(lh_csv_field_t *self, const lh_csv_field_t *other);

/* ── value ───────────────────────────────────────────────────────────────── */

/**
 * @brief True when @p self holds no characters.
 *
 * An empty field is what `a,,b` has between its two commas, and what `""` is
 * once the quotes are gone.
 *
 * @param self Field to inspect.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_csv_field_is_empty(const lh_csv_field_t *self);

/**
 * @brief True when the text of @p self is not the value of the field.
 *
 * That is the case for a quoted field holding a doubled quote: `"a""b"` has the
 * text `a""b` and the value `a"b`. Every other field — unquoted, or quoted
 * without a doubled quote — has its value in its text, and needs no
 * unescaping.
 *
 * @param self Field to inspect.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_csv_field_needs_unescape(const lh_csv_field_t *self);

/**
 * @brief The next run of @p self that holds no doubled quote, and whether a
 *        doubled quote ended it.
 *
 * The one walk over the escaping rule of RFC 4180: a quoted field is a
 * sequence of runs, and after each run but the last stands a doubled quote
 * (`""`), which is one `"` in the value. Walking the runs of
 * <tt>a""b""c</tt> hands out `a` (quote), `b` (quote) and `c` (no quote).
 *
 * A field that was not quoted has no escaping, so the whole of its text is one
 * run: only walk a field for which ::lh_csv_field_needs_unescape holds.
 *
 * @param self      Quoted field to walk.
 * @param pos       In/out offset into the text of @p self. Start at `0`; each
 *                  call moves it past the run and the doubled quote that
 *                  ended it, so calling until ::lh_bool_false walks every run.
 * @param run       Out: the run, a view into the text of @p self.
 * @param had_quote Out: ::lh_bool_true when a doubled quote ended this run.
 *
 * @return ::lh_bool_true if @p run was filled; ::lh_bool_false when @p pos was
 *         already at the end of the text, with @p run and @p had_quote
 *         untouched.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self, @p pos, @p run or @p had_quote is ::lh_null.
 */
lh_bool_t
lh_csv_field_next_run(const lh_csv_field_t *self, lh_usize_t *pos, lh_str_view_t *run,
                      lh_bool_t *had_quote);

/**
 * @brief How many characters the value of @p self has, once unescaped.
 *
 * The size of the text for a field that needs no unescaping; the size of the
 * text minus one per doubled quote otherwise. What a buffer for
 * ::lh_csv_field_try_unescape must hold.
 *
 * @param self Field to measure.
 * @return Number of characters of the value.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_csv_field_get_unescaped_size(const lh_csv_field_t *self);

/**
 * @brief Write the value of @p self into @p dst, unescaped.
 *
 * The value is not NUL-terminated: what comes back is its size. For a field
 * that needs no unescaping this is a copy of its text. An empty field writes
 * nothing and touches no memory, so @p dst may be ::lh_null with @p dst_size
 * `0`.
 *
 * @param self     Field to write.
 * @param dst      Buffer to write into; owned by the caller, and not kept.
 * @param dst_size Number of characters @p dst holds.
 * @param out_size Out: how many characters were written.
 *
 * @return ::lh_bool_true if the value was written; ::lh_bool_false if @p dst
 *         is too small for it (see ::lh_csv_field_get_unescaped_size), with
 *         @p out_size and @p dst untouched.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out_size is ::lh_null.
 */
lh_bool_t
lh_csv_field_try_unescape(const lh_csv_field_t *self, lh_str_ptr dst, lh_usize_t dst_size,
                          lh_usize_t *out_size);

/**
 * @brief ::lh_csv_field_try_unescape, checked: a buffer that is too small ends
 *        the program.
 *
 * @param self     Field to write.
 * @param dst      Buffer to write into; owned by the caller, and not kept.
 * @param dst_size Number of characters @p dst holds; at least
 *                 ::lh_csv_field_get_unescaped_size of @p self.
 *
 * @return How many characters were written.
 *
 * @fails ::lh_runtime_error_code_invalid_argument
 *        @p dst is too small for the value of @p self. Reported in every build.
 */
lh_usize_t
lh_csv_field_unescape(const lh_csv_field_t *self, lh_str_ptr dst, lh_usize_t dst_size);

/**
 * @brief True when the value of @p self equals @p text.
 *
 * The value, not the text as written: the field `"a""b"` equals `a"b`. This is
 * what a header lookup compares with, so that a quoted column name is found
 * like any other.
 *
 * @param self        Field to compare.
 * @param text        Value to compare with; borrowed.
 * @param ignore_case ::lh_bool_false for exact characters, ::lh_bool_true for
 *                     ASCII case-folded comparison.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p text is ::lh_null.
 */
lh_bool_t
lh_csv_field_equals(const lh_csv_field_t *self, const lh_str_view_t *text, lh_bool_t ignore_case);

LH_COMPILER_EXTERN_C_END

#endif /* LH_CSV_FIELD_H */
