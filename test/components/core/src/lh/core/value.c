#include <string.h>

#include <lh/core/value.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_str_view_t
value_view(const char *text)
{
    lh_str_view_t v;
    lh_str_view_init(&v, text);
    return v;
}

lh_void
value_init_holds_nothing(lh_test_t *test)
{
    lh_value_t v;
    lh_value_init(&v);

    lh_test_check(test, lh_value_is_none(&v));
    lh_test_check_eq(test, lh_value_get_kind(&v), lh_value_kind_none);
    const lh_value_t made = lh_value_make_none();
    lh_test_check(test, lh_value_is_none(&made));
}

lh_void
value_make_each_kind_reads_back(lh_test_t *test)
{
    const lh_value_t b = lh_value_make_bool(lh_bool_true);
    const lh_value_t i = lh_value_make_sint(-42);
    const lh_value_t u = lh_value_make_uint(42u);
    const lh_value_t s = lh_value_make_str(value_view("port"));
    int target = 0;
    const lh_value_t p = lh_value_make_ptr(&target);

    lh_test_check(test, lh_value_get_bool(&b));
    lh_test_check_eq(test, lh_value_get_sint(&i), -42);
    lh_test_check_eq(test, lh_value_get_uint(&u), 42u);
    const lh_str_view_t text = lh_value_get_str(&s);
    lh_test_check_eq(test, lh_str_view_get_size(&text), 4u);
    lh_test_check_eq(test, memcmp(lh_str_view_get_data(&text), "port", 4), 0);
    lh_test_check_eq(test, lh_value_get_ptr(&p), &target);

    lh_test_check(test, lh_value_has_kind(&u, lh_value_kind_uint));
    lh_test_check(test, !lh_value_has_kind(&u, lh_value_kind_sint));
}

#if LH_REAL_ENABLED
lh_void
value_make_real_reads_back(lh_test_t *test)
{
    const lh_value_t r = lh_value_make_real((lh_real_t)0.25);
    lh_test_check_real_eq(test, lh_value_get_real(&r), (lh_real_t)0.25);
}
#endif

lh_void
value_get_or_falls_back_on_another_kind(lh_test_t *test)
{
    const lh_value_t u = lh_value_make_uint(7u);
    const lh_value_t none = lh_value_make_none();

    lh_test_check_eq(test, lh_value_get_uint_or(&u, 1u), 7u);
    lh_test_check_eq(test, lh_value_get_uint_or(&none, 1u), 1u);
    lh_test_check_eq(test, lh_value_get_sint_or(&u, -1), -1); /* a uint is not a sint */
    lh_test_check(test, !lh_value_get_bool_or(&u, lh_bool_false));
    lh_test_check_eq(test, lh_value_get_ptr_or(&u, lh_null), lh_null);
}

lh_void
value_assign_copies_kind_and_content(lh_test_t *test)
{
    const lh_value_t b = lh_value_make_str(value_view("x"));

    lh_value_t a;
    lh_value_init(&a);
    lh_value_assign(&a, &b);
    lh_test_check(test, lh_value_equals(&a, &b));
}

lh_void
value_equals_same_kind_and_content_only(lh_test_t *test)
{
    const lh_value_t u5 = lh_value_make_uint(5u);
    const lh_value_t u5b = lh_value_make_uint(5u);
    const lh_value_t u6 = lh_value_make_uint(6u);
    const lh_value_t i5 = lh_value_make_sint(5);
    const lh_value_t s1 = lh_value_make_str(value_view("abc"));
    const lh_value_t s2 = lh_value_make_str(value_view("abc"));
    const lh_value_t s3 = lh_value_make_str(value_view("ABC"));
    const lh_value_t empty1 = lh_value_make_str(value_view(""));
    const lh_value_t empty2 = lh_value_make_str(value_view(""));
    const lh_value_t none1 = lh_value_make_none();
    const lh_value_t none2 = lh_value_make_none();

    lh_test_check(test, lh_value_equals(&u5, &u5b));
    lh_test_check(test, !lh_value_equals(&u5, &u6));
    lh_test_check(test, !lh_value_equals(&u5, &i5)); /* different kinds */
    lh_test_check(test, lh_value_equals(&s1, &s2));
    lh_test_check(test, !lh_value_equals(&s1, &s3)); /* case-sensitive */
    lh_test_check(test, lh_value_equals(&empty1, &empty2));
    lh_test_check(test, !lh_value_equals(&empty1, &s1));
    lh_test_check(test, lh_value_equals(&none1, &none2));
    lh_test_check(test, !lh_value_equals(&none1, &u5));
}

lh_void
value_equals_bools_compare_as_truth(lh_test_t *test)
{
    /* Any nonzero lh_bool_t is true: 2 and 1 are the same boolean. */
    const lh_value_t two = lh_value_make_bool((lh_bool_t)2);
    const lh_value_t one = lh_value_make_bool(lh_bool_true);
    const lh_value_t no = lh_value_make_bool(lh_bool_false);

    lh_test_check(test, lh_value_equals(&two, &one));
    lh_test_check(test, !lh_value_equals(&two, &no));
    lh_test_check(test, lh_bool_eq(2, 1));
    lh_test_check(test, !lh_bool_eq(0, 3));
    lh_test_check(test, lh_bool_eq(0, 0));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(value_init, holds_nothing),
    lh_test_entry_of(value_make, each_kind_reads_back),
#if LH_REAL_ENABLED
    lh_test_entry_of(value_make, real_reads_back),
#endif /* LH_REAL_ENABLED */
    lh_test_entry_of(value_get_or, falls_back_on_another_kind),
    lh_test_entry_of(value_assign, copies_kind_and_content),
    lh_test_entry_of(value_equals, same_kind_and_content_only),
    lh_test_entry_of(value_equals, bools_compare_as_truth),
};

const lh_test_list_t lh_core_value_tests = lh_test_list_initializer(entries);
