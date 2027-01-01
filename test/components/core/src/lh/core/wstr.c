#include <wchar.h>

#include <lh/core/wstr.h>
#include <lh/test/alloc/counter.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
wstr_contract_delegated_checks_reject_null_arguments(lh_test_t *test)
{
    lh_wstr_t text;
    lh_wstr_init(&text);
    lh_test_check_death_of_assert(test, lh_wstr_as_view(&text, lh_null));
    lh_test_check_death_of_assert(test, lh_wstr_truncate(lh_null, 0U));
    lh_wstr_deinit(&text);
}

lh_void
wstr_init_allocates_nothing_and_reads_empty(lh_test_t *test)
{
    lh_test_alloc_counter_t counter;

    lh_test_alloc_counter_init(&counter);
    lh_wstr_t s;

    lh_wstr_init(&s);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 0);
    lh_test_check(test, lh_wstr_is_empty(&s));
    lh_test_check_eq(test, wcscmp(lh_wstr_get_data(&s), L""), 0);
    lh_wstr_deinit(&s);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 0);
    lh_test_alloc_counter_deinit(&counter);
}

lh_void
wstr_bufferless_readers_and_resets_work_before_first_grow(lh_test_t *test)
{
    lh_wstr_t s;

    lh_wstr_init(&s);
    lh_wstr_t other;
    lh_wstr_init(&other);
    lh_wstr_clear(&s);
    lh_wstr_truncate(&s, 0);
    lh_wstr_view_t view;

    lh_wstr_as_view(&s, &view);
    lh_test_check(test, lh_wstr_view_is_empty(&view));
    lh_wstr_assign(&s, &other);
    lh_wstr_append_str(&s, &other);
    lh_test_check_eq(test, wcscmp(lh_wstr_get_data(&s), L""), 0);
    lh_wstr_deinit(&other);
    lh_wstr_deinit(&s);
}

lh_void
wstr_append_grows_once_and_stays_terminated(lh_test_t *test)
{
    lh_test_alloc_counter_t counter;

    lh_test_alloc_counter_init(&counter);
    lh_wstr_t s;

    lh_wstr_init(&s);
    lh_wstr_append(&s, L"\x0436\x0443\x043a", 3);
    lh_test_check_eq(test, lh_test_alloc_counter_get_count(&counter), 1);
    lh_test_check_eq(test, lh_wstr_get_size(&s), 3u);
    lh_test_check_eq(test, wcscmp(lh_wstr_get_data(&s), L"\x0436\x0443\x043a"), 0);
    lh_wstr_deinit(&s);
    lh_test_alloc_counter_deinit(&counter);
}

lh_void
wstr_truncate_shrinks_and_stays_terminated(lh_test_t *test)
{
    lh_wstr_t s;

    lh_wstr_init(&s);
    lh_wstr_append(&s, L"abcdef", 6);
    lh_wstr_truncate(&s, 2);
    lh_test_check_eq(test, lh_wstr_get_size(&s), 2u);
    lh_test_check_eq(test, wcscmp(lh_wstr_get_data(&s), L"ab"), 0);
    lh_wstr_deinit(&s);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(wstr_contract, delegated_checks_reject_null_arguments),
    lh_test_entry_of(wstr_init, allocates_nothing_and_reads_empty),
    lh_test_entry_of(wstr_bufferless, readers_and_resets_work_before_first_grow),
    lh_test_entry_of(wstr_append, grows_once_and_stays_terminated),
    lh_test_entry_of(wstr_truncate, shrinks_and_stays_terminated),
};

const lh_test_list_t lh_core_wstr_tests = lh_test_list_initializer(entries);
