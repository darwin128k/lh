/**
 * @file block.h
 * @brief Non-owning Markdown block scanner: ::lh_md_block_t.
 *
 * Pure data core without OS or dynamic allocation. Scans UTF-8 Markdown text
 * one block at a time via ::lh_md_block_next, producing source byte ranges
 * `[start, end)` and inner ::lh_str_view_t slices (`content`, `info`).
 */

#ifndef LH_MD_BLOCK_H
#define LH_MD_BLOCK_H

#include <lh/core/md/block/fields.h>
#include <lh/core/md/block/kind.h>
#include <lh/core/str/view.h>

/**
 * @struct lh_md_block
 * @brief One scanned Markdown block with non-owning views into the source text.
 */
struct lh_md_block
{
    /** Members: ::lh_md_block_fields. */
    lh_md_block_fields(lh_md_block_kind_t, lh_usize_t, lh_str_view_t, lh_u8_t, lh_bool_t);
};

/** @copybrief lh_md_block */
typedef struct lh_md_block lh_md_block_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Block kind of @p self. */
lh_md_block_kind_t
lh_md_block_get_kind(const lh_md_block_t *self);

/** @brief Start byte offset of @p self in the source document. */
lh_usize_t
lh_md_block_get_start(const lh_md_block_t *self);

/** @brief End byte offset (exclusive) of @p self in the source document. */
lh_usize_t
lh_md_block_get_end(const lh_md_block_t *self);

/** @brief Inner content view (without block syntax markers). */
lh_str_view_t
lh_md_block_get_content(const lh_md_block_t *self);

/** @brief Auxiliary info view (e.g. code fence language), or empty. */
lh_str_view_t
lh_md_block_get_info(const lh_md_block_t *self);

/** @brief Heading level `1..6` (or `0` for non-headings). */
lh_u8_t
lh_md_block_get_level(const lh_md_block_t *self);

/** @brief True when a list item is ordered (`1.`). */
lh_bool_t
lh_md_block_is_ordered(const lh_md_block_t *self);

/**
 * @brief Scan the next top-level Markdown block from @p source starting at
 *        `*offset`, advancing `*offset` past the block.
 *
 * Skips leading blank lines. Returns ::lh_bool_false when no more blocks remain.
 */
lh_bool_t
lh_md_block_next(lh_str_view_t source, lh_usize_t *offset, lh_md_block_t *out_block);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MD_BLOCK_H */
