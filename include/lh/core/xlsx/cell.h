/**
 * @file cell.h
 * @brief One cell of a worksheet (`<c r="A1" t="s"><v>12</v></c>`,
 *        ::lh_xlsx_cell_t).
 *
 * A cell is what a `<c>` element of `xl/worksheets/sheetN.xml` holds, read from
 * a tree built by ::lh_web_xml_reader_read: the reference in its `r` attribute,
 * the kind from its `t` attribute (::lh_xlsx_cell_kind_t), the text of its `<v>`
 * child, and — for an inline string — the `<is>` element its text lives in.
 * Nothing is copied: every view points into the tree, which must outlive the
 * cell.
 *
 * What a cell holds is not what a spreadsheet shows. A `shared` cell's value is
 * an index into the workbook's shared strings table, and an `inline` one may be
 * split into rich-text runs. ::lh_xlsx_cell_try_append_value appends the text as
 * it is written; ::lh_xlsx_cell_try_append_resolved appends it with a `shared`
 * cell looked up in an ::lh_xlsx_strings_t, which is what a caller that wants
 * the string on screen asks for.
 *
 * A cell that carries nothing — `<c r="B2" s="3"/>`, or one without a `<v>` —
 * reads as a cell with no value (::lh_xlsx_cell_has_value is false) rather than
 * as a failure: a sheet is sparse, and a blank cell is a blank cell.
 *
 * @see lh/core/xlsx/cell/kind.h
 * @see lh/core/xlsx/ref.h
 * @see lh/core/xlsx/strings.h
 * @see lh/core/xlsx/row.h
 */

#ifndef LH_XLSX_CELL_H
#define LH_XLSX_CELL_H

#include <lh/core/xlsx/cell/fields.h>
#include <lh/core/xlsx/cell/kind.h>
#include <lh/core/xlsx/strings.h>

/**
 * @struct lh_xlsx_cell
 * @brief One cell, as views into the tree it was read from. Fields via
 *        ::lh_xlsx_cell_fields.
 */
struct lh_xlsx_cell
{
    /** Members: ::lh_xlsx_cell_fields. */
    lh_xlsx_cell_fields(lh_str_view_t, lh_xlsx_cell_kind_t, lh_str_view_t,
                        const lh_web_xml_node_t *);
};
/** @copybrief lh_xlsx_cell */
typedef struct lh_xlsx_cell lh_xlsx_cell_t;

/* ── accessors ───────────────────────────────────────────────────────────── */

LH_COMPILER_EXTERN_C_BEGIN

/** The text of the `r` attribute of @p self; empty when it has none. */
lh_str_view_t
lh_xlsx_cell_get_ref(const lh_xlsx_cell_t *self);

/** Make @p ref the reference of @p self; borrowed, it must outlive @p self. */
lh_void
lh_xlsx_cell_set_ref(lh_xlsx_cell_t *self, lh_str_view_t ref);

/** What the `t` attribute of @p self says its value is. */
lh_xlsx_cell_kind_t
lh_xlsx_cell_get_kind(const lh_xlsx_cell_t *self);

/** Make @p kind the kind of @p self, touching nothing else. */
lh_void
lh_xlsx_cell_set_kind(lh_xlsx_cell_t *self, lh_xlsx_cell_kind_t kind);

/** The text of the `<v>` child of @p self; empty for an inline string. */
lh_str_view_t
lh_xlsx_cell_get_value(const lh_xlsx_cell_t *self);

/** Make @p value the value of @p self; borrowed, it must outlive @p self. */
lh_void
lh_xlsx_cell_set_value(lh_xlsx_cell_t *self, lh_str_view_t value);

/** The `<is>` element of an inline-string @p self; ::lh_null for any other kind. */
const lh_web_xml_node_t *
lh_xlsx_cell_get_item(const lh_xlsx_cell_t *self);

/** Make @p item the inline item of @p self; borrowed, it must outlive @p self. */
lh_void
lh_xlsx_cell_set_item(lh_xlsx_cell_t *self, const lh_web_xml_node_t *item);

/* ── state ───────────────────────────────────────────────────────────────── */

/**
 * @brief Set @p self to a cell that holds nothing: no reference, no value, no
 *        item, and the kind a cell without a `t` attribute has
 *        (::lh_xlsx_cell_kind_number).
 *
 * Nothing is allocated. An initialized cell is a value: it may be copied, and it
 * must not outlive the tree its views point into.
 *
 * @param self Cell to initialize; must not be ::lh_null.
 */
lh_void
lh_xlsx_cell_init(lh_xlsx_cell_t *self);

/**
 * @brief True when @p self has a reference to place it by.
 *
 * @param self Cell to inspect; must not be ::lh_null.
 * @return ::lh_bool_true when the `r` attribute was there, ::lh_bool_false
 *         otherwise.
 */
lh_bool_t
lh_xlsx_cell_has_ref(const lh_xlsx_cell_t *self);

/**
 * @brief True when @p self holds something to append: a `<v>` text or an
 *        inline item.
 *
 * @param self Cell to inspect; must not be ::lh_null.
 * @return ::lh_bool_true when ::lh_xlsx_cell_try_append_value would append
 *         anything, ::lh_bool_false for a blank cell.
 */
lh_bool_t
lh_xlsx_cell_has_value(const lh_xlsx_cell_t *self);

/**
 * @brief True when @p self is a @p kind.
 *
 * @param self Cell to inspect; must not be ::lh_null.
 * @param kind Kind to compare with.
 * @return ::lh_bool_true when the kinds are equal, ::lh_bool_false otherwise.
 */
lh_bool_t
lh_xlsx_cell_has_kind(const lh_xlsx_cell_t *self, lh_xlsx_cell_kind_t kind);

/**
 * @brief The kind a `t` attribute of @p type stands for.
 *
 * `n` is ::lh_xlsx_cell_kind_number, `s` ::lh_xlsx_cell_kind_shared,
 * `inlineStr` ::lh_xlsx_cell_kind_inline, `str` ::lh_xlsx_cell_kind_string,
 * `b` ::lh_xlsx_cell_kind_bool. An empty @p type — a cell without the
 * attribute — is a number, as the format says; anything else is
 * ::lh_xlsx_cell_kind_unknown.
 *
 * @param type Text of the `t` attribute; borrowed.
 * @return The kind, never a failure.
 */
lh_xlsx_cell_kind_t
lh_xlsx_cell_kind_from_type(lh_str_view_t type);

/* ── reading ─────────────────────────────────────────────────────────────── */

/**
 * @brief Read the `<c>` element @p node into @p self.
 *
 * Reads `r` and `t`, the text of the `<v>` child and the `<is>` child. @p self
 * is set first (::lh_xlsx_cell_init) and then filled, so a caller that reads a
 * cell and then walks on does not have to initialize it.
 *
 * @param self Cell to fill; must not be ::lh_null. Every view it gets points
 *             into the tree @p node lives in, which must outlive @p self.
 * @param node Element to read; must not be ::lh_null.
 * @return ::lh_bool_true when @p node is a `<c>` element and @p self was
 *         filled, ::lh_bool_false otherwise (@p self is then left
 *         initialized and empty).
 */
lh_bool_t
lh_xlsx_cell_try_read(lh_xlsx_cell_t *self, const lh_web_xml_node_t *node);

/**
 * @brief ::lh_xlsx_cell_try_read followed by a runtime check.
 *
 * @param self Cell to fill; must not be ::lh_null.
 * @param node Element to read; must not be ::lh_null.
 *
 * @fails ::lh_runtime_error_code_invalid_argument
 *        @p node is not a `<c>` element.
 */
lh_void
lh_xlsx_cell_read(lh_xlsx_cell_t *self, const lh_web_xml_node_t *node);

/* ── values ──────────────────────────────────────────────────────────────── */

/**
 * @brief Append the text @p self holds, as it is written, to @p out.
 *
 * A `shared` cell appends its index as text (`12` for `<v>12</v>`); an inline
 * string appends every run of its `<is>`; every other kind appends the text of
 * `<v>`. Appends, so a caller that wants one string for a whole row keeps what
 * is already there.
 *
 * @param self Cell to read; must not be ::lh_null.
 * @param out  String to append to; must not be ::lh_null and must be
 *             initialized. Untouched when @p self holds no value.
 * @return ::lh_bool_true when something was appended, ::lh_bool_false when
 *         @p self is a blank cell (::lh_xlsx_cell_has_value).
 */
lh_bool_t
lh_xlsx_cell_try_append_value(const lh_xlsx_cell_t *self, lh_str_t *out);

/**
 * @brief ::lh_xlsx_cell_try_append_value followed by a runtime check.
 *
 * @param self Cell to read; must not be ::lh_null.
 * @param out  String to append to; must not be ::lh_null.
 *
 * @fails ::lh_runtime_error_code_out_of_range
 *        @p self holds no value.
 */
lh_void
lh_xlsx_cell_append_value(const lh_xlsx_cell_t *self, lh_str_t *out);

/**
 * @brief Append the text @p self stands for to @p out, with a `shared` cell
 *        looked up in @p strings.
 *
 * What ::lh_xlsx_cell_try_append_value appends, except that a `shared` cell
 * appends the string its index names in @p strings instead of the index. A
 * `shared` cell whose `<v>` is not a decimal index, or names a string @p strings
 * does not hold, has nothing to append and is reported as such.
 *
 * @param self    Cell to read; must not be ::lh_null.
 * @param strings Shared strings table of the workbook @p self belongs to; must
 *                not be ::lh_null. Borrowed: the text appended is copied into
 *                @p out.
 * @param out     String to append to; must not be ::lh_null and must be
 *                initialized. Untouched on failure.
 * @return ::lh_bool_true when something was appended, ::lh_bool_false when
 *         @p self holds no value or its shared index names no string.
 */
lh_bool_t
lh_xlsx_cell_try_append_resolved(const lh_xlsx_cell_t *self, const lh_xlsx_strings_t *strings,
                                 lh_str_t *out);

/**
 * @brief ::lh_xlsx_cell_try_append_resolved followed by a runtime check.
 *
 * @param self    Cell to read; must not be ::lh_null.
 * @param strings Shared strings table; must not be ::lh_null.
 * @param out     String to append to; must not be ::lh_null.
 *
 * @fails ::lh_runtime_error_code_out_of_range
 *        @p self holds no value, or its shared index names no string.
 */
lh_void
lh_xlsx_cell_append_resolved(const lh_xlsx_cell_t *self, const lh_xlsx_strings_t *strings,
                             lh_str_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XLSX_CELL_H */
