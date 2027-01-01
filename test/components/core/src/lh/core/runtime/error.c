#include <lh/core/runtime/error.h>
#include <lh/core/runtime/error/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

const char *
runtime_error_desc_cstr(const char *desc)
{
    return (desc == lh_null || *desc == '\0') ? lh_null : desc;
}

lh_void
runtime_error_set_roundtrip_code_and_desc(lh_test_t *test)
{
    lh_runtime_error_t err = {0};
    lh_runtime_error_set(&err, lh_runtime_error_code_interrupt, "msg");
    lh_test_check_eq(test, lh_runtime_error_get_code(&err), lh_runtime_error_code_interrupt);
    lh_test_check_text_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&err)), "msg");
}

lh_void
runtime_error_set_null_desc_roundtrip(lh_test_t *test)
{
    lh_runtime_error_t err = {0};
    lh_runtime_error_set(&err, lh_runtime_error_code_null_pointer, lh_null);
    lh_test_check_eq(test, lh_runtime_error_get_code(&err), lh_runtime_error_code_null_pointer);
    lh_test_check_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&err)), lh_null);
}

lh_void
runtime_error_set_code_updates_code_and_keeps_desc(lh_test_t *test)
{
    lh_runtime_error_t err = lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "keep");
    lh_runtime_error_set_code(&err, lh_runtime_error_code_null_pointer);
    lh_test_check_eq(test, lh_runtime_error_get_code(&err), lh_runtime_error_code_null_pointer);
    lh_test_check_text_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&err)), "keep");
}

lh_void
runtime_error_set_desc_updates_desc_and_keeps_code(lh_test_t *test)
{
    lh_runtime_error_t err = lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "old");
    lh_runtime_error_set_desc(&err, "new");
    lh_test_check_eq(test, lh_runtime_error_get_code(&err), lh_runtime_error_code_interrupt);
    lh_test_check_text_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&err)), "new");
}

lh_void
runtime_error_set_desc_accepts_null_desc(lh_test_t *test)
{
    lh_runtime_error_t err = lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "old");
    lh_runtime_error_set_desc(&err, lh_null);
    lh_test_check_eq(test, lh_runtime_error_get_code(&err), lh_runtime_error_code_interrupt);
    lh_test_check_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&err)), lh_null);
}

lh_void
runtime_error_get_desc_or_returns_desc_when_non_null(lh_test_t *test)
{
    const lh_runtime_error_t err =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "desc");
    lh_test_check_text_eq(
        test, runtime_error_desc_cstr(lh_runtime_error_get_desc_or(&err, "fallback")), "desc");
}

lh_void
runtime_error_get_desc_or_returns_fallback_when_desc_is_null(lh_test_t *test)
{
    const lh_runtime_error_t err =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, lh_null);
    lh_test_check_text_eq(
        test, runtime_error_desc_cstr(lh_runtime_error_get_desc_or(&err, "fallback")), "fallback");
}

lh_void
runtime_error_is_ok_returns_true_for_ok_code(lh_test_t *test)
{
    const lh_runtime_error_t err = lh_runtime_error_empty_initializer(lh_null);
    lh_test_check(test, lh_runtime_error_is_ok(&err));
}

lh_void
runtime_error_is_ok_returns_false_for_non_ok_code(lh_test_t *test)
{
    const lh_runtime_error_t err =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, lh_null);
    lh_test_check(test, !lh_runtime_error_is_ok(&err));
}

lh_void
runtime_error_is_failure_returns_true_for_non_ok_code(lh_test_t *test)
{
    const lh_runtime_error_t err =
        lh_runtime_error_initializer(lh_runtime_error_code_null_pointer, lh_null);
    lh_test_check(test, lh_runtime_error_is_failure(&err));
}

lh_void
runtime_error_is_failure_returns_false_for_ok_code(lh_test_t *test)
{
    const lh_runtime_error_t err = lh_runtime_error_empty_initializer(lh_null);
    lh_test_check(test, !lh_runtime_error_is_failure(&err));
}

lh_void
runtime_error_has_code_returns_true_for_matching_code(lh_test_t *test)
{
    const lh_runtime_error_t err =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, lh_null);
    lh_test_check(test, lh_runtime_error_has_code(&err, lh_runtime_error_code_interrupt));
}

lh_void
runtime_error_has_code_returns_false_for_different_code(lh_test_t *test)
{
    const lh_runtime_error_t err =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, lh_null);
    lh_test_check(test, !lh_runtime_error_has_code(&err, lh_runtime_error_code_null_pointer));
}

lh_void
runtime_error_has_desc_returns_true_for_non_null_desc(lh_test_t *test)
{
    const lh_runtime_error_t err =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "desc");
    lh_test_check(test, lh_runtime_error_has_desc(&err));
}

lh_void
runtime_error_has_desc_returns_false_for_null_desc(lh_test_t *test)
{
    const lh_runtime_error_t err =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, lh_null);
    lh_test_check(test, !lh_runtime_error_has_desc(&err));
}

lh_void
runtime_error_is_empty_returns_true_for_ok_code_without_desc(lh_test_t *test)
{
    const lh_runtime_error_t err = lh_runtime_error_empty_initializer(lh_null);
    lh_test_check(test, lh_runtime_error_is_empty(&err));
}

lh_void
runtime_error_is_empty_returns_false_for_non_ok_code(lh_test_t *test)
{
    const lh_runtime_error_t err =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, lh_null);
    lh_test_check(test, !lh_runtime_error_is_empty(&err));
}

lh_void
runtime_error_is_empty_returns_false_for_ok_code_with_desc(lh_test_t *test)
{
    const lh_runtime_error_t err = lh_runtime_error_initializer(lh_runtime_error_code_ok, "desc");
    lh_test_check(test, !lh_runtime_error_is_empty(&err));
}

lh_void
runtime_error_equals_returns_true_for_same_code_and_desc_pointer(lh_test_t *test)
{
    const char *desc = "same";
    const lh_runtime_error_t lhs =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, desc);
    const lh_runtime_error_t rhs =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, desc);
    lh_test_check(test, lh_runtime_error_equals(&lhs, &rhs));
}

lh_void
runtime_error_equals_returns_false_for_different_code(lh_test_t *test)
{
    const char *desc = "same";
    const lh_runtime_error_t lhs =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, desc);
    const lh_runtime_error_t rhs =
        lh_runtime_error_initializer(lh_runtime_error_code_null_pointer, desc);
    lh_test_check(test, !lh_runtime_error_equals(&lhs, &rhs));
}

lh_void
runtime_error_has_same_code_returns_true_for_same_code(lh_test_t *test)
{
    const lh_runtime_error_t lhs =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "lhs");
    const lh_runtime_error_t rhs =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "rhs");
    lh_test_check(test, lh_runtime_error_has_same_code(&lhs, &rhs));
}

lh_void
runtime_error_has_diff_code_returns_true_for_different_code(lh_test_t *test)
{
    const lh_runtime_error_t lhs =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, lh_null);
    const lh_runtime_error_t rhs =
        lh_runtime_error_initializer(lh_runtime_error_code_null_pointer, lh_null);
    lh_test_check(test, lh_runtime_error_has_diff_code(&lhs, &rhs));
}

lh_void
runtime_error_assign_copies_from_other(lh_test_t *test)
{
    const lh_runtime_error_t src =
        lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "src");
    lh_runtime_error_t dst = lh_runtime_error_empty_initializer(lh_null);
    lh_runtime_error_assign(&dst, &src);
    lh_test_check_eq(test, lh_runtime_error_get_code(&dst), lh_runtime_error_code_interrupt);
    lh_test_check_text_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&dst)), "src");
}

lh_void
runtime_error_clear_resets_to_ok_and_null_desc(lh_test_t *test)
{
    lh_runtime_error_t err = lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "gone");
    lh_runtime_error_clear(&err);
    lh_test_check_eq(test, lh_runtime_error_get_code(&err), lh_runtime_error_code_ok);
    lh_test_check_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&err)), lh_null);
}

lh_void
runtime_error_get_code_and_clear_returns_previous_then_ok(lh_test_t *test)
{
    lh_runtime_error_t err = lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "z");
    lh_test_check_eq(test, lh_runtime_error_get_code_and_clear(&err),
                     lh_runtime_error_code_interrupt);
    lh_test_check_eq(test, lh_runtime_error_get_code(&err), lh_runtime_error_code_ok);
    lh_test_check_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&err)), lh_null);
}

lh_void
runtime_error_make_constructs_with_code_and_desc(lh_test_t *test)
{
    lh_runtime_error_t err;
    lh_runtime_error_init(lh_addr_of(err), lh_runtime_error_code_interrupt, "msg");
    lh_test_check_eq(test, lh_runtime_error_get_code(&err), lh_runtime_error_code_interrupt);
    lh_test_check_text_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&err)), "msg");
}

lh_void
runtime_error_make_by_code_constructs_with_null_desc(lh_test_t *test)
{
    lh_runtime_error_t err;

    lh_runtime_error_init_by_code(lh_addr_of(err), lh_runtime_error_code_null_pointer);
    lh_test_check_eq(test, lh_runtime_error_get_code(&err), lh_runtime_error_code_null_pointer);
    lh_test_check_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&err)), lh_null);
}

lh_void
runtime_error_make_by_desc_constructs_with_interrupt_code(lh_test_t *test)
{
    lh_runtime_error_t err;
    lh_runtime_error_init_by_desc(lh_addr_of(err), "operation failed");
    lh_test_check_eq(test, lh_runtime_error_get_code(&err), lh_runtime_error_code_interrupt);
    lh_test_check_text_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&err)),
                          "operation failed");
}

lh_void
runtime_error_init_matches_make(lh_test_t *test)
{
    lh_runtime_error_t a = {0};
    lh_runtime_error_init(&a, lh_runtime_error_code_interrupt, "eight");
    lh_runtime_error_t b;
    lh_runtime_error_init(lh_addr_of(b), lh_runtime_error_code_interrupt, "eight");
    lh_test_check_eq(test, lh_runtime_error_get_code(&a), lh_runtime_error_get_code(&b));
    lh_test_check_text_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&a)),
                          runtime_error_desc_cstr(lh_runtime_error_get_desc(&b)));
}

lh_void
runtime_error_init_by_empty_clears_like_clear(lh_test_t *test)
{
    lh_runtime_error_t a = lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "two");
    lh_runtime_error_t b = lh_runtime_error_initializer(lh_runtime_error_code_interrupt, "two");
    lh_runtime_error_init_by_empty(&a);
    lh_runtime_error_clear(&b);
    lh_test_check_eq(test, lh_runtime_error_get_code(&a), lh_runtime_error_get_code(&b));
    lh_test_check_eq(test, runtime_error_desc_cstr(lh_runtime_error_get_desc(&a)),
                     runtime_error_desc_cstr(lh_runtime_error_get_desc(&b)));
}

lh_void
runtime_error_death_set_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(
        test, lh_runtime_error_set(lh_null, lh_runtime_error_code_interrupt, lh_null));
}

lh_void
runtime_error_death_set_code_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(
        test, lh_runtime_error_set_code(lh_null, lh_runtime_error_code_interrupt));
}

lh_void
runtime_error_death_set_desc_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_runtime_error_set_desc(lh_null, lh_null));
}

lh_void
runtime_error_death_get_code_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_runtime_error_get_code(lh_null));
}

lh_void
runtime_error_death_get_desc_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_runtime_error_get_desc(lh_null));
}

lh_void
runtime_error_death_get_desc_or_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_runtime_error_get_desc_or(lh_null, "fallback"));
}

lh_void
runtime_error_death_has_code_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(
        test, lh_runtime_error_has_code(lh_null, lh_runtime_error_code_interrupt));
}

lh_void
runtime_error_death_is_ok_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_runtime_error_is_ok(lh_null));
}

lh_void
runtime_error_death_is_failure_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_runtime_error_is_failure(lh_null));
}

lh_void
runtime_error_death_clear_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_runtime_error_clear(lh_null));
}

lh_void
runtime_error_death_assign_null_self(lh_test_t *test)
{
    lh_runtime_error_t other = lh_runtime_error_empty_initializer(lh_null);
    lh_test_check_death_of_assert(test, lh_runtime_error_assign(lh_null, &other));
}

lh_void
runtime_error_death_assign_null_other(lh_test_t *test)
{
    lh_runtime_error_t dst = {0};
    lh_test_check_death_of_assert(test, lh_runtime_error_assign(&dst, lh_null));
}

lh_void
runtime_error_death_init_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(
        test, lh_runtime_error_init(lh_null, lh_runtime_error_code_interrupt, lh_null));
}

lh_void
runtime_error_death_get_code_and_clear_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_runtime_error_get_code_and_clear(lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(runtime_error_set, roundtrip_code_and_desc),
    lh_test_entry_of(runtime_error_set, null_desc_roundtrip),
    lh_test_entry_of(runtime_error_set_code, updates_code_and_keeps_desc),
    lh_test_entry_of(runtime_error_set_desc, updates_desc_and_keeps_code),
    lh_test_entry_of(runtime_error_set_desc, accepts_null_desc),
    lh_test_entry_of(runtime_error_get_desc_or, returns_desc_when_non_null),
    lh_test_entry_of(runtime_error_get_desc_or, returns_fallback_when_desc_is_null),
    lh_test_entry_of(runtime_error_is_ok, returns_true_for_ok_code),
    lh_test_entry_of(runtime_error_is_ok, returns_false_for_non_ok_code),
    lh_test_entry_of(runtime_error_is_failure, returns_true_for_non_ok_code),
    lh_test_entry_of(runtime_error_is_failure, returns_false_for_ok_code),
    lh_test_entry_of(runtime_error_has_code, returns_true_for_matching_code),
    lh_test_entry_of(runtime_error_has_code, returns_false_for_different_code),
    lh_test_entry_of(runtime_error_has_desc, returns_true_for_non_null_desc),
    lh_test_entry_of(runtime_error_has_desc, returns_false_for_null_desc),
    lh_test_entry_of(runtime_error_is_empty, returns_true_for_ok_code_without_desc),
    lh_test_entry_of(runtime_error_is_empty, returns_false_for_non_ok_code),
    lh_test_entry_of(runtime_error_is_empty, returns_false_for_ok_code_with_desc),
    lh_test_entry_of(runtime_error_equals, returns_true_for_same_code_and_desc_pointer),
    lh_test_entry_of(runtime_error_equals, returns_false_for_different_code),
    lh_test_entry_of(runtime_error_has_same_code, returns_true_for_same_code),
    lh_test_entry_of(runtime_error_has_diff_code, returns_true_for_different_code),
    lh_test_entry_of(runtime_error_assign, copies_from_other),
    lh_test_entry_of(runtime_error_clear, resets_to_ok_and_null_desc),
    lh_test_entry_of(runtime_error_get_code_and_clear, returns_previous_then_ok),
    lh_test_entry_of(runtime_error_make, constructs_with_code_and_desc),
    lh_test_entry_of(runtime_error_make_by_code, constructs_with_null_desc),
    lh_test_entry_of(runtime_error_make_by_desc, constructs_with_interrupt_code),
    lh_test_entry_of(runtime_error_init, matches_make),
    lh_test_entry_of(runtime_error_init_by_empty, clears_like_clear),
    lh_test_entry_of(runtime_error_death, set_null_self),
    lh_test_entry_of(runtime_error_death, set_code_null_self),
    lh_test_entry_of(runtime_error_death, set_desc_null_self),
    lh_test_entry_of(runtime_error_death, get_code_null_self),
    lh_test_entry_of(runtime_error_death, get_desc_null_self),
    lh_test_entry_of(runtime_error_death, get_desc_or_null_self),
    lh_test_entry_of(runtime_error_death, has_code_null_self),
    lh_test_entry_of(runtime_error_death, is_ok_null_self),
    lh_test_entry_of(runtime_error_death, is_failure_null_self),
    lh_test_entry_of(runtime_error_death, clear_null_self),
    lh_test_entry_of(runtime_error_death, assign_null_self),
    lh_test_entry_of(runtime_error_death, assign_null_other),
    lh_test_entry_of(runtime_error_death, init_null_self),
    lh_test_entry_of(runtime_error_death, get_code_and_clear_null_self),
};

const lh_test_list_t lh_core_runtime_error_tests = lh_test_list_initializer(entries);
