/**
 * @file header.h
 * @brief The header in front of one chunk of commands: ::lh_draw_chunk_header_t.
 *
 * A chunk is the commands one producer (an entity, a part of one) recorded
 * together, like a PaintChunk of Chrome. Its header says how many bytes of
 * commands follow, where they can draw and how they may be treated. With the
 * ink rect a player skips a whole chunk that misses the damaged region
 * without reading a single command of it.
 *
 * Stored, the header is ::LH_DRAW_CHUNK_HEADER_PACKED_SIZE bytes, little-endian:
 *
 * | offset | bytes | field                                    |
 * |--------|-------|------------------------------------------|
 * | 0      | 2     | size of the commands, `u16`              |
 * | 2      | 8     | ink: x, y, width, height, `s16` each     |
 * | 10     | 1     | flags (lh/core/draw/chunk/flags.h)       |
 * | 11     | 1     | reserved, always `0`                     |
 *
 * The canvas (lh/core/draw/canvas.h) measures the ink and writes the header;
 * the reader (lh/core/draw/reader.h) reads it back. It owns nothing.
 */

#ifndef LH_DRAW_CHUNK_HEADER_H
#define LH_DRAW_CHUNK_HEADER_H

#include <lh/core/draw/chunk/flags.h>
#include <lh/core/draw/chunk/header/fields.h>
#include <lh/core/draw/rect.h>

/**
 * @def LH_DRAW_CHUNK_HEADER_PACKED_SIZE
 * @brief Bytes of one stored header.
 */
#define LH_DRAW_CHUNK_HEADER_PACKED_SIZE (2U + LH_DRAW_RECT_PACKED_SIZE + 2U)

/**
 * @def LH_DRAW_CHUNK_HEADER_MAX_SIZE
 * @brief The most bytes of commands one chunk can hold: the size is a `u16`.
 */
#define LH_DRAW_CHUNK_HEADER_MAX_SIZE 0xFFFFU

/**
 * @struct lh_draw_chunk_header
 * @brief The header of one chunk in memory.
 */
struct lh_draw_chunk_header
{
    /** Members: ::lh_draw_chunk_header_fields. */
    lh_draw_chunk_header_fields(lh_u16_t, lh_math_rect_t, lh_draw_chunk_flags_t);
};

/** @copybrief lh_draw_chunk_header */
typedef struct lh_draw_chunk_header lh_draw_chunk_header_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Bytes of the commands after the header. */
lh_u16_t
lh_draw_chunk_header_get_size(const lh_draw_chunk_header_t *self);

/** @brief Store the bytes of the commands after the header. */
lh_void
lh_draw_chunk_header_set_size(lh_draw_chunk_header_t *self, lh_u16_t size);

/** @brief The rectangle the commands can touch, in list coordinates. */
const lh_math_rect_t *
lh_draw_chunk_header_get_ink(const lh_draw_chunk_header_t *self);

/** @brief The ink rectangle, to change in place. */
lh_math_rect_t *
lh_draw_chunk_header_get_ink_mut(lh_draw_chunk_header_t *self);

/** @brief The `LH_DRAW_CHUNK_FLAG_*` bits. */
lh_draw_chunk_flags_t
lh_draw_chunk_header_get_flags(const lh_draw_chunk_header_t *self);

/** @brief Store the `LH_DRAW_CHUNK_FLAG_*` bits. */
lh_void
lh_draw_chunk_header_set_flags(lh_draw_chunk_header_t *self, lh_draw_chunk_flags_t flags);

/** @brief Fill @p self: @p size bytes of commands, drawing inside @p ink, with @p flags. */
lh_void
lh_draw_chunk_header_init(lh_draw_chunk_header_t *self, lh_u16_t size, const lh_math_rect_t *ink,
                          lh_draw_chunk_flags_t flags);

/** @brief True when the ink of @p self fits the format (::lh_draw_rect_is_packable). */
lh_bool_t
lh_draw_chunk_header_is_packable(const lh_draw_chunk_header_t *self);

/**
 * @brief Write @p self into @p out by the table in this file.
 *
 * The fast form: the ink is not checked (::lh_draw_chunk_header_is_packable).
 *
 * @param self Header to store.
 * @param out  Destination for exactly ::LH_DRAW_CHUNK_HEADER_PACKED_SIZE bytes.
 */
lh_void
lh_draw_chunk_header_pack(const lh_draw_chunk_header_t *self, lh_byte_ptr out);

/**
 * @brief Read a header written by ::lh_draw_chunk_header_pack into @p self.
 *
 * @param self Header to fill. On failure it is left as it was.
 * @param in   Source of exactly ::LH_DRAW_CHUNK_HEADER_PACKED_SIZE bytes.
 * @return ::lh_bool_false when the reserved byte is not `0` (a newer format or
 *         not a header); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_chunk_header_try_unpack(lh_draw_chunk_header_t *self, const lh_byte_ptr in);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_CHUNK_HEADER_H */
