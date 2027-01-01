#include <lh/core/fs/path.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_usize_t
segment_count(const char *text, lh_fs_path_style_t style)
{
    lh_fs_path_t path;
    lh_fs_path_init(&path);
    lh_str_view_t view;
    lh_str_view_init(&view, text);
    lh_fs_path_set(&path, view, style);
    const lh_usize_t count = lh_fs_path_get_segment_count(&path);
    lh_fs_path_deinit(&path);
    return count;
}

lh_void
fs_path_get_segment_count_empty_and_root_only(lh_test_t *test)
{
    lh_test_check_eq(test, segment_count("", lh_fs_path_style_posix), 0u);
    lh_test_check_eq(test, segment_count("/", lh_fs_path_style_posix), 0u);
    lh_test_check_eq(test, segment_count("C:\\", lh_fs_path_style_windows), 0u);
    lh_test_check_eq(test, segment_count("C:", lh_fs_path_style_windows), 0u);
}

lh_void
fs_path_get_segment_count_relative_and_absolute(lh_test_t *test)
{
    lh_test_check_eq(test, segment_count("a", lh_fs_path_style_posix), 1u);
    lh_test_check_eq(test, segment_count("a/b/c", lh_fs_path_style_posix), 3u);
    lh_test_check_eq(test, segment_count("/usr/local/bin", lh_fs_path_style_posix), 3u);
    lh_test_check_eq(test, segment_count("C:\\Users\\me\\file.txt", lh_fs_path_style_windows), 3u);
}

lh_void
fs_path_get_segment_count_repeated_and_trailing_separators_are_normalized_away(lh_test_t *test)
{
    lh_test_check_eq(test, segment_count("//a///b//", lh_fs_path_style_posix), 2u);
    lh_test_check_eq(test, segment_count("a\\/\\b\\", lh_fs_path_style_windows), 2u);
    lh_test_check_eq(test, segment_count("C:\\\\a\\\\b", lh_fs_path_style_windows), 2u);
}

lh_void
fs_path_get_segment_count_backslash_is_a_name_character_in_posix_style(lh_test_t *test)
{
    lh_test_check_eq(test, segment_count("a\\b/c", lh_fs_path_style_posix), 2u);
}

lh_void
fs_path_get_segment_count_matches_get_segment(lh_test_t *test)
{
    lh_fs_path_t path;
    lh_fs_path_init(&path);
    lh_fs_path_set(&path, lh_str_view_lit("/x/yy/zzz"), lh_fs_path_style_posix);
    lh_test_require_eq(test, lh_fs_path_get_segment_count(&path), 3u);
    lh_str_view_t last;

    lh_fs_path_get_segment(&path, 2, &last);
    lh_test_check_eq(test, lh_str_view_get_size(&last), 3u);
    lh_fs_path_deinit(&path);
}

lh_void
fs_path_get_segment_count_after_join(lh_test_t *test)
{
    lh_fs_path_t dir, name, root, out;
    lh_fs_path_init(&dir);
    lh_fs_path_init(&name);
    lh_fs_path_init(&root);
    lh_fs_path_init(&out);
    lh_fs_path_set(&dir, lh_str_view_lit("/a/b"), lh_fs_path_style_posix);
    lh_fs_path_set(&name, lh_str_view_lit("c/d"), lh_fs_path_style_posix);
    lh_fs_path_set(&root, lh_str_view_lit("/"), lh_fs_path_style_posix);

    lh_test_require(test, lh_fs_path_join(&out, &dir, &name));
    lh_test_check_eq(test, lh_fs_path_get_segment_count(&out), 4u);
    lh_test_require(test, lh_fs_path_join(&out, &root, &name));
    lh_test_check_eq(test, lh_fs_path_get_segment_count(&out), 2u);

    lh_fs_path_deinit(&out);
    lh_fs_path_deinit(&root);
    lh_fs_path_deinit(&name);
    lh_fs_path_deinit(&dir);
}

lh_void
fs_path_equals_same_root_and_text(lh_test_t *test)
{
    lh_fs_path_t a;

    lh_fs_path_init(&a);
    lh_fs_path_t b;
    lh_fs_path_init(&b);
    lh_fs_path_set(&a, lh_str_view_lit("C:\\Foo\\bar"), lh_fs_path_style_windows);
    lh_fs_path_set(&b, lh_str_view_lit("C:/Foo/bar"), lh_fs_path_style_windows);
    lh_test_check(test, lh_fs_path_equals(&a, &b, lh_bool_false));

    lh_fs_path_set(&b, lh_str_view_lit("c:/foo/bar"), lh_fs_path_style_windows);
    lh_test_check(test, !lh_fs_path_equals(&a, &b, lh_bool_false));
    lh_test_check(test, lh_fs_path_equals(&a, &b, lh_bool_true));

    lh_fs_path_set(&b, lh_str_view_lit("/Foo/bar"), lh_fs_path_style_posix);
    lh_test_check(test, !lh_fs_path_equals(&a, &b, lh_bool_true));

    lh_fs_path_deinit(&b);
    lh_fs_path_deinit(&a);
}

lh_void
fs_path_parent_drops_the_last_segment(lh_test_t *test)
{
    lh_fs_path_t path;

    lh_fs_path_init(&path);
    lh_str_t text;
    lh_str_init(&text);

    lh_fs_path_set(&path, lh_str_view_lit("C:\\a\\b\\c.txt"), lh_fs_path_style_windows);
    lh_test_require(test, lh_fs_path_parent(&path, &path));
    lh_fs_path_to_str(&path, lh_fs_path_style_posix, &text);
    lh_test_check_text_eq(test, lh_str_get_data(&text), "C:/a/b");

    lh_test_require(test, lh_fs_path_parent(&path, &path));
    lh_fs_path_to_str(&path, lh_fs_path_style_posix, &text);
    lh_test_check_text_eq(test, lh_str_get_data(&text), "C:/a");

    lh_test_require(test, lh_fs_path_parent(&path, &path));
    lh_test_check(test, lh_fs_path_is_root(&path));
    lh_test_check(test, !lh_fs_path_parent(&path, &path));
    lh_test_check(test, lh_fs_path_is_root(&path));

    lh_fs_path_set(&path, lh_str_view_lit("a"), lh_fs_path_style_posix);
    lh_test_require(test, lh_fs_path_parent(&path, &path));
    lh_test_check(test, lh_fs_path_is_empty(&path));

    lh_str_deinit(&text);
    lh_fs_path_deinit(&path);
}

lh_void
fs_path_network_preserves_windows_network_root_through_rendering(lh_test_t *test)
{
    lh_fs_path_t path, copy;
    lh_fs_path_init(&path);
    lh_fs_path_init(&copy);
    lh_str_t text;
    lh_str_init(&text);
    lh_fs_path_set(&path, lh_str_view_lit("//server/share/folder"), lh_fs_path_style_windows);
    lh_test_check_eq(test, lh_fs_path_get_root_kind(&path), lh_fs_path_root_kind_network);
    lh_test_check(test, lh_fs_path_is_absolute(&path));
    lh_test_check_eq(test, lh_fs_path_get_segment_count(&path), 3U);
    lh_fs_path_to_str(&path, lh_fs_path_style_windows, &text);
    lh_str_view_t view;
    lh_str_as_view(&text, &view);
    lh_fs_path_set(&copy, view, lh_fs_path_style_windows);
    lh_test_check(test, lh_fs_path_equals(&path, &copy, lh_bool_false));
    lh_fs_path_to_str(&copy, lh_fs_path_style_posix, &text);
    lh_test_check_text_eq(test, lh_str_get_data(&text), "//server/share/folder");
    lh_str_deinit(&text);
    lh_fs_path_deinit(&copy);
    lh_fs_path_deinit(&path);
}

lh_void
fs_path_try_get_name_is_the_last_segment(lh_test_t *test)
{
    lh_str_view_t name = lh_str_view_lit("untouched");

    lh_fs_path_t path;
    lh_fs_path_init(&path);
    lh_test_check(test, !lh_fs_path_try_get_name(&path, &name));
    lh_fs_path_set(&path, lh_str_view_lit("/"), lh_fs_path_style_posix);
    lh_test_check(test, !lh_fs_path_try_get_name(&path, &name));
    lh_test_check_eq(test, lh_str_view_get_size(&name), 9u);

    lh_fs_path_set(&path, lh_str_view_lit("/a/b/c.so/"), lh_fs_path_style_posix);
    lh_test_require(test, lh_fs_path_try_get_name(&path, &name));
    const lh_str_view_t want = lh_str_view_lit("c.so");
    lh_test_check(test, lh_str_view_equals(&name, &want, lh_bool_false));
    lh_fs_path_deinit(&path);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(fs_path_get_segment_count, empty_and_root_only),
    lh_test_entry_of(fs_path_get_segment_count, relative_and_absolute),
    lh_test_entry_of(fs_path_get_segment_count,
                     repeated_and_trailing_separators_are_normalized_away),
    lh_test_entry_of(fs_path_get_segment_count, backslash_is_a_name_character_in_posix_style),
    lh_test_entry_of(fs_path_get_segment_count, matches_get_segment),
    lh_test_entry_of(fs_path_get_segment_count, after_join),
    lh_test_entry_of(fs_path_equals, same_root_and_text),
    lh_test_entry_of(fs_path_parent, drops_the_last_segment),
    lh_test_entry_of(fs_path_network, preserves_windows_network_root_through_rendering),
    lh_test_entry_of(fs_path_try_get_name, is_the_last_segment),
};

const lh_test_list_t lh_core_fs_path_tests = lh_test_list_initializer(entries);
