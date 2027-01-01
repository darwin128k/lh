/**
 * @file text.h
 * @brief Write a text of any length for a reader.
 *
 * ::lh_io_writer_print formats into a small buffer and refuses a longer line. An
 * expression or a compared text may be longer, so the messages of a run go out in pieces
 * through this.
 */

#ifndef LH_TEST_TEXT_H
#define LH_TEST_TEXT_H

#include <lh/core/io/writer.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Write the NUL-terminated @p text, `(null)` for ::lh_null.
 *
 * @return ::lh_bool_false when @p writer refuses it.
 */
lh_bool_t
lh_test_text_write(lh_io_writer_t *writer, lh_str_cptr text);

/**
 * @brief Number of characters of the NUL-terminated @p text, `0` for ::lh_null.
 */
lh_usize_t
lh_test_text_get_size(lh_str_cptr text);

/**
 * @brief Write @p size bytes: printable ASCII as it is, every other one as `\\xNN`.
 *
 * @return ::lh_bool_false when @p writer refuses them.
 */
lh_bool_t
lh_test_text_write_bytes(lh_io_writer_t *writer, const lh_byte_t *bytes, lh_usize_t size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_TEXT_H */
