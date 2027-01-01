#include <lh/os/loader/list.h>
#include <lh/os/system/name.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* Writes every entry down, with a bar after it. */
lh_void
list_collect(lh_ptr user, const lh_str_view_t *entry)
{
    lh_test_string_t *found = user;

    lh_test_string_append_string(found, lh_test_string_from_view(*entry));
    lh_test_string_append_char(found, '|');
}

lh_test_string_t
system_name(lh_void)
{
    lh_str_view_t view;

    lh_os_system_get_name(&view);
    return lh_test_string_from_view(view);
}

lh_void
os_loader_list_is_skipped_for_blank_and_comment_lines(lh_test_t *test)
{
    const lh_str_view_t blank = lh_str_view_lit("");
    const lh_str_view_t semicolon = lh_str_view_lit("; note");
    const lh_str_view_t hash = lh_str_view_lit("# note");
    const lh_str_view_t entry = lh_str_view_lit("qproto");

    lh_test_check(test, lh_os_loader_list_is_skipped(&blank));
    lh_test_check(test, lh_os_loader_list_is_skipped(&semicolon));
    lh_test_check(test, lh_os_loader_list_is_skipped(&hash));
    lh_test_check(test, !lh_os_loader_list_is_skipped(&entry));
}

lh_void
os_loader_list_try_get_section_reads_a_trimmed_name(lh_test_t *test)
{
    const lh_str_view_t good = lh_str_view_lit("[ linux ]");
    const lh_str_view_t empty = lh_str_view_lit("[  ]");
    const lh_str_view_t nested = lh_str_view_lit("[a]b]");
    const lh_str_view_t open = lh_str_view_lit("[linux");
    lh_str_view_t name = lh_str_view_lit("untouched");

    lh_test_check(test, !lh_os_loader_list_try_get_section(&empty, &name));
    lh_test_check(test, !lh_os_loader_list_try_get_section(&nested, &name));
    lh_test_check(test, !lh_os_loader_list_try_get_section(&open, &name));
    lh_test_check_eq(test, lh_str_view_get_size(&name), 9U);
    lh_test_require(test, lh_os_loader_list_try_get_section(&good, &name));
    const lh_str_view_t want = lh_str_view_lit("linux");
    lh_test_check(test, lh_str_view_equals(&name, &want, lh_bool_false));
}

lh_void
os_loader_list_is_section_active_for_none_any_modules_and_this_system(lh_test_t *test)
{
    const lh_str_view_t none = lh_str_view_lit("");
    const lh_str_view_t any = lh_str_view_lit("ANY");
    const lh_str_view_t modules = lh_str_view_lit("modules");
    const lh_str_view_t other = lh_str_view_lit("amiga");
    const lh_test_string_t own = system_name();
    lh_str_view_t mine;
    lh_str_view_init_by_size(&mine, own.data, own.size);

    lh_test_check(test, lh_os_loader_list_is_section_active(&none));
    lh_test_check(test, lh_os_loader_list_is_section_active(&any));
    lh_test_check(test, lh_os_loader_list_is_section_active(&modules));
    lh_test_check(test, lh_os_loader_list_is_section_active(&mine));
    lh_test_check(test, !lh_os_loader_list_is_section_active(&other));
}

lh_void
os_loader_list_try_read_hands_the_entries_for_this_system_in_order(lh_test_t *test)
{
    lh_test_string_t text = lh_test_string_from("\xEF\xBB\xBF; modules\r\n"
                                                "  first  \n"
                                                "[amiga]\n"
                                                "never\n"
                                                "[");
    lh_test_string_t found = lh_test_string_from(lh_null);
    lh_usize_t bad = 0U;
    lh_str_view_t view;

    lh_test_string_append_string(&text, system_name());
    lh_test_string_append(&text, "]\n"
                                 "# skipped\n"
                                 "second\n"
                                 "[any]\n"
                                 "third\n");
    lh_str_view_init_by_size(&view, text.data, text.size);
    lh_test_require(test, lh_os_loader_list_try_read(&view, list_collect, &found, &bad));
    lh_test_check_string_eq(test, found, "first|second|third|");
    lh_test_check_eq(test, bad, 0U);
}

lh_void
os_loader_list_try_read_stops_at_a_malformed_section(lh_test_t *test)
{
    const lh_str_view_t view = lh_str_view_lit("first\n\n[broken\nsecond\n");
    lh_test_string_t found = lh_test_string_from(lh_null);
    lh_usize_t bad = 0U;

    lh_test_check(test, !lh_os_loader_list_try_read(&view, list_collect, &found, &bad));
    lh_test_check_string_eq(test, found, "first|");
    lh_test_check_eq(test, bad, 3U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_loader_list, is_skipped_for_blank_and_comment_lines),
    lh_test_entry_of(os_loader_list, try_get_section_reads_a_trimmed_name),
    lh_test_entry_of(os_loader_list, is_section_active_for_none_any_modules_and_this_system),
    lh_test_entry_of(os_loader_list, try_read_hands_the_entries_for_this_system_in_order),
    lh_test_entry_of(os_loader_list, try_read_stops_at_a_malformed_section),
};

const lh_test_list_t lh_os_loader_list_tests = lh_test_list_initializer(entries);
