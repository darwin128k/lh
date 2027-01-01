#include <stdio.h>

#include <lh/os/fs/dir.h>
#include <lh/os/loader/image.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/fs/dir.h>
#include <lh/test/os/fs/file.h>
#include <lh/test/os/fs/path.h>
#include <lh/test/os/loader/image.h>
#include <lh/test/string.h>

#define ROOT "lh_test_loader_image"

/* `stem` with the extension in capital letters. */
lh_test_string_t
image_name_in_capitals(const char *stem)
{
    lh_test_string_t name = lh_test_string_from(stem);
    lh_test_string_t ext = lh_test_os_loader_image_get_name("");

    for (lh_usize_t i = 0; i < ext.size; ++i)
    {
        const lh_char_t c = ext.data[i];

        lh_test_string_append_char(&name, c >= 'a' && c <= 'z' ? (lh_char_t)(c - 'a' + 'A') : c);
    }
    return name;
}

lh_bool_t
has_ext(lh_test_string_t text)
{
    lh_fs_path_t path;

    lh_test_os_fs_path_init(&path, text.data);
    const lh_bool_t answer = lh_os_loader_image_has_ext(&path);
    lh_fs_path_deinit(&path);
    return answer;
}

lh_void
os_loader_image_has_ext_looks_at_the_last_segment_in_any_case(lh_test_t *test)
{
    lh_test_string_t folder = lh_test_os_loader_image_get_name("a");

    lh_test_string_append(&folder, "/b");
    lh_test_check(test, has_ext(lh_test_os_loader_image_get_name("mods/a")));
    lh_test_check(test, has_ext(image_name_in_capitals("A")));
    lh_test_check(test, !has_ext(lh_test_string_from("mods/a.txt")));
    lh_test_check(test, !has_ext(folder));
    lh_test_check(test, !has_ext(lh_test_string_from("")));
}

lh_bool_t
is_authum(lh_test_string_t text)
{
    const lh_str_view_t stem = lh_str_view_lit("authum");
    lh_fs_path_t path;

    lh_test_os_fs_path_init(&path, text.data);
    const lh_bool_t answer = lh_os_loader_image_is_named(&path, &stem);
    lh_fs_path_deinit(&path);
    return answer;
}

lh_void
os_loader_image_is_named_wants_the_stem_and_the_suffix_exactly(lh_test_t *test)
{
    lh_test_check(test, is_authum(lh_test_os_loader_image_get_name("x/authum")));
    lh_test_check(test, is_authum(lh_test_os_loader_image_get_name("AUTHUM")));
    lh_test_check(test, !is_authum(lh_test_os_loader_image_get_name("authumx")));
    lh_test_check(test, !is_authum(lh_test_os_loader_image_get_name("xauthum")));
    lh_test_check(test, !is_authum(lh_test_string_from("authum")));
    lh_test_check(test, !is_authum(lh_test_string_from("")));
}

/* `name`, looked for in the folder `base` or in none, is the image `want`. */
lh_void
check_resolved(lh_test_t *test, const char *base, lh_test_string_t name, const char *want)
{
    const lh_test_string_t image = lh_test_os_loader_image_get_name(want);
    lh_fs_path_t folder;
    lh_fs_path_t path;
    lh_fs_path_t expected;
    lh_fs_path_t out;

    lh_test_os_fs_path_init(&folder, base != lh_null ? base : "");
    lh_test_os_fs_path_init(&path, name.data);
    lh_test_os_fs_path_init(&expected, image.data);
    lh_fs_path_init(&out);
    lh_test_check(test,
                  lh_os_loader_image_try_resolve(base != lh_null ? &folder : lh_null, &path, &out));
    lh_test_check(test, lh_fs_path_equals(&out, &expected, lh_bool_false));
    lh_fs_path_deinit(&out);
    lh_fs_path_deinit(&expected);
    lh_fs_path_deinit(&path);
    lh_fs_path_deinit(&folder);
}

lh_void
os_loader_image_try_resolve_takes_a_file_as_it_is_and_a_folder_by_its_name(lh_test_t *test)
{
    const lh_test_string_t plain = lh_test_os_loader_image_get_name(ROOT "/plain");
    lh_fs_path_t root;
    lh_fs_path_t none;
    lh_fs_path_t out;

    lh_test_os_fs_path_init(&root, ROOT);
    lh_test_os_fs_path_init(&none, "");
    lh_fs_path_init(&out);
    lh_test_require(test, lh_os_fs_dir_create(&root));
    lh_test_require(test, lh_test_os_fs_file_write(plain.data, ""));

    check_resolved(test, ROOT, lh_test_os_loader_image_get_name("plain"), ROOT "/plain");
    check_resolved(test, ROOT, lh_test_string_from("mod"), ROOT "/mod/mod");
    check_resolved(test, lh_null, lh_test_string_from("a/b"), "a/b/b");
    lh_test_check(test, !lh_os_loader_image_try_resolve(&root, &none, &out));

    remove(plain.data);
    lh_test_check(test, lh_test_os_fs_dir_remove(ROOT));
    lh_fs_path_deinit(&out);
    lh_fs_path_deinit(&none);
    lh_fs_path_deinit(&root);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_loader_image, has_ext_looks_at_the_last_segment_in_any_case),
    lh_test_entry_of(os_loader_image, is_named_wants_the_stem_and_the_suffix_exactly),
    lh_test_entry_of(os_loader_image, try_resolve_takes_a_file_as_it_is_and_a_folder_by_its_name),
};

const lh_test_list_t lh_os_loader_image_tests = lh_test_list_initializer(entries);
