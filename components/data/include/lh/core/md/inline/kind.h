/**
 * @file kind.h
 * @brief Markdown inline span kinds: ::lh_md_inline_kind_t.
 */

#ifndef LH_MD_INLINE_KIND_H
#define LH_MD_INLINE_KIND_H

/**
 * @enum lh_md_inline_kind
 * @brief Inline Markdown span kind.
 */
typedef enum lh_md_inline_kind
{
    lh_md_inline_kind_none = 0,      /**< No span / end of input. */
    lh_md_inline_kind_text,          /**< Plain unformatted text run. */
    lh_md_inline_kind_code,          /**< Inline code span (`` `...` ``). */
    lh_md_inline_kind_italic,        /**< Emphasis (`*...*` or `_..._`). */
    lh_md_inline_kind_bold,          /**< Strong emphasis (`**...**` or `__...__`). */
    lh_md_inline_kind_bold_italic,   /**< Combined (`***...***` or `___...___`). */
    lh_md_inline_kind_strikethrough, /**< Strikethrough (`~~...~~`). */
    lh_md_inline_kind_link,          /**< Hyperlink (`[text](url)`). */
    lh_md_inline_kind_image          /**< Image (`![alt](url)`). */
} lh_md_inline_kind_t;

#endif /* LH_MD_INLINE_KIND_H */
