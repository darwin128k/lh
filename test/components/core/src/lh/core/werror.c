#include <lh/core/werror.h>
#include <lh/core/werror/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

#include <wchar.h>

const wchar_t *
desc_wstr(const wchar_t *desc)
{
    return (desc == lh_null || *desc == L'\0') ? lh_null : desc;
}

lh_void
expect_desc_eq(lh_test_t *test, const wchar_t *desc, const wchar_t *expected)
{
    const wchar_t *text = desc_wstr(desc);

    lh_test_require_ne(test, text, lh_null);
    lh_test_check_eq(test, wcscmp(text, expected), 0);
}

lh_void
werror_set_roundtrip_code_and_desc(lh_test_t *test)
{
    lh_werror_t err = {0};
    lh_werror_set(&err, 42, L"msg");
    lh_test_check_eq(test, lh_werror_get_code(&err), 42);
    expect_desc_eq(test, lh_werror_get_desc(&err), L"msg");
}

lh_void
werror_set_null_desc_roundtrip(lh_test_t *test)
{
    lh_werror_t err = {0};
    lh_werror_set(&err, 3, lh_null);
    lh_test_check_eq(test, lh_werror_get_code(&err), 3);
    lh_test_check_eq(test, desc_wstr(lh_werror_get_desc(&err)), lh_null);
}

lh_void
werror_set_code_updates_code_and_keeps_desc(lh_test_t *test)
{
    lh_werror_t err = lh_werror_initializer(1, L"keep");

    lh_werror_set_code(&err, 2);

    lh_test_check_eq(test, lh_werror_get_code(&err), 2);
    expect_desc_eq(test, lh_werror_get_desc(&err), L"keep");
}

lh_void
werror_set_desc_updates_desc_and_keeps_code(lh_test_t *test)
{
    lh_werror_t err = lh_werror_initializer(1, L"old");

    lh_werror_set_desc(&err, L"new");

    lh_test_check_eq(test, lh_werror_get_code(&err), 1);
    expect_desc_eq(test, lh_werror_get_desc(&err), L"new");
}

lh_void
werror_set_desc_accepts_null_desc(lh_test_t *test)
{
    lh_werror_t err = lh_werror_initializer(1, L"old");

    lh_werror_set_desc(&err, lh_null);

    lh_test_check_eq(test, lh_werror_get_code(&err), 1);
    lh_test_check_eq(test, desc_wstr(lh_werror_get_desc(&err)), lh_null);
}

lh_void
werror_assign_copies_from_other(lh_test_t *test)
{
    const lh_werror_t src = lh_werror_initializer(11, L"src");
    lh_werror_t dst = lh_werror_initializer(0, lh_null);
    lh_werror_assign(&dst, &src);
    lh_test_check_eq(test, lh_werror_get_code(&dst), 11);
    expect_desc_eq(test, lh_werror_get_desc(&dst), L"src");
}

lh_void
werror_clear_resets_to_ok_and_null_desc(lh_test_t *test)
{
    lh_werror_t err = lh_werror_initializer(5, L"gone");
    lh_werror_clear(&err);
    lh_test_check_eq(test, lh_werror_get_code(&err), lh_error_code_ok);
    lh_test_check_eq(test, desc_wstr(lh_werror_get_desc(&err)), lh_null);
}

lh_void
werror_init_matches_set(lh_test_t *test)
{
    lh_werror_t a = {0};
    lh_werror_t b = {0};
    lh_werror_init(&a, 8, L"eight");
    lh_werror_set(&b, 8, L"eight");
    lh_test_check_eq(test, lh_werror_get_code(&a), lh_werror_get_code(&b));
    expect_desc_eq(test, lh_werror_get_desc(&a), lh_werror_get_desc(&b));
}

lh_void
werror_init_by_other_matches_assign(lh_test_t *test)
{
    const lh_werror_t src = lh_werror_initializer(4, L"four");
    lh_werror_t a = {0};
    lh_werror_t b = {0};
    lh_werror_init_by_other(&a, &src);
    lh_werror_assign(&b, &src);
    lh_test_check_eq(test, lh_werror_get_code(&a), lh_werror_get_code(&b));
    expect_desc_eq(test, lh_werror_get_desc(&a), lh_werror_get_desc(&b));
}

lh_void
werror_init_by_empty_clears_like_clear(lh_test_t *test)
{
    lh_werror_t a = lh_werror_initializer(2, L"two");
    lh_werror_t b = lh_werror_initializer(2, L"two");
    lh_werror_init_by_empty(&a);
    lh_werror_clear(&b);
    lh_test_check_eq(test, lh_werror_get_code(&a), lh_werror_get_code(&b));
    lh_test_check_eq(test, desc_wstr(lh_werror_get_desc(&a)), desc_wstr(lh_werror_get_desc(&b)));
}

lh_void
werror_get_code_and_clear_returns_previous_then_ok(lh_test_t *test)
{
    lh_werror_t err = lh_werror_initializer(100, L"z");
    lh_test_check_eq(test, lh_werror_get_code_and_clear(&err), 100);
    lh_test_check_eq(test, lh_werror_get_code(&err), lh_error_code_ok);
    lh_test_check_eq(test, desc_wstr(lh_werror_get_desc(&err)), lh_null);
}

lh_void
werror_has_code_returns_true_for_matching_code(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(13, L"thirteen");

    lh_test_check(test, lh_werror_has_code(&err, 13));
}

lh_void
werror_has_code_returns_false_for_different_code(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(13, L"thirteen");

    lh_test_check(test, !lh_werror_has_code(&err, 14));
}

lh_void
werror_get_desc_or_returns_desc_when_non_null(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(1, L"desc");

    expect_desc_eq(test, lh_werror_get_desc_or(&err, L"fallback"), L"desc");
}

lh_void
werror_get_desc_or_returns_fallback_when_desc_is_null(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(1, lh_null);

    expect_desc_eq(test, lh_werror_get_desc_or(&err, L"fallback"), L"fallback");
}

lh_void
werror_get_desc_or_accepts_null_fallback(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(1, lh_null);

    lh_test_check_eq(test, desc_wstr(lh_werror_get_desc_or(&err, lh_null)), lh_null);
}

lh_void
werror_is_ok_returns_true_for_ok_code(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(lh_error_code_ok, lh_null);

    lh_test_check(test, lh_werror_is_ok(&err));
}

lh_void
werror_is_ok_returns_false_for_non_ok_code(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(1, lh_null);

    lh_test_check(test, !lh_werror_is_ok(&err));
}

lh_void
werror_is_failure_returns_true_for_non_ok_code(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(1, lh_null);

    lh_test_check(test, lh_werror_is_failure(&err));
}

lh_void
werror_is_failure_returns_false_for_ok_code(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(lh_error_code_ok, lh_null);

    lh_test_check(test, !lh_werror_is_failure(&err));
}

lh_void
werror_has_desc_returns_true_for_non_null_desc(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(1, L"desc");

    lh_test_check(test, lh_werror_has_desc(&err));
}

lh_void
werror_has_desc_returns_false_for_null_desc(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(1, lh_null);

    lh_test_check(test, !lh_werror_has_desc(&err));
}

lh_void
werror_has_desc_null_desc_is_no_description(lh_test_t *test)
{
    lh_werror_t err;

    lh_werror_init_by_code(lh_addr_of(err), 1);
    lh_test_check(test, !lh_werror_has_desc(&err));
    lh_test_check(test, lh_werror_is_failure(&err));
}

lh_void
werror_make_constructs_with_code_and_desc(lh_test_t *test)
{
    lh_werror_t err;
    lh_werror_init(lh_addr_of(err), 1, L"msg");
    lh_test_check_eq(test, lh_werror_get_code(&err), 1);
    expect_desc_eq(test, lh_werror_get_desc(&err), L"msg");
}

lh_void
werror_make_constructs_with_empty_desc(lh_test_t *test)
{
    lh_werror_t err;
    lh_werror_init(lh_addr_of(err), 1, lh_null);
    lh_test_check_eq(test, lh_werror_get_code(&err), 1);
    lh_test_check_eq(test, desc_wstr(lh_werror_get_desc(&err)), lh_null);
}

lh_void
werror_make_by_code_constructs_with_empty_desc(lh_test_t *test)
{
    lh_werror_t err;

    lh_werror_init_by_code(lh_addr_of(err), 7);
    lh_test_check_eq(test, lh_werror_get_code(&err), 7);
    lh_test_check_eq(test, desc_wstr(lh_werror_get_desc(&err)), lh_null);
}

lh_void
werror_init_matches_make(lh_test_t *test)
{
    lh_werror_t a = {0};
    lh_werror_init(&a, 8, L"eight");
    lh_werror_t b;
    lh_werror_init(lh_addr_of(b), 8, L"eight");
    lh_test_check_eq(test, lh_werror_get_code(&a), lh_werror_get_code(&b));
    expect_desc_eq(test, lh_werror_get_desc(&a), lh_werror_get_desc(&b));
}

lh_void
werror_is_empty_returns_true_for_ok_code_without_desc(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_empty_initializer(lh_null);

    lh_test_check(test, lh_werror_is_empty(&err));
}

lh_void
werror_is_empty_returns_false_for_non_ok_code(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(1, lh_null);

    lh_test_check(test, !lh_werror_is_empty(&err));
}

lh_void
werror_is_empty_returns_false_for_ok_code_with_desc(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_initializer(lh_error_code_ok, L"desc");

    lh_test_check(test, !lh_werror_is_empty(&err));
}

lh_void
werror_equals_returns_true_for_same_code_and_desc_pointer(lh_test_t *test)
{
    const wchar_t *desc = L"same";
    const lh_werror_t lhs = lh_werror_initializer(21, desc);
    const lh_werror_t rhs = lh_werror_initializer(21, desc);

    lh_test_check(test, lh_werror_equals(&lhs, &rhs));
}

lh_void
werror_equals_returns_true_for_equal_empty_errors(lh_test_t *test)
{
    const lh_werror_t lhs = lh_werror_empty_initializer(lh_null);
    const lh_werror_t rhs = lh_werror_empty_initializer(lh_null);

    lh_test_check(test, lh_werror_equals(&lhs, &rhs));
}

lh_void
werror_equals_returns_false_for_different_code(lh_test_t *test)
{
    const wchar_t *desc = L"same";
    const lh_werror_t lhs = lh_werror_initializer(21, desc);
    const lh_werror_t rhs = lh_werror_initializer(22, desc);

    lh_test_check(test, !lh_werror_equals(&lhs, &rhs));
}

lh_void
werror_equals_returns_false_for_different_desc_pointer(lh_test_t *test)
{
    const wchar_t lhs_desc[] = L"same";
    const wchar_t rhs_desc[] = L"same";
    const lh_werror_t lhs = lh_werror_initializer(21, lhs_desc);
    const lh_werror_t rhs = lh_werror_initializer(21, rhs_desc);

    lh_test_check(test, !lh_werror_equals(&lhs, &rhs));
}

lh_void
werror_has_same_code_returns_true_for_same_code(lh_test_t *test)
{
    const lh_werror_t lhs = lh_werror_initializer(21, L"lhs");
    const lh_werror_t rhs = lh_werror_initializer(21, L"rhs");

    lh_test_check(test, lh_werror_has_same_code(&lhs, &rhs));
}

lh_void
werror_has_same_code_returns_false_for_different_code(lh_test_t *test)
{
    const lh_werror_t lhs = lh_werror_initializer(21, L"same");
    const lh_werror_t rhs = lh_werror_initializer(22, L"same");

    lh_test_check(test, !lh_werror_has_same_code(&lhs, &rhs));
}

lh_void
werror_has_diff_code_returns_true_for_different_code(lh_test_t *test)
{
    const lh_werror_t lhs = lh_werror_initializer(21, L"same");
    const lh_werror_t rhs = lh_werror_initializer(22, L"same");

    lh_test_check(test, lh_werror_has_diff_code(&lhs, &rhs));
}

lh_void
werror_has_diff_code_returns_false_for_same_code(lh_test_t *test)
{
    const lh_werror_t lhs = lh_werror_initializer(21, L"lhs");
    const lh_werror_t rhs = lh_werror_initializer(21, L"rhs");

    lh_test_check(test, !lh_werror_has_diff_code(&lhs, &rhs));
}

lh_void
werror_death_assign_null_self(lh_test_t *test)
{
    lh_werror_t other = lh_werror_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_werror_assign(lh_null, &other));
}

lh_void
werror_death_assign_null_other(lh_test_t *test)
{
    lh_werror_t dst = {0};
    lh_test_check_death_of_assert(test, lh_werror_assign(&dst, lh_null));
}

lh_void
werror_death_init_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_init(lh_null, 1, lh_null));
}

lh_void
werror_death_init_by_other_null_self(lh_test_t *test)
{
    lh_werror_t src = lh_werror_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_werror_init_by_other(lh_null, &src));
}

lh_void
werror_death_init_by_empty_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_init_by_empty(lh_null));
}

lh_void
werror_death_set_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_set(lh_null, 0, lh_null));
}

lh_void
werror_death_set_code_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_set_code(lh_null, 1));
}

lh_void
werror_death_set_desc_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_set_desc(lh_null, lh_null));
}

lh_void
werror_death_clear_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_clear(lh_null));
}

lh_void
werror_death_get_code_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_get_code(lh_null));
}

lh_void
werror_death_get_code_and_clear_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_get_code_and_clear(lh_null));
}

lh_void
werror_death_get_desc_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_get_desc(lh_null));
}

lh_void
werror_death_get_desc_or_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_get_desc_or(lh_null, L"fallback"));
}

lh_void
werror_death_has_code_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_has_code(lh_null, 1));
}

lh_void
werror_death_is_ok_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_is_ok(lh_null));
}

lh_void
werror_death_is_failure_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_is_failure(lh_null));
}

lh_void
werror_death_has_desc_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_has_desc(lh_null));
}

lh_void
werror_death_is_empty_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_werror_is_empty(lh_null));
}

lh_void
werror_death_equals_null_self(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_werror_equals(lh_null, &err));
}

lh_void
werror_death_equals_null_other(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_werror_equals(&err, lh_null));
}

lh_void
werror_death_has_same_code_null_self(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_werror_has_same_code(lh_null, &err));
}

lh_void
werror_death_has_same_code_null_other(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_werror_has_same_code(&err, lh_null));
}

lh_void
werror_death_has_diff_code_null_self(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_werror_has_diff_code(lh_null, &err));
}

lh_void
werror_death_has_diff_code_null_other(lh_test_t *test)
{
    const lh_werror_t err = lh_werror_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_werror_has_diff_code(&err, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(werror_set, roundtrip_code_and_desc),
    lh_test_entry_of(werror_set, null_desc_roundtrip),
    lh_test_entry_of(werror_set_code, updates_code_and_keeps_desc),
    lh_test_entry_of(werror_set_desc, updates_desc_and_keeps_code),
    lh_test_entry_of(werror_set_desc, accepts_null_desc),
    lh_test_entry_of(werror_assign, copies_from_other),
    lh_test_entry_of(werror_clear, resets_to_ok_and_null_desc),
    lh_test_entry_of(werror_init, matches_set),
    lh_test_entry_of(werror_init_by_other, matches_assign),
    lh_test_entry_of(werror_init_by_empty, clears_like_clear),
    lh_test_entry_of(werror_get_code_and_clear, returns_previous_then_ok),
    lh_test_entry_of(werror_has_code, returns_true_for_matching_code),
    lh_test_entry_of(werror_has_code, returns_false_for_different_code),
    lh_test_entry_of(werror_get_desc_or, returns_desc_when_non_null),
    lh_test_entry_of(werror_get_desc_or, returns_fallback_when_desc_is_null),
    lh_test_entry_of(werror_get_desc_or, accepts_null_fallback),
    lh_test_entry_of(werror_is_ok, returns_true_for_ok_code),
    lh_test_entry_of(werror_is_ok, returns_false_for_non_ok_code),
    lh_test_entry_of(werror_is_failure, returns_true_for_non_ok_code),
    lh_test_entry_of(werror_is_failure, returns_false_for_ok_code),
    lh_test_entry_of(werror_has_desc, returns_true_for_non_null_desc),
    lh_test_entry_of(werror_has_desc, returns_false_for_null_desc),
    lh_test_entry_of(werror_has_desc, null_desc_is_no_description),
    lh_test_entry_of(werror_make, constructs_with_code_and_desc),
    lh_test_entry_of(werror_make, constructs_with_empty_desc),
    lh_test_entry_of(werror_make_by_code, constructs_with_empty_desc),
    lh_test_entry_of(werror_init, matches_make),
    lh_test_entry_of(werror_is_empty, returns_true_for_ok_code_without_desc),
    lh_test_entry_of(werror_is_empty, returns_false_for_non_ok_code),
    lh_test_entry_of(werror_is_empty, returns_false_for_ok_code_with_desc),
    lh_test_entry_of(werror_equals, returns_true_for_same_code_and_desc_pointer),
    lh_test_entry_of(werror_equals, returns_true_for_equal_empty_errors),
    lh_test_entry_of(werror_equals, returns_false_for_different_code),
    lh_test_entry_of(werror_equals, returns_false_for_different_desc_pointer),
    lh_test_entry_of(werror_has_same_code, returns_true_for_same_code),
    lh_test_entry_of(werror_has_same_code, returns_false_for_different_code),
    lh_test_entry_of(werror_has_diff_code, returns_true_for_different_code),
    lh_test_entry_of(werror_has_diff_code, returns_false_for_same_code),
    lh_test_entry_of(werror_death, assign_null_self),
    lh_test_entry_of(werror_death, assign_null_other),
    lh_test_entry_of(werror_death, init_null_self),
    lh_test_entry_of(werror_death, init_by_other_null_self),
    lh_test_entry_of(werror_death, init_by_empty_null_self),
    lh_test_entry_of(werror_death, set_null_self),
    lh_test_entry_of(werror_death, set_code_null_self),
    lh_test_entry_of(werror_death, set_desc_null_self),
    lh_test_entry_of(werror_death, clear_null_self),
    lh_test_entry_of(werror_death, get_code_null_self),
    lh_test_entry_of(werror_death, get_code_and_clear_null_self),
    lh_test_entry_of(werror_death, get_desc_null_self),
    lh_test_entry_of(werror_death, get_desc_or_null_self),
    lh_test_entry_of(werror_death, has_code_null_self),
    lh_test_entry_of(werror_death, is_ok_null_self),
    lh_test_entry_of(werror_death, is_failure_null_self),
    lh_test_entry_of(werror_death, has_desc_null_self),
    lh_test_entry_of(werror_death, is_empty_null_self),
    lh_test_entry_of(werror_death, equals_null_self),
    lh_test_entry_of(werror_death, equals_null_other),
    lh_test_entry_of(werror_death, has_same_code_null_self),
    lh_test_entry_of(werror_death, has_same_code_null_other),
    lh_test_entry_of(werror_death, has_diff_code_null_self),
    lh_test_entry_of(werror_death, has_diff_code_null_other),
};

const lh_test_list_t lh_core_werror_tests = lh_test_list_initializer(entries);
