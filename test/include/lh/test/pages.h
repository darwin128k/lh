/**
 * @file pages.h
 * @brief Pages of memory with their own rights: ::lh_test_pages_t.
 *
 * For tests of code that must not read past an end: the page after it refuses every
 * access. Taken from the system directly, so that the tests of the core have it in a
 * build of LH without the component os too.
 */

#ifndef LH_TEST_PAGES_H
#define LH_TEST_PAGES_H

#include <lh/core/bool.h>
#include <lh/core/byte.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>
#include <lh/core/void.h>

/**
 * @struct lh_test_pages
 * @brief Pages that lie in a row, readable and writable at first.
 */
struct lh_test_pages
{
    /** The first page, or ::lh_null when the system gave none. */
    lh_byte_t *begin;
    /** Size of one page. */
    lh_usize_t page_size;
    /** Number of pages. */
    lh_usize_t count;
};

/** @copybrief lh_test_pages */
typedef struct lh_test_pages lh_test_pages_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Take @p count pages; `begin` is ::lh_null when there are none. */
lh_void
lh_test_pages_init(lh_test_pages_t *self, lh_usize_t count);

/** @brief Give the pages back. */
lh_void
lh_test_pages_deinit(lh_test_pages_t *self);

/** @brief Size of all the pages. */
lh_usize_t
lh_test_pages_get_size(const lh_test_pages_t *self);

/** @brief Refuse every access to the page at @p index. */
lh_bool_t
lh_test_pages_protect(lh_test_pages_t *self, lh_usize_t index);

/** @brief Ask the system for read and execute rights; ::lh_bool_false when it forbids them. */
lh_bool_t
lh_test_pages_make_executable(lh_test_pages_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_PAGES_H */
