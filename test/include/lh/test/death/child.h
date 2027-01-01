/**
 * @file child.h
 * @brief A process that runs one statement: ::lh_test_death_child_t, the system's part.
 */

#ifndef LH_TEST_DEATH_CHILD_H
#define LH_TEST_DEATH_CHILD_H

#include <lh/core/bool.h>
#include <lh/test/entry.h>

/**
 * @def LH_TEST_DEATH_CHILD_OUTPUT_MAX
 * @brief How much of the error output of a child is kept, in bytes.
 */
#define LH_TEST_DEATH_CHILD_OUTPUT_MAX 4096U

/**
 * @struct lh_test_death_child
 * @brief How a child ended.
 */
struct lh_test_death_child
{
    /** ::lh_bool_false when there was no child to watch. */
    lh_bool_t started;
    /** ::lh_bool_true when it ended with 0: the statement came back. */
    lh_bool_t survived;
    /** The beginning of what it wrote to its error output, with a NUL after it. */
    lh_char_t output[LH_TEST_DEATH_CHILD_OUTPUT_MAX + 1U];
    /** Number of bytes in @ref output. */
    lh_usize_t size;
};

/** @copybrief lh_test_death_child */
typedef struct lh_test_death_child lh_test_death_child_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Keep @p size more bytes of the error output, as far as there is room. */
lh_void
lh_test_death_child_append(lh_test_death_child_t *self, const lh_char_t *bytes, lh_usize_t size);

/**
 * @brief Run check @p index of @p entry in a child and wait for its end.
 *
 * @param self  Filled in the parent.
 * @param entry The running test.
 * @param index Number of the check in it, from 0.
 * @return ::lh_bool_true in a child that goes on from here.
 */
lh_bool_t
lh_test_death_child_start(lh_test_death_child_t *self, const lh_test_entry_t *entry,
                          lh_uint_t index);

/** @brief Prepare the program: a crash must not wait for somebody to close a window. */
lh_void lh_test_death_child_prepare(lh_void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_DEATH_CHILD_H */
