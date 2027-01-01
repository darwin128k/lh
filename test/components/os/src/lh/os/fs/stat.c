#include <stdio.h>

#include <lh/os/fs/dir.h>
#include <lh/os/fs/stat.h>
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
stat_path_of_init(path_of_t *self, const char *text)
{
    const path_of_t zero = {0};

    *self = zero;

    lh_str_view_t view;
    lh_fs_path_init(&self->path);
    lh_str_view_init(&view, text);
    lh_fs_path_set(&self->path, view, lh_os_system_fs_path_style_native());
}

lh_void
stat_path_of_deinit(path_of_t *self)
{
    lh_fs_path_deinit(&self->path);
}

lh_void
os_fs_is_kind_tells_a_file_from_a_folder_and_from_nothing(lh_test_t *test)
{
    path_of_t dir;

    stat_path_of_init(&dir, "lh_test_os_fs_is_kind");
    path_of_t file;

    stat_path_of_init(&file, "lh_test_os_fs_is_kind.file");
    path_of_t missing;

    stat_path_of_init(&missing, "lh_test_os_fs_is_kind.missing");

    lh_test_require(test, lh_os_fs_dir_create(&dir.path));
    FILE *raw = fopen("lh_test_os_fs_is_kind.file", "wb");
    lh_test_require_ne(test, raw, lh_null);
    fclose(raw);

    lh_test_check(test, lh_os_fs_is_dir(&dir.path));
    lh_test_check(test, !lh_os_fs_is_file(&dir.path));
    lh_test_check(test, lh_os_fs_is_file(&file.path));
    lh_test_check(test, !lh_os_fs_is_dir(&file.path));
    lh_test_check(test, lh_os_fs_is_kind(&file.path, lh_fs_kind_file));
    lh_test_check(test, !lh_os_fs_is_file(&missing.path));
    lh_test_check(test, !lh_os_fs_is_dir(&missing.path));

    remove("lh_test_os_fs_is_kind.file");
    lh_test_check_eq(test, lh_test_rmdir("lh_test_os_fs_is_kind"), 0);
    stat_path_of_deinit(&dir);
    stat_path_of_deinit(&file);
    stat_path_of_deinit(&missing);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_fs_is_kind, tells_a_file_from_a_folder_and_from_nothing),
};

const lh_test_list_t lh_os_fs_stat_tests = lh_test_list_initializer(entries);
