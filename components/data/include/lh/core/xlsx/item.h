/**
 * @file item.h
 * @brief The text of a shared-string item of a workbook (`<si>`, `<is>`),
 *        plain or split into rich-text runs (::lh_xlsx_item_*).
 *
 * A string in an `.xlsx` workbook is written either as one run of text
 * (`<si><t>Егор</t></si>`) or as a sequence of rich-text runs, each with its
 * own formatting (`<si><r><rPr><b/></rPr><t>Е</t></r><r><t>гор</t></r></si>`).
 * The item element is the same shape in `xl/sharedStrings.xml` (`<si>`) and
 * inside an inline-string cell (`<is>`), so one reader serves both.
 *
 * ::lh_xlsx_item_append_text appends the text of an item to a string the
 * caller owns: every `<t>` directly inside the item, and every `<t>` inside its
 * `<r>` runs, in the order they are written. A `<t>` may hold its characters as
 * text, as a CDATA section or as both in a row — all of it is the string
 * (::lh_xlsx_node_append_content). Anything else in the item — the `<rPr>`
 * formatting of a run, the `<rPh>` phonetic guide Excel writes for East Asian
 * text — is not text of the string and is not appended.
 *
 * Nothing is allocated here beyond what the caller's string grows by, and
 * nothing is copied twice: the text is appended straight from the tree, which
 * must outlive the call.
 *
 * @see lh/core/xlsx/strings.h
 * @see lh/core/xlsx/cell.h
 */

#ifndef LH_XLSX_ITEM_H
#define LH_XLSX_ITEM_H

#include <lh/core/web/xml/node.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Append the text of the item @p item to @p out.
 *
 * Appends, so a caller that wants several items in one string keeps what is
 * already there; an item without a single `<t>` appends nothing, which is not
 * an error (an empty `<si/>` is a legal empty string).
 *
 * @param out  String to append to; must not be ::lh_null. It must be
 *             initialized, and it owns whatever it grows by.
 * @param item The `<si>` or `<is>` element to read; must not be ::lh_null. It
 *             is borrowed: @p out copies the characters it wants.
 *
 * @fails ::lh_runtime_error_code_memory_not_allocated
 *        @p out could not grow, as for any lh string.
 */
lh_void
lh_xlsx_item_append_text(lh_str_t *out, const lh_web_xml_node_t *item);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XLSX_ITEM_H */
