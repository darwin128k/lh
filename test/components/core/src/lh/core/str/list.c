#include <string.h>

#include <lh/core/str/list.h>
#include <lh/test/alloc/counter.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
str_list_contract_delegated_check_rejects_null_output(lh_test_t *test)
{
    lh_str_list_t list;
    lh_str_list_init(&list);
    lh_str_list_push_back(&list, lh_str_view_lit("only"));
    lh_test_check_death_of_assert(test, lh_str_list_get(&list, 0U, lh_null));
    lh_str_list_deinit(&list);
}

lh_test_string_t
as_string(lh_str_view_t view)
{
    if (lh_str_view_is_empty(&view))
    {
        return lh_test_string_from("");
    }
    return lh_test_string_from_bytes(lh_str_view_get_data(&view), lh_str_view_get_size(&view));
}

struct str_list
{
    lh_str_list_t list;
};

typedef struct str_list str_list_t;

lh_void
str_list_init(str_list_t *self)
{
    const str_list_t zero = {0};

    *self = zero;
    lh_str_list_init(&self->list);
}

lh_void
str_list_deinit(str_list_t *self)
{
    lh_str_list_deinit(&self->list);
}

lh_void
str_list_get_span_locates_each_element_in_the_shared_buffer(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    lh_str_list_push_back(&self.list, lh_str_view_lit("ab"));
    lh_str_list_push_back(&self.list, lh_str_view_lit("cde"));

    lh_str_list_span_t span;
    lh_str_list_get_span(&self.list, 1, &span);
    lh_test_check_eq(test, span.offset, 3u); // "ab" and its NUL come first
    lh_test_check_eq(test, span.size, 3u);
    lh_test_check_eq(test, lh_array_get_size(lh_str_list_get_spans(&self.list)), 2u);
    lh_test_check_eq(
        test, strcmp(lh_str_get_data(lh_str_list_get_chars(&self.list)) + span.offset, "cde"), 0);
    str_list_deinit(&self);
}

lh_void
str_list_starts_empty_without_allocating(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    lh_str_list_t fresh;
    lh_test_alloc_counter_t counter;

    lh_test_alloc_counter_init(&counter);

    lh_str_list_init(&fresh);
    lh_test_check(test, lh_str_list_is_empty(&fresh));
    lh_test_check_eq(test, lh_str_list_get_size(&fresh), 0u);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 0);
    lh_str_list_deinit(&fresh);
    str_list_deinit(&self);
    lh_test_alloc_counter_deinit(&counter);
}

lh_void
str_list_push_back_returns_indices_and_keeps_empty_elements(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    lh_test_check_eq(test, lh_str_list_push_back(&self.list, lh_str_view_lit("one")), 0u);
    lh_test_check_eq(test, lh_str_list_push_back(&self.list, lh_str_view_lit("")), 1u);
    lh_test_check_eq(test, lh_str_list_push_back(&self.list, lh_str_view_lit("three")), 2u);

    lh_test_require_eq(test, lh_str_list_get_size(&self.list), 3u);
    lh_str_view_t list_get_8;

    lh_str_list_get(&self.list, 0, &list_get_8);
    lh_test_check_string_eq(test, as_string(list_get_8), "one");
    lh_str_view_t list_get_7;

    lh_str_list_get(&self.list, 1, &list_get_7);
    lh_test_check_string_eq(test, as_string(list_get_7), "");
    lh_str_view_t list_get_6;

    lh_str_list_get(&self.list, 2, &list_get_6);
    lh_test_check_string_eq(test, as_string(list_get_6), "three");
    str_list_deinit(&self);
}

lh_void
str_list_get_data_is_nul_terminated_per_element(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    lh_str_list_push_back(&self.list, lh_str_view_lit("alpha"));
    lh_str_list_push_back(&self.list, lh_str_view_lit(""));
    lh_str_list_push_back(&self.list, lh_str_view_lit("beta"));

    lh_test_check_text_eq(test, lh_str_list_get_data(&self.list, 0), "alpha");
    lh_test_check_text_eq(test, lh_str_list_get_data(&self.list, 1), "");
    lh_test_check_text_eq(test, lh_str_list_get_data(&self.list, 2), "beta");
    str_list_deinit(&self);
}

lh_void
str_list_push_back_str_copies_the_string(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    lh_str_t s;

    lh_str_init(&s);
    lh_str_append(&s, "copy", 4);
    lh_str_list_push_back_str(&self.list, &s);
    lh_str_clear(&s);
    lh_str_append(&s, "changed", 7);
    lh_str_view_t list_get_5;

    lh_str_list_get(&self.list, 0, &list_get_5);
    lh_test_check_string_eq(test, as_string(list_get_5), "copy");
    lh_str_deinit(&s);
    str_list_deinit(&self);
}

lh_void
str_list_growth_keeps_earlier_elements(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    lh_str_list_push_back(&self.list, lh_str_view_lit("first"));
    for (int i = 0; i < 1000; ++i)
    {
        lh_str_list_push_back(&self.list, lh_str_view_lit("grow"));
    }
    lh_test_require_eq(test, lh_str_list_get_size(&self.list), 1001u);
    lh_test_check_text_eq(test, lh_str_list_get_data(&self.list, 0), "first");
    lh_test_check_text_eq(test, lh_str_list_get_data(&self.list, 1000), "grow");
    str_list_deinit(&self);
}

lh_void
str_list_clear_keeps_buffers_for_reuse(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    lh_str_list_split_of(&self.list, lh_str_view_lit("a/b/c/d"), "/", 1);
    lh_str_list_clear(&self.list);
    lh_test_check(test, lh_str_list_is_empty(&self.list));

    lh_test_alloc_counter_t counter;

    lh_test_alloc_counter_init(&counter);
    lh_str_list_split_of(&self.list, lh_str_view_lit("w/x/y/z"), "/", 1);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 0);
    lh_str_view_t list_get_4;

    lh_str_list_get(&self.list, 3, &list_get_4);
    lh_test_check_string_eq(test, as_string(list_get_4), "z");
    str_list_deinit(&self);
    lh_test_alloc_counter_deinit(&counter);
}

lh_void
str_list_join_glues_with_separator(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    lh_str_list_push_back(&self.list, lh_str_view_lit("one"));
    lh_str_list_push_back(&self.list, lh_str_view_lit(""));
    lh_str_list_push_back(&self.list, lh_str_view_lit("three"));
    lh_str_t out;
    lh_str_init(&out);
    lh_str_list_join(&self.list, &out, ',');
    lh_test_check_text_eq(test, lh_str_get_data(&out), "one,,three");
    lh_str_deinit(&out);
    str_list_deinit(&self);
}

lh_void
str_list_assign_copies_every_element(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    lh_str_list_push_back(&self.list, lh_str_view_lit("x"));
    lh_str_list_push_back(&self.list, lh_str_view_lit("yy"));
    lh_str_list_t copy;
    lh_str_list_init(&copy);
    lh_str_list_push_back(&copy, lh_str_view_lit("old"));
    lh_str_list_assign(&copy, &self.list);
    lh_test_require_eq(test, lh_str_list_get_size(&copy), 2u);
    lh_test_check_text_eq(test, lh_str_list_get_data(&copy, 1), "yy");
    lh_str_list_assign(&copy, &copy);
    lh_test_check_eq(test, lh_str_list_get_size(&copy), 2u);
    lh_str_list_deinit(&copy);
    str_list_deinit(&self);
}

lh_void
str_list_append_other_and_self(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    lh_str_list_push_back(&self.list, lh_str_view_lit("a"));
    lh_str_list_t other;
    lh_str_list_init(&other);
    lh_str_list_push_back(&other, lh_str_view_lit("b"));
    lh_str_list_push_back(&other, lh_str_view_lit("c"));
    lh_str_list_append(&self.list, &other);
    lh_test_require_eq(test, lh_str_list_get_size(&self.list), 3u);
    lh_test_check_text_eq(test, lh_str_list_get_data(&self.list, 2), "c");

    lh_str_list_append(&self.list, &self.list);
    lh_test_require_eq(test, lh_str_list_get_size(&self.list), 6u);
    lh_test_check_text_eq(test, lh_str_list_get_data(&self.list, 3), "a");
    lh_test_check_text_eq(test, lh_str_list_get_data(&self.list, 5), "c");
    lh_str_list_deinit(&other);
    str_list_deinit(&self);
}

lh_void
str_list_split_of_skips_empty_pieces(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    static const lh_char_t seps[] = {'/', '\\'};

    lh_str_list_split_of(&self.list, lh_str_view_lit("//C:\\Users/x\\\\"), seps, 2);
    lh_test_require_eq(test, lh_str_list_get_size(&self.list), 3u);
    lh_str_view_t list_get_3;

    lh_str_list_get(&self.list, 0, &list_get_3);
    lh_test_check_string_eq(test, as_string(list_get_3), "C:");
    lh_str_view_t list_get_2;

    lh_str_list_get(&self.list, 1, &list_get_2);
    lh_test_check_string_eq(test, as_string(list_get_2), "Users");
    lh_str_view_t list_get_1;

    lh_str_list_get(&self.list, 2, &list_get_1);
    lh_test_check_string_eq(test, as_string(list_get_1), "x");
    str_list_deinit(&self);
}

lh_void
str_list_get_out_of_range_dies(lh_test_t *test)
{
    str_list_t self;

    str_list_init(&self);
    lh_str_list_push_back(&self.list, lh_str_view_lit("only"));
    lh_str_view_t list_get;

    lh_test_check_death_of_assert(test, lh_str_list_get(&self.list, 1, &list_get));
    lh_test_check_death_of_assert(test, (lh_void)lh_str_list_get_data(&self.list, 1));
    str_list_deinit(&self);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_list_contract, delegated_check_rejects_null_output),
    lh_test_entry_of(str_list, get_span_locates_each_element_in_the_shared_buffer),
    lh_test_entry_of(str_list, starts_empty_without_allocating),
    lh_test_entry_of(str_list, push_back_returns_indices_and_keeps_empty_elements),
    lh_test_entry_of(str_list, get_data_is_nul_terminated_per_element),
    lh_test_entry_of(str_list, push_back_str_copies_the_string),
    lh_test_entry_of(str_list, growth_keeps_earlier_elements),
    lh_test_entry_of(str_list, clear_keeps_buffers_for_reuse),
    lh_test_entry_of(str_list, join_glues_with_separator),
    lh_test_entry_of(str_list, assign_copies_every_element),
    lh_test_entry_of(str_list, append_other_and_self),
    lh_test_entry_of(str_list, split_of_skips_empty_pieces),
    lh_test_entry_of(str_list, get_out_of_range_dies),
};

const lh_test_list_t lh_core_str_list_tests = lh_test_list_initializer(entries);
