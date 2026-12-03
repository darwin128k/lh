/**
 * @file flags.h
 * @brief Facts about one chunk of commands: ::lh_draw_chunk_flags_t.
 *
 * The flags are one byte of the chunk header (lh/core/draw/chunk/header.h).
 * The canvas stores them as the producer gave them; the machine and the
 * backends read them to skip work.
 */

#ifndef LH_DRAW_CHUNK_FLAGS_H
#define LH_DRAW_CHUNK_FLAGS_H

#include <lh/core/bit/ops.h>
#include <lh/core/byte.h>

/**
 * @typedef lh_draw_chunk_flags_t
 * @brief A set of `LH_DRAW_CHUNK_FLAG_*` bits.
 */
typedef lh_byte_t lh_draw_chunk_flags_t;

/** @brief No flag. */
#define LH_DRAW_CHUNK_FLAG_NONE 0U
/** @brief The chunk covers all of its ink with no transparency: what lies
 *         under the ink need not be drawn. */
#define LH_DRAW_CHUNK_FLAG_OPAQUE lh_bit_mask(0)
/** @brief The chunk draws the same pixels while its bytes stay the same: a
 *         backend may keep the result and reuse it. */
#define LH_DRAW_CHUNK_FLAG_CACHEABLE lh_bit_mask(1)
/** @brief The chunk opens a clip that its children draw inside, up to the
 *         matching unclip: when its ink misses the damage, so do theirs. */
#define LH_DRAW_CHUNK_FLAG_CLIPS_CHILDREN lh_bit_mask(2)
/** @brief The chunk records a translate, a clip or an unclip. A player that
 *         skips the chunk still reads it and applies those, or the chunks after
 *         it would land in the wrong place. The canvas sets it by itself. */
#define LH_DRAW_CHUNK_FLAG_STATE lh_bit_mask(3)

#endif /* LH_DRAW_CHUNK_FLAGS_H */
