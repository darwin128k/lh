/**
 * @file node.h
 * @brief An XML tree node the way the workbook parts need it (::lh_xlsx_node_*).
 *
 * The parts of an `.xlsx` workbook are XML, and this part of LH reads them from
 * a tree built by ::lh_web_xml_reader_read (see `lh/core/xlsx.h`). These are
 * the few questions every reader here asks of a node — is it the element with
 * this name, which child is the one with that name, what does this attribute
 * say, what character data does the node hold — so that the cells, the rows
 * and the shared strings stay small and say what they read.
 *
 * Nothing is copied and nothing is allocated: a view handed back points into
 * the tree, which must outlive it. A missing attribute, a missing child and an
 * element without text are an empty view or ::lh_null, never a failure: a part
 * may leave out anything, and "nothing there" is an answer.
 *
 * An empty element (`<c r="B2" s="3"/>`) counts as an element here, exactly
 * like one written with an end tag: a sheet is sparse and writes its blank
 * cells that way.
 *
 * @see lh/core/web/xml/node.h
 */

#ifndef LH_XLSX_NODE_H
#define LH_XLSX_NODE_H

#include <lh/core/web/xml/node.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief True when @p node is an element named exactly @p name.
 *
 * Both `<name>...</name>` and `<name/>` qualify; text, comments, processing
 * instructions and CDATA sections never do, and a name is compared byte for
 * byte (a namespace prefix is part of it, as in the XML reader).
 *
 * @param node Node of a tree; must not be ::lh_null.
 * @param name Element name to look for.
 * @return ::lh_bool_true when @p node is an element with that name,
 *         ::lh_bool_false otherwise.
 */
lh_bool_t
lh_xlsx_node_is_element(const lh_web_xml_node_t *node, lh_str_view_t name);

/**
 * @brief True when @p node is character data: a text node or a CDATA section.
 *
 * Both are the characters an element holds — `<t>a</t>` and
 * `<t><![CDATA[a]]></t>` say the same thing, and a writer of a workbook part is
 * free to use either. Elements, comments, processing instructions and doctypes
 * are not character data.
 *
 * @param node Node of a tree; must not be ::lh_null.
 * @return ::lh_bool_true when @p node is a text node or a CDATA section,
 *         ::lh_bool_false otherwise.
 */
lh_bool_t
lh_xlsx_node_is_character_data(const lh_web_xml_node_t *node);

/**
 * @brief The first child of @p node that is an element named exactly @p name.
 *
 * @param node Node whose children are searched; must not be ::lh_null.
 * @param name Element name to look for.
 * @return That child, or ::lh_null when @p node has none. The child belongs to
 *         the tree @p node lives in.
 */
const lh_web_xml_node_t *
lh_xlsx_node_find_child(const lh_web_xml_node_t *node, lh_str_view_t name);

/**
 * @brief The character data directly inside @p node: the text of its first
 *        character-data child (::lh_xlsx_node_is_character_data).
 *
 * `<v>12</v>` holds `12`, `<t/>` and `<v></v>` hold nothing, and
 * `<t><![CDATA[12]]></t>` holds `12` as well. Elements, comments and
 * processing instructions inside @p node are not part of it, and what follows
 * the first character-data child is not either: a node that mixes several of
 * them is joined by ::lh_xlsx_node_append_content.
 *
 * @param node Node to read; must not be ::lh_null.
 * @return A view into the tree (references already decoded by the XML reader),
 *         empty when @p node holds no character data.
 */
lh_str_view_t
lh_xlsx_node_get_content(const lh_web_xml_node_t *node);

/**
 * @brief ::lh_xlsx_node_get_content of the first child of @p node named
 *        @p name.
 *
 * @param node Node whose children are searched; must not be ::lh_null.
 * @param name Element name to look for.
 * @return A view into the tree, empty when @p node has no such child or that
 *         child holds no text.
 */
lh_str_view_t
lh_xlsx_node_find_child_content(const lh_web_xml_node_t *node, lh_str_view_t name);

/**
 * @brief Append every character-data child of @p node to @p out, in order.
 *
 * Text nodes and CDATA sections are both character data
 * (::lh_xlsx_node_is_character_data), so `<t>a<![CDATA[b]]>c</t>` appends
 * `abc`; elements, comments and processing instructions append nothing. This is
 * what a string of a workbook wants, where ::lh_xlsx_node_get_content would
 * hand back the first piece only.
 *
 * Nothing is allocated beyond what @p out grows by, and the characters are
 * copied straight from the tree, which must outlive the call.
 *
 * @param out  String to append to; must not be ::lh_null. It must be
 *             initialized, and it owns whatever it grows by.
 * @param node Node to read; must not be ::lh_null. Borrowed: @p out copies the
 *             characters it wants.
 *
 * @fails ::lh_runtime_error_code_memory_not_allocated
 *        @p out could not grow, as for any lh string.
 */
lh_void
lh_xlsx_node_append_content(lh_str_t *out, const lh_web_xml_node_t *node);

/**
 * @brief The value of the attribute @p name of @p node.
 *
 * @param node Node to read; must not be ::lh_null.
 * @param name Attribute name to look for.
 * @return A view into the tree (references already decoded by the XML reader),
 *         empty when @p node has no such attribute.
 */
lh_str_view_t
lh_xlsx_node_get_attr(const lh_web_xml_node_t *node, lh_str_view_t name);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XLSX_NODE_H */
