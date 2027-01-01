#include <lh/core/util/str/ptr/dot.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
str_ptr_is_dot_accepts_dot(lh_test_t *test)
{
    lh_test_check(test, lh_str_ptr_is_dot("."));
}

lh_void
str_ptr_is_dot_rejects_other_names(lh_test_t *test)
{
    lh_test_check(test, !lh_str_ptr_is_dot(""));
    lh_test_check(test, !lh_str_ptr_is_dot(".."));
    lh_test_check(test, !lh_str_ptr_is_dot("..."));
    lh_test_check(test, !lh_str_ptr_is_dot(".a"));
    lh_test_check(test, !lh_str_ptr_is_dot("a."));
    lh_test_check(test, !lh_str_ptr_is_dot("foo"));
}

lh_void
str_ptr_is_double_dot_accepts_double_dot(lh_test_t *test)
{
    lh_test_check(test, lh_str_ptr_is_double_dot(".."));
}

lh_void
str_ptr_is_double_dot_rejects_other_names(lh_test_t *test)
{
    lh_test_check(test, !lh_str_ptr_is_double_dot(""));
    lh_test_check(test, !lh_str_ptr_is_double_dot("."));
    lh_test_check(test, !lh_str_ptr_is_double_dot("..."));
    lh_test_check(test, !lh_str_ptr_is_double_dot(".a"));
    lh_test_check(test, !lh_str_ptr_is_double_dot("a."));
    lh_test_check(test, !lh_str_ptr_is_double_dot("foo"));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_is_dot, accepts_dot),
    lh_test_entry_of(str_ptr_is_dot, rejects_other_names),
    lh_test_entry_of(str_ptr_is_double_dot, accepts_double_dot),
    lh_test_entry_of(str_ptr_is_double_dot, rejects_other_names),
};

const lh_test_list_t lh_core_util_str_ptr_dot_tests = lh_test_list_initializer(entries);
