#include <lh/os/fs/path.h>
#include <lh/os/system/fs/dir.h>
#include <lh/os/system/fs/file.h>
#include <lh/os/system/fs/path.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/fs/dir.h>
#include <lh/test/os/fs/file.h>
#include <lh/test/string.h>

#if defined(_WIN32)
#    include <windows.h>
#else
#    include <unistd.h>
#endif

#define ROOT "lh_test_canonical"
#define NESTED ROOT "/nested"
#define ALIAS ROOT "/alias"

/* A name in Cyrillic letters, in UTF-8. */
#define UNICODE_FILE                                                                               \
    ROOT "/\xd0\xb4\xd0\xb0\xd0\xbd\xd0\xbd\xd1\x8b\xd0\xb5"                                       \
         ".txt"

/* The directory of these tests, with a directory and a file in it. */
lh_bool_t
make_root(lh_void)
{
    /* What a run that was cut short has left. */
    lh_os_system_fs_file_remove(UNICODE_FILE);
    lh_test_os_fs_dir_remove(NESTED);
    lh_test_os_fs_dir_remove(ROOT);
    return lh_os_system_fs_dir_create(ROOT) && lh_os_system_fs_dir_create(NESTED) &&
           lh_test_os_fs_file_write(UNICODE_FILE, "data");
}

lh_void
remove_root(lh_test_t *test)
{
    lh_test_check(test, lh_os_system_fs_file_remove(UNICODE_FILE));
    lh_test_check(test, lh_test_os_fs_dir_remove(NESTED));
    lh_test_check(test, lh_test_os_fs_dir_remove(ROOT));
}

/* The canonical form of `path`, or "-" when there is none. */
lh_test_string_t
canonical(const char *path)
{
    lh_str_t result;

    lh_str_init(&result);
    const lh_bool_t is_found = lh_os_system_fs_path_canonical(path, &result);
    const lh_test_string_t text = lh_test_string_from(is_found ? lh_str_get_data(&result) : "-");
    lh_str_deinit(&result);
    return text;
}

lh_bool_t
is_absolute(lh_test_string_t text)
{
    lh_fs_path_t path;
    lh_str_view_t view;

    lh_str_view_init_by_size(&view, text.data, text.size);
    lh_fs_path_init(&path);
    lh_fs_path_set(&path, view, lh_os_system_fs_path_style_native());
    const lh_bool_t answer = lh_fs_path_is_absolute(&path);
    lh_fs_path_deinit(&path);
    return answer;
}

lh_void
os_fs_path_resolves_existing_relative_paths_and_dot_components(lh_test_t *test)
{
    lh_test_require(test, make_root());
    const lh_test_string_t root = canonical(ROOT);
    lh_test_string_t here = canonical(".");

    lh_test_check_string_eq(test, canonical("lh_test_canonical_missing"), "-");
    lh_test_check(test, is_absolute(root));
    lh_test_check_strings_eq(test, canonical(NESTED "/../."), root);
    /* It is this directory, and not another one: the file is in it. */
    lh_test_check(test, is_absolute(here));
    lh_test_string_append(&here, "/" UNICODE_FILE);
    lh_test_check_string_eq(test, lh_test_os_fs_file_read(here.data), "data");
    remove_root(test);
}

lh_void
os_fs_path_resolves_unicode_files_and_supports_output_aliasing_input(lh_test_t *test)
{
    lh_str_t result;

    lh_test_require(test, make_root());
    lh_str_init(&result);
    lh_test_check(test, lh_os_system_fs_path_canonical(UNICODE_FILE, &result));
    const lh_test_string_t expected = lh_test_string_from(lh_str_get_data(&result));
    lh_test_check_string_eq(test, lh_test_os_fs_file_read(expected.data), "data");
    lh_test_check(test, lh_os_system_fs_path_canonical(lh_str_get_data(&result), &result));
    lh_test_check_string_eq(test, expected, lh_str_get_data(&result));
    lh_str_deinit(&result);
    remove_root(test);
}

lh_void
os_fs_path_missing_and_empty_paths_leave_the_result_unchanged(lh_test_t *test)
{
    lh_str_t result;

    lh_test_require(test, make_root());
    lh_str_init(&result);
    lh_str_append(&result, "sentinel", 8U);
    lh_test_check(test, !lh_os_system_fs_path_canonical(ROOT "/missing/child", &result));
    lh_test_check_text_eq(test, lh_str_get_data(&result), "sentinel");
    lh_test_check(test, !lh_os_system_fs_path_canonical("", &result));
    lh_test_check_text_eq(test, lh_str_get_data(&result), "sentinel");
    lh_str_deinit(&result);
    remove_root(test);
}

#if defined(_WIN32)

typedef BOOLEAN(WINAPI *create_link_fn)(LPCWSTR link, LPCWSTR target, DWORD flags);

/* ALIAS, a link to NESTED; lh_bool_false when this system or this user may not make one. */
lh_bool_t
path_make_alias(lh_void)
{
    /* Looked up as the backend under test does: Windows XP has no such function. */
    const create_link_fn create_link = (create_link_fn)(lh_void(*)(lh_void))GetProcAddress(
        GetModuleHandleW(L"kernel32.dll"), "CreateSymbolicLinkW");
    const wchar_t *link = L"lh_test_canonical\\alias";

    if (create_link == lh_null)
    {
        return lh_bool_false;
    }
    /* A directory, without the rights of an administrator; older systems do not know the latter. */
    return create_link(link, L"nested", 3UL) ||
           (GetLastError() == ERROR_INVALID_PARAMETER && create_link(link, L"nested", 1UL));
}

lh_bool_t
path_remove_alias(lh_void)
{
    return lh_test_os_fs_dir_remove(ALIAS);
}

#else

lh_bool_t
path_make_alias(lh_void)
{
    return symlink("nested", ALIAS) == 0;
}

lh_bool_t
path_remove_alias(lh_void)
{
    return unlink(ALIAS) == 0;
}

#endif

lh_void
os_fs_path_resolves_symbolic_links_to_their_targets(lh_test_t *test)
{
    lh_test_require(test, make_root());
    if (!path_make_alias())
    {
        remove_root(test);
        lh_test_skip(test, "symbolic links cannot be made here");
        return;
    }
    const lh_test_string_t target = canonical(NESTED);

    lh_test_check(test, is_absolute(target));
    lh_test_check_strings_eq(test, canonical(ALIAS), target);
    lh_test_check(test, path_remove_alias());
    remove_root(test);
}

lh_void
os_fs_path_typed_canonicalization_supports_aliasing_and_preserves_output_on_failure(lh_test_t *test)
{
    lh_fs_path_t path;
    lh_fs_path_t missing;

    lh_test_require(test, make_root());
    lh_fs_path_init(&path);
    lh_fs_path_set(&path, lh_str_view_lit(NESTED "/.."), lh_os_system_fs_path_style_native());
    lh_test_check(test, lh_os_fs_path_canonical(&path, &path));
    lh_test_check(test, lh_fs_path_is_absolute(&path));
    const lh_test_string_t before =
        lh_test_string_from(lh_str_get_data(lh_fs_path_get_text(&path)));
    lh_fs_path_init(&missing);
    lh_fs_path_set(&missing, lh_str_view_lit("lh-canonical-missing/child"), lh_fs_path_style_posix);
    lh_test_check(test, !lh_os_fs_path_canonical(&missing, &path));
    lh_test_check_string_eq(test, before, lh_str_get_data(lh_fs_path_get_text(&path)));
    lh_fs_path_deinit(&missing);
    lh_fs_path_deinit(&path);
    remove_root(test);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_fs_path, resolves_existing_relative_paths_and_dot_components),
    lh_test_entry_of(os_fs_path, resolves_unicode_files_and_supports_output_aliasing_input),
    lh_test_entry_of(os_fs_path, missing_and_empty_paths_leave_the_result_unchanged),
    lh_test_entry_of(os_fs_path, resolves_symbolic_links_to_their_targets),
    lh_test_entry_of(os_fs_path,
                     typed_canonicalization_supports_aliasing_and_preserves_output_on_failure),
};

const lh_test_list_t lh_os_fs_path_tests = lh_test_list_initializer(entries);
