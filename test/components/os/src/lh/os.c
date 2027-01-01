#include <lh/os.h>
#include <lh/os/error/code.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* A failing check stores its error in the slot and returns false in one call. */
lh_void
os_fail_stores_the_error_and_returns_false(lh_test_t *test)
{
    lh_os_set_last_error_lit(lh_os_error_code_ok, "");
    lh_test_check(test, !lh_os_fail_lit(lh_os_error_code_path_empty, "path is empty"));
    lh_test_check_eq(test, lh_os_get_last_error_code(), lh_os_error_code_path_empty);
    lh_test_check(test, !lh_os_error_desc_is_empty(lh_os_get_last_error_desc()));
}

lh_void
os_fail_takes_a_whole_error(lh_test_t *test)
{
    const lh_os_error_t error = lh_os_error_initializer(lh_os_error_code_invalid_argument,
                                                        lh_os_error_desc_lit("invalid state"));

    lh_test_check(test, !lh_os_fail(error));
    lh_test_check_eq(test, lh_os_get_last_error_code(), lh_os_error_code_invalid_argument);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_fail, stores_the_error_and_returns_false),
    lh_test_entry_of(os_fail, takes_a_whole_error),
};

const lh_test_list_t lh_os_tests = lh_test_list_initializer(entries);
