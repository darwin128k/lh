/**
 * @file reader.h
 * @brief Walk a stored display list: ::lh_draw_reader_t.
 *
 * The reader goes through the bytes the canvas (lh/core/draw/canvas.h)
 * wrote: a chunk header, the commands of that chunk, the next header, and
 * so on. It checks every size against the bytes it was given, so a broken
 * or foreign list is reported, never read past.
 *
 * A player reads a header (::lh_draw_reader_try_read_chunk), looks at the
 * ink, and either reads the commands (::lh_draw_reader_try_read_command) or
 * reads the next header at once: the commands left in a chunk are skipped
 * without being read.
 *
 * A read fails in two ways. At the end (::lh_draw_reader_is_end,
 * ::lh_draw_reader_is_chunk_end) there is nothing more; anywhere else a
 * failed read means the bytes are not a valid list.
 *
 * The reader owns nothing: the bytes are the caller's and must stay
 * unchanged while it reads them.
 */

#ifndef LH_DRAW_READER_H
#define LH_DRAW_READER_H

#include <lh/core/draw/chunk/header.h>
#include <lh/core/draw/command.h>
#include <lh/core/draw/reader/fields.h>
#include <lh/core/vm.h>

/**
 * @struct lh_draw_reader
 * @brief Where one reader stands in a display list.
 */
struct lh_draw_reader
{
    /** Members: ::lh_draw_reader_fields. */
    lh_draw_reader_fields(lh_vm_t, lh_usize_t);
};

/** @copybrief lh_draw_reader */
typedef struct lh_draw_reader lh_draw_reader_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Borrow the reader's underlying VM cursor. */
const lh_vm_t *
lh_draw_reader_get_vm(const lh_draw_reader_t *self);

/** @brief Access the reader's mutable VM cursor. */
lh_vm_t *
lh_draw_reader_get_vm_mut(lh_draw_reader_t *self);

/** @brief The stored list. */
const lh_byte_t *
lh_draw_reader_get_data(const lh_draw_reader_t *self);

/** @brief Store the list to read; it is not owned. */
lh_void
lh_draw_reader_set_data(lh_draw_reader_t *self, const lh_byte_t *data);

/** @brief Bytes of the list. */
lh_usize_t
lh_draw_reader_get_size(const lh_draw_reader_t *self);

/** @brief Store the bytes of the list. */
lh_void
lh_draw_reader_set_size(lh_draw_reader_t *self, lh_usize_t size);

/** @brief Where the next command starts, in bytes from the start of the list. */
lh_usize_t
lh_draw_reader_get_offset(const lh_draw_reader_t *self);

/** @brief Store where the next command starts. */
lh_void
lh_draw_reader_set_offset(lh_draw_reader_t *self, lh_usize_t offset);

/** @brief Where the current chunk ends and the next header starts. */
lh_usize_t
lh_draw_reader_get_chunk_end(const lh_draw_reader_t *self);

/** @brief Store where the current chunk ends. */
lh_void
lh_draw_reader_set_chunk_end(lh_draw_reader_t *self, lh_usize_t chunk_end);

/**
 * @brief Start reading @p size bytes at @p data, before the first header.
 *
 * @param self Reader to set up.
 * @param data The stored list; not null unless @p size is `0`. Not owned.
 * @param size Bytes of the list.
 */
lh_void
lh_draw_reader_init(lh_draw_reader_t *self, const lh_byte_t *data, lh_usize_t size);

/** @brief True when no chunk follows the current one: the list is read. */
lh_bool_t
lh_draw_reader_is_end(const lh_draw_reader_t *self);

/** @brief True when the current chunk has no command left (also before the first chunk). */
lh_bool_t
lh_draw_reader_is_chunk_end(const lh_draw_reader_t *self);

/**
 * @brief Read the header of the next chunk into @p header, skipping what is
 *        left of the current one.
 *
 * @param self   Reader to move.
 * @param header Receives the header.
 * @return ::lh_bool_false at the end (::lh_draw_reader_is_end) or when the
 *         bytes there are not a header: fewer than
 *         ::LH_DRAW_CHUNK_HEADER_PACKED_SIZE bytes, a reserved byte that is
 *         not `0`, or a size past the end of the list. The reader does not
 *         move then. ::lh_bool_true otherwise: the commands of the chunk are
 *         next.
 */
lh_bool_t
lh_draw_reader_try_read_chunk(lh_draw_reader_t *self, lh_draw_chunk_header_t *header);

/**
 * @brief Read the next command of the current chunk into @p command.
 *
 * @param self    Reader to move.
 * @param command Receives the command.
 * @return ::lh_bool_false at the end of the chunk
 *         (::lh_draw_reader_is_chunk_end) or when the bytes there are not a
 *         command (::lh_draw_command_try_unpack) or a command runs past the
 *         end of the chunk. The reader does not move then.
 *         ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_reader_try_read_command(lh_draw_reader_t *self, lh_draw_command_t *command);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_READER_H */
