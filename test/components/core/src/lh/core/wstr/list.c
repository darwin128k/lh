#include <wchar.h>

#include <lh/core/wstr/list.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
wstr_list_contract_delegated_check_rejects_null_output(lh_test_t *test)
{
    lh_wstr_list_t list;
    lh_wstr_list_init(&list);
    lh_wstr_list_push_back(&list, lh_wstr_view_lit(L"only"));
    lh_test_check_death_of_assert(test, lh_wstr_list_get(&list, 0U, lh_null));
    lh_wstr_list_deinit(&list);
}

lh_bool_t
is_wide_text(lh_wstr_view_t view, const lh_wchar_t *text)
{
    const lh_usize_t size = lh_wstr_view_get_size(&view);

    return wcslen(text) == size &&
           (size == 0u || wmemcmp(lh_wstr_view_get_data(&view), text, size) == 0);
}

struct wstr_list
{
    lh_wstr_list_t list;
};

typedef struct wstr_list wstr_list_t;

lh_void
wstr_list_init(wstr_list_t *self)
{
    const wstr_list_t zero = {0};

    *self = zero;
    lh_wstr_list_init(&self->list);
}

lh_void
wstr_list_deinit(wstr_list_t *self)
{
    lh_wstr_list_deinit(&self->list);
}

lh_void
wstr_list_elements_are_wide_characters_not_bytes(lh_test_t *test)
{
    wstr_list_t self;

    wstr_list_init(&self);
    lh_wstr_list_push_back(&self.list, lh_wstr_view_lit(L"alpha"));
    lh_wstr_list_push_back(&self.list, lh_wstr_view_lit(L""));
    lh_wstr_list_push_back(&self.list, lh_wstr_view_lit(L"\x0436\x0443\x043a"));

    lh_test_require_eq(test, lh_wstr_list_get_size(&self.list), 3u);
    lh_wstr_view_t list_get_3;

    lh_wstr_list_get(&self.list, 0, &list_get_3);
    lh_test_check(test, is_wide_text(list_get_3, L"alpha"));
    lh_wstr_view_t list_get_2;

    lh_wstr_list_get(&self.list, 1, &list_get_2);
    lh_test_check(test, is_wide_text(list_get_2, L""));
    lh_wstr_view_t list_get_1;

    lh_wstr_list_get(&self.list, 2, &list_get_1);
    lh_test_check(test, is_wide_text(list_get_1, L"\x0436\x0443\x043a"));
    lh_test_check_eq(test, wcscmp(lh_wstr_list_get_data(&self.list, 2), L"\x0436\x0443\x043a"), 0);
    lh_test_check_eq(test, wcscmp(lh_wstr_list_get_data(&self.list, 1), L""), 0);
    wstr_list_deinit(&self);
}

lh_void
wstr_list_join_assign_append_self(lh_test_t *test)
{
    wstr_list_t self;

    wstr_list_init(&self);
    lh_wstr_list_push_back(&self.list, lh_wstr_view_lit(L"a"));
    lh_wstr_list_push_back(&self.list, lh_wstr_view_lit(L"bc"));
    lh_wstr_t out;
    lh_wstr_init(&out);
    lh_wstr_list_join(&self.list, &out, L'|');
    lh_test_check_eq(test, wcscmp(lh_wstr_get_data(&out), L"a|bc"), 0);

    lh_wstr_list_t copy;
    lh_wstr_list_init(&copy);
    lh_wstr_list_assign(&copy, &self.list);
    lh_wstr_list_append(&copy, &copy);
    lh_test_require_eq(test, lh_wstr_list_get_size(&copy), 4u);
    lh_test_check_eq(test, wcscmp(lh_wstr_list_get_data(&copy, 3), L"bc"), 0);

    lh_wstr_list_deinit(&copy);
    lh_wstr_deinit(&out);
    wstr_list_deinit(&self);
}

lh_void
wstr_list_get_out_of_range_dies(lh_test_t *test)
{
    wstr_list_t self;

    wstr_list_init(&self);
    lh_wstr_view_t list_get;

    lh_test_check_death_of_assert(test, lh_wstr_list_get(&self.list, 0, &list_get));
    wstr_list_deinit(&self);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(wstr_list_contract, delegated_check_rejects_null_output),
    lh_test_entry_of(wstr_list, elements_are_wide_characters_not_bytes),
    lh_test_entry_of(wstr_list, join_assign_append_self),
    lh_test_entry_of(wstr_list, get_out_of_range_dies),
};

const lh_test_list_t lh_core_wstr_list_tests = lh_test_list_initializer(entries);
