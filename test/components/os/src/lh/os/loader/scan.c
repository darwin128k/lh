#include <stdio.h>
#include <string.h>

#include <lh/core/util/array/ptr.h>
#include <lh/os/fs/dir.h>
#include <lh/os/loader/scan.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/fs/dir.h>
#include <lh/test/os/fs/file.h>
#include <lh/test/os/fs/path.h>
#include <lh/test/os/loader/image.h>
#include <lh/test/string.h>

#define ROOT "lh_test_loader_scan"

/* What a scan handed over. */
struct found
{
    lh_test_string_t images[4];
    lh_usize_t count;
};

lh_void
scan_collect(lh_ptr user, const lh_fs_path_t *image)
{
    struct found *found = user;
    lh_str_t text;

    found->images[found->count++ % lh_array_ptr_get_size(found->images)] =
        lh_test_string_from(lh_fs_path_to_cstr(image, lh_fs_path_style_posix, &text));
    lh_str_deinit(&text);
}

lh_bool_t
scan(const char *root, struct found *found)
{
    lh_fs_path_t path;

    *found = (struct found){0};
    lh_test_os_fs_path_init(&path, root);
    const lh_bool_t is_read = lh_os_loader_scan(&path, scan_collect, found);
    lh_fs_path_deinit(&path);
    return is_read;
}

lh_bool_t
create_dir(const char *name)
{
    lh_fs_path_t path;

    lh_test_os_fs_path_init(&path, name);
    const lh_bool_t is_made = lh_os_fs_dir_create(&path);
    lh_fs_path_deinit(&path);
    return is_made;
}

lh_void
os_loader_scan_hands_every_module_folder_image_and_every_file(lh_test_t *test)
{
    const lh_test_string_t in_folder = lh_test_os_loader_image_get_name(ROOT "/a/a");
    const lh_test_string_t file = lh_test_os_loader_image_get_name(ROOT "/c");
    struct found found;

    lh_test_require(test, create_dir(ROOT));
    lh_test_require(test, create_dir(ROOT "/a"));
    lh_test_require(test, create_dir(ROOT "/empty"));
    lh_test_require(test, lh_test_os_fs_file_write(in_folder.data, ""));
    lh_test_require(test, lh_test_os_fs_file_write(file.data, ""));

    lh_test_check(test, scan(ROOT, &found));
    lh_test_check_eq(test, found.count, 2U);
    /* The system lists a folder in an order of its own. */
    const lh_usize_t first = strcmp(found.images[0].data, found.images[1].data) < 0 ? 0U : 1U;
    lh_test_check_strings_eq(test, found.images[first], in_folder);
    lh_test_check_strings_eq(test, found.images[1U - first], file);

    remove(in_folder.data);
    remove(file.data);
    lh_test_check(test, lh_test_os_fs_dir_remove(ROOT "/a"));
    lh_test_check(test, lh_test_os_fs_dir_remove(ROOT "/empty"));
    lh_test_check(test, lh_test_os_fs_dir_remove(ROOT));
}

lh_void
os_loader_scan_a_missing_folder_holds_nothing_and_an_empty_path_fails(lh_test_t *test)
{
    struct found found;

    lh_test_check(test, scan(ROOT ".missing", &found));
    lh_test_check_eq(test, found.count, 0U);
    lh_test_check(test, !scan("", &found));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_loader_scan, hands_every_module_folder_image_and_every_file),
    lh_test_entry_of(os_loader_scan, a_missing_folder_holds_nothing_and_an_empty_path_fails),
};

const lh_test_list_t lh_os_loader_scan_tests = lh_test_list_initializer(entries);
