/**
 * @file member.h
 * @brief What a test puts into a ZIP archive: ::lh_test_zip_member_t.
 */

#ifndef LH_TEST_CORE_ZIP_MEMBER_H
#define LH_TEST_CORE_ZIP_MEMBER_H

#include <lh/core/numeric/fixed/types.h>
#include <lh/core/str.h>

/**
 * @struct lh_test_zip_member
 * @brief A member of an archive.
 */
struct lh_test_zip_member
{
    /** Its name. */
    lh_str_cptr name;
    /** The bytes it holds, a text. */
    lh_str_cptr data;
    /** Its general purpose flags. */
    lh_u16_t flags;
};

/** @copybrief lh_test_zip_member */
typedef struct lh_test_zip_member lh_test_zip_member_t;

#endif /* LH_TEST_CORE_ZIP_MEMBER_H */
