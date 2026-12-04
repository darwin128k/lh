/**
 * @file strings.h
 * @brief The shared strings table of a workbook (`xl/sharedStrings.xml`,
 *        ::lh_xlsx_strings_t).
 *
 * A workbook keeps every string it uses more than once in one table, and a cell
 * of kind ::lh_xlsx_cell_kind_shared names a string by its index there. The
 * table is an array of ::lh_str_t in the order the `<si>` elements are written,
 * so index 0 is the first `<si>` of the part. An `<si>` is one run of text or
 * several rich-text runs; ::lh_xlsx_item_append_text reads both, and the table
 * holds the text they make.
 *
 * The table **owns its strings**: it copies the text out of the tree, so the
 * tree may be deinitialized as soon as the part is read. Every block it makes,
 * grows and frees comes from the ::lh_memory_allocator_t named at
 * ::lh_xlsx_strings_init, which must outlive it — a pool over a static buffer
 * on a board with no heap, an arena, a module's sandbox.
 *
 * Reading a part has two forms: from a tree the caller already built
 * (::lh_xlsx_strings_try_read) and from the bytes of the part
 * (::lh_xlsx_strings_try_read_text, which builds a tree of its own and frees it
 * again). Both append to what the table already holds, so reading two parts
 * into one table keeps the order they were read in.
 *
 * Example usage:
 * @code{.c}
 * lh_xlsx_strings_t strings;
 *
 * lh_xlsx_strings_init(&strings, allocator);
 * if (lh_xlsx_strings_try_read_text(&strings, part)) {
 *     const lh_str_t *name = lh_xlsx_strings_get(&strings, 0U);
 * }
 * lh_xlsx_strings_deinit(&strings);
 * @endcode
 *
 * @see lh/core/xlsx/item.h
 * @see lh/core/xlsx/cell.h
 */

#ifndef LH_XLSX_STRINGS_H
#define LH_XLSX_STRINGS_H

#include <lh/core/str.h>
#include <lh/core/web/xml/reader.h>
#include <lh/core/xlsx/strings/fields.h>

/**
 * @struct lh_xlsx_strings
 * @brief The owned table of shared strings. Fields via
 *        ::lh_xlsx_strings_fields.
 */
struct lh_xlsx_strings
{
    /** Members: ::lh_xlsx_strings_fields. */
    lh_xlsx_strings_fields(lh_array_t);
};
/** @copybrief lh_xlsx_strings */
typedef struct lh_xlsx_strings lh_xlsx_strings_t;

/* ── accessors ───────────────────────────────────────────────────────────── */

LH_COMPILER_EXTERN_C_BEGIN

/** The array of strings @p self owns, to change. */
lh_array_t *
lh_xlsx_strings_get_table_mut(lh_xlsx_strings_t *self);

/** The array of strings @p self owns. */
const lh_array_t *
lh_xlsx_strings_get_table(const lh_xlsx_strings_t *self);

/** The allocator that makes, grows and frees every block of @p self. */
lh_memory_allocator_t *
lh_xlsx_strings_get_allocator_mut(const lh_xlsx_strings_t *self);

/** How many strings @p self holds. */
lh_usize_t
lh_xlsx_strings_get_size(const lh_xlsx_strings_t *self);

/* ── lifetime ────────────────────────────────────────────────────────────── */

/**
 * @brief Set @p self to an empty table whose blocks come from @p allocator.
 *
 * Nothing is allocated until the first string is appended. @p allocator must
 * outlive @p self: every growth and ::lh_xlsx_strings_deinit go through it.
 *
 * @param self      Table to initialize; must not be ::lh_null.
 * @param allocator Allocator of the table and of every string in it; must not
 *                  be ::lh_null.
 */
lh_void
lh_xlsx_strings_init(lh_xlsx_strings_t *self, lh_memory_allocator_t *allocator);

/**
 * @brief Free every string @p self holds and the table itself, through its
 *        allocator, and leave it empty.
 *
 * @p self may be initialized again afterwards. The allocator stays the caller's.
 *
 * @param self Table to deinitialize; must not be ::lh_null.
 */
lh_void
lh_xlsx_strings_deinit(lh_xlsx_strings_t *self);

/* ── strings ─────────────────────────────────────────────────────────────── */

/**
 * @brief Append a copy of @p text as the last string of @p self.
 *
 * @param self Table to append to; must not be ::lh_null and must be
 *             initialized. On a failed allocation it stays as it was.
 * @param text Text to copy; borrowed, and it may be empty (an empty string is
 *             a string, and its index still counts).
 *
 * @fails ::lh_runtime_error_code_memory_not_allocated
 *        the allocator could not make room, as for any lh allocation.
 */
lh_void
lh_xlsx_strings_append(lh_xlsx_strings_t *self, lh_str_view_t text);

/**
 * @brief Append the text of the item @p item as the last string of @p self.
 *
 * What ::lh_xlsx_item_append_text reads from an `<si>` (or an `<is>`) element,
 * copied into a string of @p self.
 *
 * @param self Table to append to; must not be ::lh_null and must be
 *             initialized. On a failed allocation it stays as it was.
 * @param item The `<si>` element to read; must not be ::lh_null. Borrowed: its
 *             text is copied, so the tree may go afterwards.
 *
 * @fails ::lh_runtime_error_code_memory_not_allocated
 *        the allocator could not make room, as for any lh allocation.
 */
lh_void
lh_xlsx_strings_append_item(lh_xlsx_strings_t *self, const lh_web_xml_node_t *item);

/**
 * @brief The string at @p index, or ::lh_null.
 *
 * @param self  Table to read; must not be ::lh_null.
 * @param index Index of the string, as a cell's shared index names it.
 * @return That string, owned by @p self and valid until @p self changes or is
 *         deinitialized; ::lh_null when @p self holds no such string.
 */
const lh_str_t *
lh_xlsx_strings_try_get(const lh_xlsx_strings_t *self, lh_usize_t index);

/**
 * @brief The string at @p index.
 *
 * ::lh_xlsx_strings_try_get followed by a runtime check.
 *
 * @param self  Table to read; must not be ::lh_null.
 * @param index Index of the string; must be below ::lh_xlsx_strings_get_size.
 * @return That string, owned by @p self.
 *
 * @fails ::lh_runtime_error_code_out_of_range
 *        @p self holds no string at @p index.
 */
const lh_str_t *
lh_xlsx_strings_get(const lh_xlsx_strings_t *self, lh_usize_t index);

/* ── reading ─────────────────────────────────────────────────────────────── */

/**
 * @brief Read the shared strings of the document @p document into @p self.
 *
 * Looks for the `<sst>` element among the children of @p document and appends
 * the text of every `<si>` in it, in order. Anything else in the document — the
 * XML declaration, comments, `<rPh>` phonetic guides inside an item — is not a
 * string and is skipped. Appends to what @p self already holds.
 *
 * @param self     Table to append to; must not be ::lh_null and must be
 *                 initialized. On false it keeps what it held.
 * @param document The parsed `sharedStrings.xml` part; must not be ::lh_null.
 *                 Borrowed: the text is copied.
 * @return ::lh_bool_true when the strings were appended, ::lh_bool_false when
 *         @p document has no `<sst>` element.
 */
lh_bool_t
lh_xlsx_strings_try_read(lh_xlsx_strings_t *self, const lh_web_xml_node_t *document);

/**
 * @brief ::lh_xlsx_strings_try_read followed by a runtime check.
 *
 * @param self     Table to append to; must not be ::lh_null.
 * @param document The parsed part; must not be ::lh_null.
 *
 * @fails ::lh_runtime_error_code_invalid_argument
 *        @p document has no `<sst>` element.
 */
lh_void
lh_xlsx_strings_read(lh_xlsx_strings_t *self, const lh_web_xml_node_t *document);

/**
 * @brief Read the shared strings of the part @p xml into @p self.
 *
 * Parses @p xml with ::lh_web_xml_reader_read and hands the tree to
 * ::lh_xlsx_strings_try_read; the tree is deinitialized before returning, since
 * the table copies what it keeps. Appends to what @p self already holds.
 *
 * @param self Table to append to; must not be ::lh_null and must be
 *             initialized. On false it keeps what it held.
 * @param xml  Bytes of the `sharedStrings.xml` part; borrowed for the call.
 * @return ::lh_bool_true when the strings were appended, ::lh_bool_false when
 *         @p xml is not a well-formed XML document or has no `<sst>` element
 *         (see ::lh_web_xml_reader_get_error for what the reader stopped on).
 */
lh_bool_t
lh_xlsx_strings_try_read_text(lh_xlsx_strings_t *self, lh_str_view_t xml);

/**
 * @brief ::lh_xlsx_strings_try_read_text followed by a runtime check.
 *
 * @param self Table to append to; must not be ::lh_null.
 * @param xml  Bytes of the part; borrowed for the call.
 *
 * @fails ::lh_runtime_error_code_invalid_argument
 *        @p xml is not a well-formed XML document, or has no `<sst>` element.
 */
lh_void
lh_xlsx_strings_read_text(lh_xlsx_strings_t *self, lh_str_view_t xml);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XLSX_STRINGS_H */
