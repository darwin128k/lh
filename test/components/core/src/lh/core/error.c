#include <lh/core/error.h>
#include <lh/core/error/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

const char *
error_desc_cstr(const char *desc)
{
    return (desc == lh_null || *desc == '\0') ? lh_null : desc;
}

lh_void
error_set_roundtrip_code_and_desc(lh_test_t *test)
{
    lh_error_t err = {0};
    lh_error_set(&err, 42, "msg");
    lh_test_check_eq(test, lh_error_get_code(&err), 42);
    lh_test_check_text_eq(test, error_desc_cstr(lh_error_get_desc(&err)), "msg");
}

lh_void
error_set_null_desc_roundtrip(lh_test_t *test)
{
    lh_error_t err = {0};
    lh_error_set(&err, 3, lh_null);
    lh_test_check_eq(test, lh_error_get_code(&err), 3);
    lh_test_check_eq(test, error_desc_cstr(lh_error_get_desc(&err)), lh_null);
}

lh_void
error_set_code_updates_code_and_keeps_desc(lh_test_t *test)
{
    lh_error_t err = lh_error_initializer(1, "keep");

    lh_error_set_code(&err, 2);

    lh_test_check_eq(test, lh_error_get_code(&err), 2);
    lh_test_check_text_eq(test, error_desc_cstr(lh_error_get_desc(&err)), "keep");
}

lh_void
error_set_desc_updates_desc_and_keeps_code(lh_test_t *test)
{
    lh_error_t err = lh_error_initializer(1, "old");

    lh_error_set_desc(&err, "new");

    lh_test_check_eq(test, lh_error_get_code(&err), 1);
    lh_test_check_text_eq(test, error_desc_cstr(lh_error_get_desc(&err)), "new");
}

lh_void
error_set_desc_accepts_null_desc(lh_test_t *test)
{
    lh_error_t err = lh_error_initializer(1, "old");

    lh_error_set_desc(&err, lh_null);

    lh_test_check_eq(test, lh_error_get_code(&err), 1);
    lh_test_check_eq(test, error_desc_cstr(lh_error_get_desc(&err)), lh_null);
}

lh_void
error_assign_copies_from_other(lh_test_t *test)
{
    const lh_error_t src = lh_error_initializer(11, "src");
    lh_error_t dst = lh_error_initializer(0, lh_null);
    lh_error_assign(&dst, &src);
    lh_test_check_eq(test, lh_error_get_code(&dst), 11);
    lh_test_check_text_eq(test, error_desc_cstr(lh_error_get_desc(&dst)), "src");
}

lh_void
error_clear_resets_to_ok_and_null_desc(lh_test_t *test)
{
    lh_error_t err = lh_error_initializer(5, "gone");
    lh_error_clear(&err);
    lh_test_check_eq(test, lh_error_get_code(&err), lh_error_code_ok);
    lh_test_check_eq(test, error_desc_cstr(lh_error_get_desc(&err)), lh_null);
}

lh_void
error_init_matches_set(lh_test_t *test)
{
    lh_error_t a = {0};
    lh_error_t b = {0};
    lh_error_init(&a, 8, "eight");
    lh_error_set(&b, 8, "eight");
    lh_test_check_eq(test, lh_error_get_code(&a), lh_error_get_code(&b));
    lh_test_check_text_eq(test, error_desc_cstr(lh_error_get_desc(&a)),
                          error_desc_cstr(lh_error_get_desc(&b)));
}

lh_void
error_init_by_other_matches_assign(lh_test_t *test)
{
    const lh_error_t src = lh_error_initializer(4, "four");
    lh_error_t a = {0};
    lh_error_t b = {0};
    lh_error_init_by_other(&a, &src);
    lh_error_assign(&b, &src);
    lh_test_check_eq(test, lh_error_get_code(&a), lh_error_get_code(&b));
    lh_test_check_text_eq(test, error_desc_cstr(lh_error_get_desc(&a)),
                          error_desc_cstr(lh_error_get_desc(&b)));
}

lh_void
error_init_by_empty_clears_like_clear(lh_test_t *test)
{
    lh_error_t a = lh_error_initializer(2, "two");
    lh_error_t b = lh_error_initializer(2, "two");
    lh_error_init_by_empty(&a);
    lh_error_clear(&b);
    lh_test_check_eq(test, lh_error_get_code(&a), lh_error_get_code(&b));
    lh_test_check_eq(test, error_desc_cstr(lh_error_get_desc(&a)),
                     error_desc_cstr(lh_error_get_desc(&b)));
}

lh_void
error_get_code_and_clear_returns_previous_then_ok(lh_test_t *test)
{
    lh_error_t err = lh_error_initializer(100, "z");
    lh_test_check_eq(test, lh_error_get_code_and_clear(&err), 100);
    lh_test_check_eq(test, lh_error_get_code(&err), lh_error_code_ok);
    lh_test_check_eq(test, error_desc_cstr(lh_error_get_desc(&err)), lh_null);
}

lh_void
error_has_code_returns_true_for_matching_code(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(13, "thirteen");

    lh_test_check(test, lh_error_has_code(&err, 13));
}

lh_void
error_has_code_returns_false_for_different_code(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(13, "thirteen");

    lh_test_check(test, !lh_error_has_code(&err, 14));
}

lh_void
error_get_desc_or_returns_desc_when_non_null(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(1, "desc");

    lh_test_check_text_eq(test, error_desc_cstr(lh_error_get_desc_or(&err, "fallback")), "desc");
}

lh_void
error_get_desc_or_returns_fallback_when_desc_is_null(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(1, lh_null);

    lh_test_check_text_eq(test, error_desc_cstr(lh_error_get_desc_or(&err, "fallback")),
                          "fallback");
}

lh_void
error_get_desc_or_accepts_null_fallback(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(1, lh_null);

    lh_test_check_eq(test, error_desc_cstr(lh_error_get_desc_or(&err, lh_null)), lh_null);
}

lh_void
error_is_ok_returns_true_for_ok_code(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(lh_error_code_ok, lh_null);

    lh_test_check(test, lh_error_is_ok(&err));
}

lh_void
error_is_ok_returns_false_for_non_ok_code(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(1, lh_null);

    lh_test_check(test, !lh_error_is_ok(&err));
}

lh_void
error_is_failure_returns_true_for_non_ok_code(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(1, lh_null);

    lh_test_check(test, lh_error_is_failure(&err));
}

lh_void
error_is_failure_returns_false_for_ok_code(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(lh_error_code_ok, lh_null);

    lh_test_check(test, !lh_error_is_failure(&err));
}

lh_void
error_has_desc_returns_true_for_non_null_desc(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(1, "desc");

    lh_test_check(test, lh_error_has_desc(&err));
}

lh_void
error_has_desc_returns_false_for_null_desc(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(1, lh_null);

    lh_test_check(test, !lh_error_has_desc(&err));
}

lh_void
error_is_empty_returns_true_for_ok_code_without_desc(lh_test_t *test)
{
    const lh_error_t err = lh_error_empty_initializer(lh_null);

    lh_test_check(test, lh_error_is_empty(&err));
}

lh_void
error_is_empty_returns_false_for_non_ok_code(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(1, lh_null);

    lh_test_check(test, !lh_error_is_empty(&err));
}

lh_void
error_is_empty_returns_false_for_ok_code_with_desc(lh_test_t *test)
{
    const lh_error_t err = lh_error_initializer(lh_error_code_ok, "desc");

    lh_test_check(test, !lh_error_is_empty(&err));
}

lh_void
error_equals_returns_true_for_same_code_and_desc_pointer(lh_test_t *test)
{
    const char *desc = "same";
    const lh_error_t lhs = lh_error_initializer(21, desc);
    const lh_error_t rhs = lh_error_initializer(21, desc);

    lh_test_check(test, lh_error_equals(&lhs, &rhs));
}

lh_void
error_equals_returns_true_for_equal_empty_errors(lh_test_t *test)
{
    const lh_error_t lhs = lh_error_empty_initializer(lh_null);
    const lh_error_t rhs = lh_error_empty_initializer(lh_null);

    lh_test_check(test, lh_error_equals(&lhs, &rhs));
}

lh_void
error_equals_returns_false_for_different_code(lh_test_t *test)
{
    const char *desc = "same";
    const lh_error_t lhs = lh_error_initializer(21, desc);
    const lh_error_t rhs = lh_error_initializer(22, desc);

    lh_test_check(test, !lh_error_equals(&lhs, &rhs));
}

lh_void
error_equals_returns_false_for_different_desc_pointer(lh_test_t *test)
{
    const char lhs_desc[] = "same";
    const char rhs_desc[] = "same";
    const lh_error_t lhs = lh_error_initializer(21, lhs_desc);
    const lh_error_t rhs = lh_error_initializer(21, rhs_desc);

    lh_test_check(test, !lh_error_equals(&lhs, &rhs));
}

lh_void
error_has_same_code_returns_true_for_same_code(lh_test_t *test)
{
    const lh_error_t lhs = lh_error_initializer(21, "lhs");
    const lh_error_t rhs = lh_error_initializer(21, "rhs");

    lh_test_check(test, lh_error_has_same_code(&lhs, &rhs));
}

lh_void
error_has_same_code_returns_false_for_different_code(lh_test_t *test)
{
    const lh_error_t lhs = lh_error_initializer(21, "same");
    const lh_error_t rhs = lh_error_initializer(22, "same");

    lh_test_check(test, !lh_error_has_same_code(&lhs, &rhs));
}

lh_void
error_has_diff_code_returns_true_for_different_code(lh_test_t *test)
{
    const lh_error_t lhs = lh_error_initializer(21, "same");
    const lh_error_t rhs = lh_error_initializer(22, "same");

    lh_test_check(test, lh_error_has_diff_code(&lhs, &rhs));
}

lh_void
error_has_diff_code_returns_false_for_same_code(lh_test_t *test)
{
    const lh_error_t lhs = lh_error_initializer(21, "lhs");
    const lh_error_t rhs = lh_error_initializer(21, "rhs");

    lh_test_check(test, !lh_error_has_diff_code(&lhs, &rhs));
}

lh_void
error_death_assign_null_self(lh_test_t *test)
{
    lh_error_t other = lh_error_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_error_assign(lh_null, &other));
}

lh_void
error_death_assign_null_other(lh_test_t *test)
{
    lh_error_t dst = {0};
    lh_test_check_death_of_assert(test, lh_error_assign(&dst, lh_null));
}

lh_void
error_death_init_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_init(lh_null, 1, lh_null));
}

lh_void
error_death_init_by_other_null_self(lh_test_t *test)
{
    lh_error_t src = lh_error_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_error_init_by_other(lh_null, &src));
}

lh_void
error_death_init_by_empty_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_init_by_empty(lh_null));
}

lh_void
error_death_set_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_set(lh_null, 0, lh_null));
}

lh_void
error_death_set_code_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_set_code(lh_null, 1));
}

lh_void
error_death_set_desc_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_set_desc(lh_null, lh_null));
}

lh_void
error_death_clear_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_clear(lh_null));
}

lh_void
error_death_get_code_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_get_code(lh_null));
}

lh_void
error_death_get_code_and_clear_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_get_code_and_clear(lh_null));
}

lh_void
error_death_get_desc_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_get_desc(lh_null));
}

lh_void
error_death_get_desc_or_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_get_desc_or(lh_null, "fallback"));
}

lh_void
error_death_has_code_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_has_code(lh_null, 1));
}

lh_void
error_death_is_ok_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_is_ok(lh_null));
}

lh_void
error_death_is_failure_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_is_failure(lh_null));
}

lh_void
error_death_has_desc_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_has_desc(lh_null));
}

lh_void
error_death_is_empty_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_error_is_empty(lh_null));
}

lh_void
error_death_equals_null_self(lh_test_t *test)
{
    const lh_error_t err = lh_error_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_error_equals(lh_null, &err));
}

lh_void
error_death_equals_null_other(lh_test_t *test)
{
    const lh_error_t err = lh_error_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_error_equals(&err, lh_null));
}

lh_void
error_death_has_same_code_null_self(lh_test_t *test)
{
    const lh_error_t err = lh_error_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_error_has_same_code(lh_null, &err));
}

lh_void
error_death_has_same_code_null_other(lh_test_t *test)
{
    const lh_error_t err = lh_error_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_error_has_same_code(&err, lh_null));
}

lh_void
error_death_has_diff_code_null_self(lh_test_t *test)
{
    const lh_error_t err = lh_error_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_error_has_diff_code(lh_null, &err));
}

lh_void
error_death_has_diff_code_null_other(lh_test_t *test)
{
    const lh_error_t err = lh_error_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_error_has_diff_code(&err, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(error_set, roundtrip_code_and_desc),
    lh_test_entry_of(error_set, null_desc_roundtrip),
    lh_test_entry_of(error_set_code, updates_code_and_keeps_desc),
    lh_test_entry_of(error_set_desc, updates_desc_and_keeps_code),
    lh_test_entry_of(error_set_desc, accepts_null_desc),
    lh_test_entry_of(error_assign, copies_from_other),
    lh_test_entry_of(error_clear, resets_to_ok_and_null_desc),
    lh_test_entry_of(error_init, matches_set),
    lh_test_entry_of(error_init_by_other, matches_assign),
    lh_test_entry_of(error_init_by_empty, clears_like_clear),
    lh_test_entry_of(error_get_code_and_clear, returns_previous_then_ok),
    lh_test_entry_of(error_has_code, returns_true_for_matching_code),
    lh_test_entry_of(error_has_code, returns_false_for_different_code),
    lh_test_entry_of(error_get_desc_or, returns_desc_when_non_null),
    lh_test_entry_of(error_get_desc_or, returns_fallback_when_desc_is_null),
    lh_test_entry_of(error_get_desc_or, accepts_null_fallback),
    lh_test_entry_of(error_is_ok, returns_true_for_ok_code),
    lh_test_entry_of(error_is_ok, returns_false_for_non_ok_code),
    lh_test_entry_of(error_is_failure, returns_true_for_non_ok_code),
    lh_test_entry_of(error_is_failure, returns_false_for_ok_code),
    lh_test_entry_of(error_has_desc, returns_true_for_non_null_desc),
    lh_test_entry_of(error_has_desc, returns_false_for_null_desc),
    lh_test_entry_of(error_is_empty, returns_true_for_ok_code_without_desc),
    lh_test_entry_of(error_is_empty, returns_false_for_non_ok_code),
    lh_test_entry_of(error_is_empty, returns_false_for_ok_code_with_desc),
    lh_test_entry_of(error_equals, returns_true_for_same_code_and_desc_pointer),
    lh_test_entry_of(error_equals, returns_true_for_equal_empty_errors),
    lh_test_entry_of(error_equals, returns_false_for_different_code),
    lh_test_entry_of(error_equals, returns_false_for_different_desc_pointer),
    lh_test_entry_of(error_has_same_code, returns_true_for_same_code),
    lh_test_entry_of(error_has_same_code, returns_false_for_different_code),
    lh_test_entry_of(error_has_diff_code, returns_true_for_different_code),
    lh_test_entry_of(error_has_diff_code, returns_false_for_same_code),
    lh_test_entry_of(error_death, assign_null_self),
    lh_test_entry_of(error_death, assign_null_other),
    lh_test_entry_of(error_death, init_null_self),
    lh_test_entry_of(error_death, init_by_other_null_self),
    lh_test_entry_of(error_death, init_by_empty_null_self),
    lh_test_entry_of(error_death, set_null_self),
    lh_test_entry_of(error_death, set_code_null_self),
    lh_test_entry_of(error_death, set_desc_null_self),
    lh_test_entry_of(error_death, clear_null_self),
    lh_test_entry_of(error_death, get_code_null_self),
    lh_test_entry_of(error_death, get_code_and_clear_null_self),
    lh_test_entry_of(error_death, get_desc_null_self),
    lh_test_entry_of(error_death, get_desc_or_null_self),
    lh_test_entry_of(error_death, has_code_null_self),
    lh_test_entry_of(error_death, is_ok_null_self),
    lh_test_entry_of(error_death, is_failure_null_self),
    lh_test_entry_of(error_death, has_desc_null_self),
    lh_test_entry_of(error_death, is_empty_null_self),
    lh_test_entry_of(error_death, equals_null_self),
    lh_test_entry_of(error_death, equals_null_other),
    lh_test_entry_of(error_death, has_same_code_null_self),
    lh_test_entry_of(error_death, has_same_code_null_other),
    lh_test_entry_of(error_death, has_diff_code_null_self),
    lh_test_entry_of(error_death, has_diff_code_null_other),
};

const lh_test_list_t lh_core_error_tests = lh_test_list_initializer(entries);
