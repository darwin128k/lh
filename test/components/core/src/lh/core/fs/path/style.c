#include <lh/core/fs/path/style.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
fs_path_style_is_sep_slash_separates_in_every_style(lh_test_t *test)
{
    lh_test_check(test, lh_fs_path_style_is_sep(lh_fs_path_style_posix, '/'));
    lh_test_check(test, lh_fs_path_style_is_sep(lh_fs_path_style_windows, '/'));
}

lh_void
fs_path_style_is_sep_backslash_separates_only_on_windows(lh_test_t *test)
{
    lh_test_check(test, !lh_fs_path_style_is_sep(lh_fs_path_style_posix, '\\'));
    lh_test_check(test, lh_fs_path_style_is_sep(lh_fs_path_style_windows, '\\'));
}

lh_void
fs_path_style_is_sep_other_characters_never_separate(lh_test_t *test)
{
    lh_test_check(test, !lh_fs_path_style_is_sep(lh_fs_path_style_posix, 'a'));
    lh_test_check(test, !lh_fs_path_style_is_sep(lh_fs_path_style_windows, ':'));
}

lh_void
fs_path_style_get_sep_rendered_separator(lh_test_t *test)
{
    lh_test_check_eq(test, lh_fs_path_style_get_sep(lh_fs_path_style_posix), '/');
    lh_test_check_eq(test, lh_fs_path_style_get_sep(lh_fs_path_style_windows), '\\');
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(fs_path_style_is_sep, slash_separates_in_every_style),
    lh_test_entry_of(fs_path_style_is_sep, backslash_separates_only_on_windows),
    lh_test_entry_of(fs_path_style_is_sep, other_characters_never_separate),
    lh_test_entry_of(fs_path_style_get_sep, rendered_separator),
};

const lh_test_list_t lh_core_fs_path_style_tests = lh_test_list_initializer(entries);
