/**
 * @file record.h
 * @brief A writer that keeps what it gets: ::lh_test_record_t.
 *
 * For the tests of whatever writes through a ::lh_io_writer_t: give it
 * ::lh_test_record_get_writer and check the text with ::lh_test_check_record. The room is the
 * caller's; a write that does not fit is refused like on a full device.
 */

#ifndef LH_TEST_RECORD_H
#define LH_TEST_RECORD_H

#include <lh/core/io/writer.h>
#include <lh/test/check.h>

/**
 * @struct lh_test_record
 * @brief The text so far, and the writer that adds to it. Not copied: the writer points here.
 */
struct lh_test_record
{
    /** The caller's room; what was written is NUL-terminated. */
    lh_char_t *text;
    /** Size of @ref text, the NUL included. */
    lh_usize_t capacity;
    /** Bytes written since the last ::lh_test_record_clear. */
    lh_usize_t size;
    /** Number of writes since ::lh_test_record_init. */
    lh_usize_t writes;
    /** Refuse every write, like a device that is gone. */
    lh_bool_t broken;
    /** Adds to this record. */
    lh_io_writer_t writer;
};

/** @copybrief lh_test_record */
typedef struct lh_test_record lh_test_record_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Start with nothing written.
 *
 * @param self     The record; stays where it is as long as its writer is used.
 * @param text     Room for the text, borrowed.
 * @param capacity Size of @p text, at least 1.
 */
lh_void
lh_test_record_init(lh_test_record_t *self, lh_char_t *text, lh_usize_t capacity);

/** @brief The writer that adds to @p self. */
lh_io_writer_t *
lh_test_record_get_writer(lh_test_record_t *self);

/** @brief What was written, NUL-terminated. */
lh_str_cptr
lh_test_record_get_text(const lh_test_record_t *self);

/** @brief Number of bytes written. */
lh_usize_t
lh_test_record_get_size(const lh_test_record_t *self);

/** @brief Number of writes, those of an earlier text included. */
lh_usize_t
lh_test_record_get_writes(const lh_test_record_t *self);

/** @brief Whether every write is refused from now on. */
lh_void
lh_test_record_set_broken(lh_test_record_t *self, lh_bool_t broken);

/** @brief Forget the text. */
lh_void
lh_test_record_clear(lh_test_record_t *self);

/** @brief ::lh_io_write_fn; @p self is a ::lh_test_record_t. */
lh_ssize_t
lh_test_record_write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size);

/**
 * @brief Check that the text is @p text, and forget it.
 *
 * @return Whether it was, so that a caller can stop.
 */
lh_bool_t
lh_test_record_check_at(lh_test_t *test, lh_test_record_t *self, lh_str_cptr text, lh_str_cptr file,
                        lh_uint_t line, lh_str_cptr expression);

LH_COMPILER_EXTERN_C_END

/**
 * @def lh_test_check_record(test, record, text)
 * @brief What @p record, an address, got since the last time is @p text.
 */
#define lh_test_check_record(test, record, text)                                                   \
    ((lh_void)lh_test_record_check_at((test), (record), (text), __FILE__, __LINE__,                \
                                      #record " == " #text))

#endif /* LH_TEST_RECORD_H */
