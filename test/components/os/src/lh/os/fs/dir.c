#include <stdio.h>

#include <lh/os/fs/dir.h>
#include <lh/os/system/fs/path.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

#if defined(_WIN32)
#    include <direct.h>
#    define lh_test_rmdir _rmdir
#else
#    include <unistd.h>
#    define lh_test_rmdir rmdir
#endif

struct path_of
{
    lh_fs_path_t path;
};

typedef struct path_of path_of_t;

lh_void
dir_path_of_init(path_of_t *self, const char *text)
{
    const path_of_t zero = {0};

    *self = zero;

    lh_str_view_t view;
    lh_fs_path_init(&self->path);
    lh_str_view_init(&view, text);
    lh_fs_path_set(&self->path, view, lh_os_system_fs_path_style_native());
}

lh_void
dir_path_of_deinit(path_of_t *self)
{
    lh_fs_path_deinit(&self->path);
}

static const char *const k_dir = "lh_test_os_fs_dir_create";
static const char *const k_file = "lh_test_os_fs_dir_create.file";

lh_void
os_fs_dir_create_makes_a_directory_and_accepts_one_already_there(lh_test_t *test)
{
    path_of_t p;

    dir_path_of_init(&p, k_dir);

    lh_test_rmdir(k_dir);
    lh_test_require(test, lh_os_fs_dir_create(&p.path));
    lh_test_check(test, lh_os_fs_dir_create(&p.path)); /* already there */

    lh_os_fs_dir_t dir;
    lh_os_fs_dir_init(&dir);
    lh_test_check(test, lh_os_fs_dir_open(&dir, &p.path));
    lh_os_fs_dir_close(&dir);
    lh_test_check_eq(test, lh_test_rmdir(k_dir), 0);
    dir_path_of_deinit(&p);
}

lh_void
os_fs_dir_create_tree_makes_every_missing_parent(lh_test_t *test)
{
    path_of_t leaf;

    dir_path_of_init(&leaf, "lh_test_os_fs_tree/a/b");

    lh_test_rmdir("lh_test_os_fs_tree/a/b");
    lh_test_rmdir("lh_test_os_fs_tree/a");
    lh_test_rmdir("lh_test_os_fs_tree");
    lh_test_require(test, lh_os_fs_dir_create_tree(&leaf.path));
    lh_test_check(test, lh_os_fs_dir_create_tree(&leaf.path)); /* already there */
    lh_test_check_eq(test, lh_test_rmdir("lh_test_os_fs_tree/a/b"), 0);
    lh_test_check_eq(test, lh_test_rmdir("lh_test_os_fs_tree/a"), 0);
    lh_test_check_eq(test, lh_test_rmdir("lh_test_os_fs_tree"), 0);
    dir_path_of_deinit(&leaf);
}

lh_void
os_fs_dir_create_fails_when_a_file_is_in_the_way(lh_test_t *test)
{
    path_of_t p;

    dir_path_of_init(&p, k_file);
    FILE *const f = fopen(k_file, "w");

    lh_test_require_ne(test, f, lh_null);
    fclose(f);
    lh_test_check(test, !lh_os_fs_dir_create(&p.path));
    remove(k_file);
    dir_path_of_deinit(&p);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_fs_dir, create_makes_a_directory_and_accepts_one_already_there),
    lh_test_entry_of(os_fs_dir, create_tree_makes_every_missing_parent),
    lh_test_entry_of(os_fs_dir, create_fails_when_a_file_is_in_the_way),
};

const lh_test_list_t lh_os_fs_dir_tests = lh_test_list_initializer(entries);
