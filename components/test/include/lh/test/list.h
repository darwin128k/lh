/**
 * @file list.h
 * @brief The tests of one file: ::lh_test_list_t.
 *
 * A file of tests keeps its entries to itself and shows this one object. A program made of
 * several files gives their lists to ::lh_test_main_lists, without a copy and without a heap.
 *
 * @code{.c}
 * static const lh_test_entry_t entries[] = {
 *     lh_test_entry_of(date, a_leap_year_has_366_days),
 * };
 *
 * const lh_test_list_t lh_core_date_tests = lh_test_list_initializer(entries);
 * @endcode
 */

#ifndef LH_TEST_LIST_H
#define LH_TEST_LIST_H

#include <lh/core/size.h>
#include <lh/test/entry.h>
#include <lh/test/entry/initializer.h>
#include <lh/test/list/initializer.h>

/**
 * @struct lh_test_list
 * @brief Entries that live elsewhere, and their number.
 */
struct lh_test_list
{
    /** The first entry; may be ::lh_null when there is none. */
    const lh_test_entry_t *entries;
    /** Number of entries. */
    lh_usize_t count;
};

/** @copybrief lh_test_list */
typedef struct lh_test_list lh_test_list_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Number of entries. */
lh_usize_t
lh_test_list_get_count(const lh_test_list_t *self);

/** @brief Entry @p index, which is less than their number. */
const lh_test_entry_t *
lh_test_list_get_entry(const lh_test_list_t *self, lh_usize_t index);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_LIST_H */
