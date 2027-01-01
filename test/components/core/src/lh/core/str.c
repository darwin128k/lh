#include <string.h>

#include <lh/core/str.h>
#include <lh/test/alloc/counter.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
str_contract_delegated_checks_reject_null_arguments(lh_test_t *test)
{
    lh_str_t text;
    lh_str_init(&text);
    lh_test_check_death_of_assert(test, lh_str_as_view(&text, lh_null));
    lh_test_check_death_of_assert(test, lh_str_truncate(lh_null, 0U));
    lh_str_deinit(&text);
}

lh_void
str_init_starts_empty_and_terminated(lh_test_t *test)
{
    lh_str_t s;
    lh_str_init(&s);

    lh_test_check(test, lh_str_is_empty(&s));
    lh_test_check_eq(test, lh_str_get_size(&s), 0u);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), ""), 0);

    lh_str_deinit(&s);
}

lh_void
str_terminate_writes_the_nul_only_when_there_is_a_buffer(lh_test_t *test)
{
    lh_str_t s;
    lh_str_init(&s);
    lh_str_terminate(&s); // no buffer yet: nothing to write, no crash

    lh_str_append(&s, "abc", 3);
    lh_array_set_size(&s, 2);
    lh_str_write_terminator(&s);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "ab"), 0);

    lh_str_deinit(&s);
}

lh_void
str_push_back_appends_chars_and_stays_terminated(lh_test_t *test)
{
    lh_str_t s;
    lh_str_init(&s);

    lh_str_push_back(&s, 'h');
    lh_str_push_back(&s, 'i');

    lh_test_require_eq(test, lh_str_get_size(&s), 2u);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "hi"), 0);

    lh_str_deinit(&s);
}

lh_void
str_append_appends_text_and_stays_terminated(lh_test_t *test)
{
    lh_str_t s;
    lh_str_init(&s);

    lh_str_append(&s, "hi", 2);
    lh_str_append(&s, "!!!", 3);

    lh_test_require_eq(test, lh_str_get_size(&s), 5u);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "hi!!!"), 0);

    lh_str_deinit(&s);
}

lh_void
str_push_back_survives_many_reallocations_still_terminated(lh_test_t *test)
{
    lh_str_t s;
    lh_str_init(&s);

    for (int i = 0; i < 1000; ++i)
    {
        lh_str_push_back(&s, 'x');
    }

    lh_test_require_eq(test, lh_str_get_size(&s), 1000u);
    lh_test_check_eq(test, lh_str_get_data(&s)[1000], '\0');

    lh_str_deinit(&s);
}

lh_void
str_clear_empties_but_keeps_buffer_terminated(lh_test_t *test)
{
    lh_str_t s;
    lh_str_init(&s);
    lh_str_append(&s, "hello", 5);

    lh_str_clear(&s);

    lh_test_check(test, lh_str_is_empty(&s));
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), ""), 0);

    lh_str_deinit(&s);
}

lh_void
str_as_view_reflects_current_contents(lh_test_t *test)
{
    lh_str_t s;
    lh_str_init(&s);
    lh_str_append(&s, "hello", 5);

    lh_str_view_t v;

    lh_str_as_view(&s, &v);

    lh_test_require_eq(test, lh_str_view_get_size(&v), 5u);
    lh_test_check(test, lh_str_view_equals(&v, &v, lh_bool_false));
    lh_test_check_eq(test, strncmp(lh_str_view_get_data(&v), "hello", 5), 0);

    lh_str_deinit(&s);
}

lh_void
str_truncate_shrinks_and_stays_terminated(lh_test_t *test)
{
    lh_str_t s;
    lh_str_init(&s);
    lh_str_append(&s, "hello", 5);

    lh_str_truncate(&s, 2);

    lh_test_require_eq(test, lh_str_get_size(&s), 2u);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "he"), 0);

    lh_str_truncate(&s, 0);

    lh_test_check(test, lh_str_is_empty(&s));
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), ""), 0);

    lh_str_deinit(&s);
}

lh_void
str_append_view_appends_view_and_skips_empty(lh_test_t *test)
{
    lh_str_t s;

    lh_str_init(&s);
    lh_str_view_t empty;
    lh_str_view_init_empty(&empty);
    lh_str_append_view(&s, empty);
    lh_test_check(test, lh_str_is_empty(&s));

    lh_str_append_view(&s, lh_str_view_lit("ab"));
    lh_str_append_view(&s, lh_str_view_lit("cd"));
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "abcd"), 0);

    lh_str_deinit(&s);
}

lh_void
str_append_uint_appends_the_digits_of_a_number(lh_test_t *test)
{
    lh_str_t s;

    lh_str_init(&s);
    lh_str_append_view(&s, lh_str_view_lit("w="));
    lh_str_append_uint(&s, 0U);
    lh_str_append_uint(&s, 4294967295U);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "w=04294967295"), 0);
    lh_str_deinit(&s);
}

lh_void
str_append_sint_appends_a_minus_before_a_negative_number(lh_test_t *test)
{
    lh_str_t s;

    lh_str_init(&s);
    lh_str_append_sint(&s, -30);
    lh_str_append_view(&s, lh_str_view_lit(","));
    lh_str_append_sint(&s, 7);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "-30,7"), 0);
    lh_str_deinit(&s);
}

lh_void
str_append_str_appends_other_string(lh_test_t *test)
{
    lh_str_t a;

    lh_str_init(&a);
    lh_str_t b;
    lh_str_init(&b);
    lh_str_append(&a, "xy", 2);
    lh_str_append_str(&b, &a);
    lh_str_append_str(&b, &a);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&b), "xyxy"), 0);

    lh_str_append_str(&a, &a);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&a), "xyxy"), 0);

    lh_str_deinit(&a);
    lh_str_deinit(&b);
}

lh_void
str_assign_replaces_contents(lh_test_t *test)
{
    lh_str_t a;

    lh_str_init(&a);
    lh_str_t b;
    lh_str_init(&b);
    lh_str_append(&a, "src", 3);
    lh_str_append(&b, "dst", 3);
    lh_str_assign(&b, &a);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&b), "src"), 0);
    lh_str_assign(&a, &a);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&a), "src"), 0);

    lh_str_assign_view(&b, lh_str_view_lit("view"));
    lh_test_check_eq(test, strcmp(lh_str_get_data(&b), "view"), 0);

    lh_str_deinit(&a);
    lh_str_deinit(&b);
}

lh_void
str_join_glues_views_with_sep(lh_test_t *test)
{
    lh_str_t s;

    lh_str_init(&s);
    lh_str_view_t parts[3];
    parts[0] = lh_str_view_lit("a");
    parts[1] = lh_str_view_lit("b");
    parts[2] = lh_str_view_lit("c");
    lh_str_join(&s, parts, 3, '/');
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "a/b/c"), 0);

    parts[1] = lh_str_view_lit("");
    lh_str_join(&s, parts, 3, '/');
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "a//c"), 0);

    lh_str_join(&s, parts, 0, '/');
    lh_test_check(test, lh_str_is_empty(&s));

    lh_str_deinit(&s);
}

lh_void
str_format_writes_into_self(lh_test_t *test)
{
    lh_str_t s;

    lh_str_init(&s);
    lh_str_append(&s, "old", 3);
    lh_test_check_eq(test, lh_str_format(&s, "%s:%u", "id", 7U), 4u);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "id:7"), 0);
    lh_test_check_eq(test, lh_str_format(&s, "%q", 1), 0u);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "id:7"), 0);

    lh_str_deinit(&s);
}

lh_void
str_init_allocates_nothing(lh_test_t *test)
{
    lh_test_alloc_counter_t counter;

    lh_test_alloc_counter_init(&counter);
    lh_str_t s;

    lh_str_init(&s);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 0);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), ""), 0);
    lh_str_deinit(&s);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 0);
    lh_test_alloc_counter_deinit(&counter);
}

lh_void
str_bufferless_every_reader_and_reset_works_before_first_grow(lh_test_t *test)
{
    lh_test_alloc_counter_t counter;

    lh_test_alloc_counter_init(&counter);
    lh_str_t s;

    lh_str_init(&s);
    lh_str_t other;
    lh_str_init(&other);

    lh_str_clear(&s);
    lh_str_truncate(&s, 0);
    lh_str_view_t view;

    lh_str_as_view(&s, &view);
    lh_test_check(test, lh_str_view_is_empty(&view));
    lh_str_append_str(&s, &other);
    lh_str_assign(&s, &other);
    lh_str_append(&s, "", 0);
    lh_test_check(test, lh_str_is_empty(&s));
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), ""), 0);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 0);

    lh_str_deinit(&other);
    lh_str_deinit(&s);
    lh_test_alloc_counter_deinit(&counter);
}

lh_void
str_assign_from_empty_string_empties_target(lh_test_t *test)
{
    lh_str_t s;

    lh_str_init(&s);
    lh_str_t empty;
    lh_str_init(&empty);
    lh_str_append(&s, "abc", 3);
    lh_str_assign(&s, &empty);
    lh_test_check(test, lh_str_is_empty(&s));
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), ""), 0);

    lh_str_deinit(&empty);
    lh_str_deinit(&s);
}

lh_void
str_append_first_append_grows_once_for_text_and_terminator(lh_test_t *test)
{
    lh_test_alloc_counter_t counter;

    lh_test_alloc_counter_init(&counter);
    lh_str_t s;

    lh_str_init(&s);
    lh_str_append(&s, "segment", 7);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 1);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "segment"), 0);
    lh_str_deinit(&s);
    lh_test_alloc_counter_deinit(&counter);
}

lh_void
str_reserve_then_appends_within_it_do_not_allocate(lh_test_t *test)
{
    lh_test_alloc_counter_t counter;

    lh_test_alloc_counter_init(&counter);
    lh_str_t s;

    lh_str_init(&s);
    lh_str_reserve(&s, 64);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 1);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), ""), 0);
    for (int i = 0; i < 64; ++i)
    {
        lh_str_push_back(&s, 'x');
    }
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 1);
    lh_test_check_eq(test, lh_str_get_size(&s), 64u);
    lh_test_check_eq(test, lh_str_get_data(&s)[64], '\0');
    lh_str_deinit(&s);
    lh_test_alloc_counter_deinit(&counter);
}

lh_void
str_clear_keeps_the_buffer_for_reuse(lh_test_t *test)
{
    lh_test_alloc_counter_t counter;

    lh_test_alloc_counter_init(&counter);
    lh_str_t s;

    lh_str_init(&s);
    lh_str_append(&s, "abcdef", 6);
    lh_str_clear(&s);
    lh_str_append(&s, "xyz", 3);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 1);
    lh_test_check_eq(test, strcmp(lh_str_get_data(&s), "xyz"), 0);
    lh_str_deinit(&s);
    lh_test_alloc_counter_deinit(&counter);
}

lh_void
str_is_equal_compares_the_characters_byte_for_byte(lh_test_t *test)
{
    lh_str_t a;
    lh_str_init(&a);
    lh_str_t b;
    lh_str_init(&b);
    lh_test_check(test, lh_str_is_equal(&a, &b));
    lh_str_assign_view(&a, lh_str_view_lit("host"));
    lh_test_check(test, !lh_str_is_equal(&a, &b));
    lh_str_assign_view(&b, lh_str_view_lit("HOST"));
    lh_test_check(test, !lh_str_is_equal(&a, &b));
    lh_str_assign_view(&b, lh_str_view_lit("host"));
    lh_test_check(test, lh_str_is_equal(&a, &b));
    lh_str_deinit(&a);
    lh_str_deinit(&b);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_contract, delegated_checks_reject_null_arguments),
    lh_test_entry_of(str_init, starts_empty_and_terminated),
    lh_test_entry_of(str_terminate, writes_the_nul_only_when_there_is_a_buffer),
    lh_test_entry_of(str_push_back, appends_chars_and_stays_terminated),
    lh_test_entry_of(str_append, appends_text_and_stays_terminated),
    lh_test_entry_of(str_push_back, survives_many_reallocations_still_terminated),
    lh_test_entry_of(str_clear, empties_but_keeps_buffer_terminated),
    lh_test_entry_of(str_as_view, reflects_current_contents),
    lh_test_entry_of(str_truncate, shrinks_and_stays_terminated),
    lh_test_entry_of(str_append_view, appends_view_and_skips_empty),
    lh_test_entry_of(str_append_uint, appends_the_digits_of_a_number),
    lh_test_entry_of(str_append_sint, appends_a_minus_before_a_negative_number),
    lh_test_entry_of(str_append_str, appends_other_string),
    lh_test_entry_of(str_assign, replaces_contents),
    lh_test_entry_of(str_join, glues_views_with_sep),
    lh_test_entry_of(str_format, writes_into_self),
    lh_test_entry_of(str_init, allocates_nothing),
    lh_test_entry_of(str_bufferless, every_reader_and_reset_works_before_first_grow),
    lh_test_entry_of(str_assign, from_empty_string_empties_target),
    lh_test_entry_of(str_append, first_append_grows_once_for_text_and_terminator),
    lh_test_entry_of(str_reserve, then_appends_within_it_do_not_allocate),
    lh_test_entry_of(str_clear, keeps_the_buffer_for_reuse),
    lh_test_entry_of(str_is_equal, compares_the_characters_byte_for_byte),
};

const lh_test_list_t lh_core_str_tests = lh_test_list_initializer(entries);
