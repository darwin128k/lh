/**
 * @file inline.h
 * @brief Non-owning Markdown inline span scanner: ::lh_md_inline_t.
 *
 * Pure data core without OS or dynamic allocation. Scans UTF-8 inline text
 * one span at a time via ::lh_md_inline_next, producing source byte ranges
 * `[start, end)` and inner ::lh_str_view_t slices (`content`, `target`).
 */

#ifndef LH_MD_INLINE_H
#define LH_MD_INLINE_H

#include <lh/core/md/inline/fields.h>
#include <lh/core/md/inline/kind.h>
#include <lh/core/str/view.h>

/**
 * @struct lh_md_inline
 * @brief One scanned inline Markdown span with non-owning views.
 */
struct lh_md_inline
{
    /** Members: ::lh_md_inline_fields. */
    lh_md_inline_fields(lh_md_inline_kind_t, lh_usize_t, lh_str_view_t);
};

/** @copybrief lh_md_inline */
typedef struct lh_md_inline lh_md_inline_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Inline span kind of @p self. */
lh_md_inline_kind_t
lh_md_inline_get_kind(const lh_md_inline_t *self);

/** @brief Start byte offset of @p self in the scanned inline text. */
lh_usize_t
lh_md_inline_get_start(const lh_md_inline_t *self);

/** @brief End byte offset (exclusive) of @p self in the scanned inline text. */
lh_usize_t
lh_md_inline_get_end(const lh_md_inline_t *self);

/** @brief Inner text view (without inline syntax markers). */
lh_str_view_t
lh_md_inline_get_content(const lh_md_inline_t *self);

/** @brief Target URL view for links and images, or empty. */
lh_str_view_t
lh_md_inline_get_target(const lh_md_inline_t *self);

/**
 * @brief Scan the next inline span from @p source starting at `*offset`,
 *        advancing `*offset` past the span.
 *
 * Returns ::lh_bool_false when `*offset >= source.size`.
 */
lh_bool_t
lh_md_inline_next(lh_str_view_t source, lh_usize_t *offset, lh_md_inline_t *out_inline);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MD_INLINE_H */
