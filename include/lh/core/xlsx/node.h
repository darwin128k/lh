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
 *        text child.
 *
 * `<v>12</v>` holds `12`, `<t/>` and `<v></v>` hold nothing. Elements,
 * comments and CDATA sections inside @p node are not part of it, and what
 * follows the first text child is not either.
 *
 * @param node Node to read; must not be ::lh_null.
 * @return A view into the tree (references already decoded by the XML reader),
 *         empty when @p node holds no text.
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
