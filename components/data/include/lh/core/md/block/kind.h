/**
 * @file kind.h
 * @brief Markdown block kinds: ::lh_md_block_kind_t.
 */

#ifndef LH_MD_BLOCK_KIND_H
#define LH_MD_BLOCK_KIND_H

/**
 * @enum lh_md_block_kind
 * @brief Top-level Markdown block element kind.
 */
typedef enum lh_md_block_kind
{
    lh_md_block_kind_none = 0,       /**< No block / end of input. */
    lh_md_block_kind_paragraph,      /**< Plain paragraph lines. */
    lh_md_block_kind_heading,        /**< ATX heading (`#` .. `######`). */
    lh_md_block_kind_thematic_break, /**< Horizontal rule (`---`, `***`, `___`). */
    lh_md_block_kind_code_fence,     /**< Fenced code block (```` ``` ```` or `~~~`). */
    lh_md_block_kind_blockquote,     /**< Block quote (`>`). */
    lh_md_block_kind_list_item       /**< Unordered (`-`/`*`/`+`) or ordered (`1.`) item. */
} lh_md_block_kind_t;

#endif /* LH_MD_BLOCK_KIND_H */
