#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>
#include <lh/version.h>

// The header stands alone: the preprocessor knows the numbers before anything else of lh.
#if !defined(LH_VERSION_MAJOR) || !defined(LH_VERSION_MINOR) || !defined(LH_VERSION_PATCH)
#    error "lh/version.h does not define the version"
#endif
#if LH_VERSION_MAJOR == 0 && LH_VERSION_MINOR == 0 && LH_VERSION_PATCH == 0
#    error "lh/version.h holds no version"
#endif

lh_void
version_header_matches_the_version_file(lh_test_t *test)
{
    lh_test_string_t text = {0};

    lh_test_string_append_number(&text, LH_VERSION_MAJOR);
    lh_test_string_append(&text, ".");
    lh_test_string_append_number(&text, LH_VERSION_MINOR);
    lh_test_string_append(&text, ".");
    lh_test_string_append_number(&text, LH_VERSION_PATCH);
    lh_test_check_string_eq(test, text, LH_TEST_VERSION);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(version_header, matches_the_version_file),
};

const lh_test_list_t lh_version_tests = lh_test_list_initializer(entries);
