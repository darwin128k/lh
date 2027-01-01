#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <lh/os.h>
#include <lh/os/error/code.h>
#include <lh/os/system.h>
#include <lh/os/system/fs/file.h>
#include <lh/test/buffer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

#if defined(_WIN32)

#    include <direct.h>

/* Handle-relative lookup on Windows: NtCreateFile relative to each directory. */
lh_void
os_fs_file_at_opens_a_file_below_the_root_and_refuses_escapes(lh_test_t *test)
{
    lh_fs_size_t size = 123U;

    _mkdir("lh-test-file-at");
    _mkdir("lh-test-file-at/a");
    FILE *file = fopen("lh-test-file-at/a/b.txt", "wb");
    lh_test_require_ne(test, file, lh_null);
    fputs("hello", file);
    fclose(file);

    const lh_os_system_fs_file_handle_t root = lh_os_system_fs_file_open_root("lh-test-file-at");
    lh_test_require_ne(test, root, LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    const lh_os_system_fs_file_handle_t found =
        lh_os_system_fs_file_open_read_at(root, "a/b.txt", &size);
    lh_test_require_ne(test, found, LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_test_check_eq(test, size, 5U);
    lh_os_system_fs_file_close(found);

    size = 123U;
    lh_test_check_eq(test,
                     lh_os_system_fs_file_open_read_at(root, "../lh-test-file-at/a/b.txt", &size),
                     LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_test_check_eq(test, lh_os_system_fs_file_open_read_at(root, "a\\b.txt", &size),
                     LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_test_check_eq(test, lh_os_system_fs_file_open_read_at(root, "a/missing.txt", &size),
                     LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    /* A directory is not the file at the end. */
    lh_test_check_eq(test, lh_os_system_fs_file_open_read_at(root, "a", &size),
                     LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_test_check_eq(test, size, 123U);
    lh_test_check_eq(
        test,
        lh_os_system_fs_file_open_read_at(LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID, "a/b.txt", &size),
        LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_os_system_fs_file_close(root);
    remove("lh-test-file-at/a/b.txt");
    _rmdir("lh-test-file-at/a");
    _rmdir("lh-test-file-at");
}

#else

#    include <fcntl.h>
#    include <sys/stat.h>
#    include <unistd.h>

struct os_fs_file_at
{
    lh_char_t directory[64];
    int root;
};

typedef struct os_fs_file_at os_fs_file_at_t;

lh_test_string_t
os_fs_file_at_path(const os_fs_file_at_t *self, const lh_char_t *name)
{
    lh_test_string_t joined = {0};

    lh_test_string_append(&joined, self->directory);
    lh_test_string_append(&joined, "/");
    lh_test_string_append(&joined, name);
    return joined;
}

lh_void
os_fs_file_at_init(lh_test_t *test, os_fs_file_at_t *self)
{
    const os_fs_file_at_t start = {"/tmp/lh-file-at-XXXXXX", -1};

    *self = start;
    lh_test_require_ne(test, mkdtemp(self->directory), lh_null);
    self->root = open(self->directory, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    lh_test_require_ge(test, self->root, 0);
    lh_test_require_eq(test, mkdir(os_fs_file_at_path(self, "nested").data, 0700), 0);
    FILE *file = fopen(os_fs_file_at_path(self, "nested/data").data, "wb");
    lh_test_require_ne(test, file, lh_null);
    lh_test_check_eq(test, fwrite("hello", 1, 5, file), 5U);
    lh_test_require_eq(test, fclose(file), 0);
    lh_test_require_eq(test, symlink("nested/data", os_fs_file_at_path(self, "link").data), 0);
    lh_test_require_eq(test, symlink("nested", os_fs_file_at_path(self, "alias").data), 0);
    lh_test_require_eq(test, symlink("/tmp", os_fs_file_at_path(self, "outside").data), 0);
    lh_test_require_eq(test, mkfifo(os_fs_file_at_path(self, "fifo").data, 0600), 0);
    lh_test_require_eq(test,
                       link(os_fs_file_at_path(self, "nested/data").data,
                            os_fs_file_at_path(self, ".hidden").data),
                       0);
}

lh_void
os_fs_file_at_deinit(os_fs_file_at_t *self)
{
    if (self->root >= 0)
    {
        close(self->root);
    }
    const lh_char_t *names[] = {"nested/data", "link", "alias", "outside", "fifo", ".hidden"};

    for (lh_usize_t i_name = 0; i_name < sizeof(names) / sizeof(names[0]); ++i_name)
    {
        const lh_char_t *name = names[i_name];

        unlink(os_fs_file_at_path(self, name).data);
    }
    rmdir(os_fs_file_at_path(self, "nested").data);
    rmdir(self->directory);
}

lh_void
os_fs_file_at_opens_regular_file_and_borrows_root(lh_test_t *test)
{
    os_fs_file_at_t self;

    os_fs_file_at_init(test, &self);
    lh_fs_size_t size = 99U;
    const lh_os_system_fs_file_handle_t file =
        lh_os_system_fs_file_open_read_at(self.root, "nested/data", &size);
    lh_test_require_ne(test, file, LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_test_check_eq(test, size, 5U);
    lh_char_t data[6] = {0};
    lh_test_check_eq(test, lh_os_system_fs_file_read(file, data, 5U), 5);
    lh_test_check_text_eq(test, data, "hello");
    lh_test_check_ne(test, fcntl(lh_cast_static(int, file), F_GETFD) & FD_CLOEXEC, 0);
    lh_os_system_fs_file_close(file);
    lh_test_check_ge(test, fcntl(self.root, F_GETFD), 0);

    /* Hidden names are caller policy, not traversal. */
    const lh_os_system_fs_file_handle_t hidden =
        lh_os_system_fs_file_open_read_at(self.root, ".hidden", &size);
    lh_test_require_ne(test, hidden, LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_os_system_fs_file_close(hidden);
    os_fs_file_at_deinit(&self);
}

lh_void
os_fs_file_at_rejects_traversal_links_and_special_files_without_changing_size(lh_test_t *test)
{
    os_fs_file_at_t self;

    os_fs_file_at_init(test, &self);
    const lh_char_t *paths[] = {"",
                                "/nested/data",
                                "../data",
                                "nested/../nested/data",
                                "nested/./data",
                                "nested//data",
                                "nested/data/",
                                "nested/",
                                "nested",
                                "link",
                                "alias/data",
                                "outside/anything",
                                "fifo",
                                "missing",
                                "nested/missing",
                                "nested/data/child",
                                "nested\\data",
                                "C:data"};
    for (lh_usize_t i = 0; i < sizeof(paths) / sizeof(paths[0]); ++i)
    {
        lh_fs_size_t size = 99U;
        lh_test_at(test, paths[i]);
        lh_test_check_eq(test, lh_os_system_fs_file_open_read_at(self.root, paths[i], &size),
                         LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
        lh_test_check_eq(test, size, 99U);
        lh_test_check_ge(test, fcntl(self.root, F_GETFD), 0);
    }
    lh_fs_size_t size = 99U;
    lh_test_check_eq(test, lh_os_system_fs_file_open_read_at(-1, "nested/data", &size),
                     LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_test_check_eq(test, size, 99U);
    lh_test_check_eq(test, lh_os_get_last_error_code(), lh_os_error_code_invalid_argument);
    lh_test_check_eq(test, lh_os_system_fs_file_open_read_at(AT_FDCWD, "nested/data", &size),
                     LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_char_t long_name[4097];
    memset(long_name, 'a', sizeof(long_name) - 1U);
    long_name[sizeof(long_name) - 1U] = '\0';
    lh_test_check_eq(test, lh_os_system_fs_file_open_read_at(self.root, long_name, &size),
                     LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_test_check_eq(test, size, 99U);
    os_fs_file_at_deinit(&self);
}

lh_void
os_fs_file_at_follows_the_open_root_after_its_path_is_renamed(lh_test_t *test)
{
    os_fs_file_at_t self;

    os_fs_file_at_init(test, &self);
    lh_test_string_t moved = {0};

    lh_test_string_append(&moved, self.directory);
    lh_test_string_append(&moved, "-moved");
    lh_test_require_eq(test, rename(self.directory, moved.data), 0);
    lh_fs_size_t size = 0;
    const lh_os_system_fs_file_handle_t file =
        lh_os_system_fs_file_open_read_at(self.root, "nested/data", &size);
    lh_test_check_ne(test, file, LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
    lh_test_check_eq(test, size, 5U);
    if (file != LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID)
    {
        lh_os_system_fs_file_close(file);
    }
    lh_test_check_eq(test, rename(moved.data, self.directory), 0);
    os_fs_file_at_deinit(&self);
}
#endif

#include <lh/os/fs/file.h>

lh_void
os_fs_file_opens_a_file_relative_to_a_borrowed_root(lh_test_t *test)
{
    const char *name = "lh-test-open-read-at.txt";
    FILE *created = fopen(name, "wb");
    lh_test_require_ne(test, created, lh_null);
    lh_test_require_eq(test, fwrite("hello", 1U, 5U, created), 5U);
    lh_test_require_eq(test, fclose(created), 0);

    lh_fs_path_t path;
    lh_fs_path_init(&path);
    lh_str_view_t text;
    lh_str_view_init(&text, ".");
    lh_fs_path_set(&path, text, lh_fs_path_style_posix);
    lh_os_fs_file_t root;
    lh_os_fs_file_init(&root);
    lh_test_require(test, lh_os_fs_file_try_open_root(&root, &path));
    lh_os_fs_file_open_root(&root, &path);
    lh_test_require(test, lh_os_fs_file_is_valid(&root));
    lh_os_fs_file_open_root_cstr(&root, ".");
    lh_test_require(test, lh_os_fs_file_is_valid(&root));
    lh_test_check_eq(test, lh_os_fs_file_get_mode(&root), lh_fs_file_mode_read);

    lh_str_view_init(&text, name);
    lh_fs_path_set(&path, text, lh_fs_path_style_posix);
    lh_os_fs_file_t file;
    lh_os_fs_file_init(&file);
    lh_fs_size_t size = 0U;
    lh_test_require(test, lh_os_fs_file_try_open_read_at(&file, &root, &path, &size));
    lh_test_check_eq(test, size, 5U);
    lh_os_fs_file_open_read_at(&file, &root, &path, &size);
    lh_test_check_eq(test, size, 5U);
    lh_test_check_eq(test, lh_os_fs_file_get_mode(&file), lh_fs_file_mode_read);
    char data[5];
    lh_test_require_eq(test, lh_os_fs_file_read(&file, data, sizeof(data)), 5);
    lh_test_check_chars_eq(test, data, sizeof(data), "hello");
    lh_test_check(test, lh_os_fs_file_is_valid(&root));

    lh_str_view_init(&text, "../lh-test-open-read-at.txt");
    lh_fs_path_set(&path, text, lh_fs_path_style_posix);
    size = 99U;
    lh_test_check(test, !lh_os_fs_file_try_open_read_at(&file, &root, &path, &size));
    lh_test_check_eq(test, size, 99U);
    lh_test_check(test, !lh_os_fs_file_is_valid(&file));
    lh_test_check_eq(test, lh_os_fs_file_get_mode(&file), lh_fs_file_mode_none);
    lh_test_check_death(test, lh_os_fs_file_open_read_at(&file, &root, &path, &size));

    lh_str_view_init(&text, "lh-test-missing-root/child");
    lh_fs_path_set(&path, text, lh_fs_path_style_posix);
    lh_test_check(test, !lh_os_fs_file_try_open_root(&root, &path));
    lh_test_check(test, !lh_os_fs_file_is_valid(&root));
    lh_test_check_death(test, lh_os_fs_file_open_root(&root, &path));
    lh_test_check(test, !lh_os_fs_file_try_open_root_cstr(&root, "lh-test-missing-root/child"));
    lh_test_check_death(test, lh_os_fs_file_open_root_cstr(&root, "lh-test-missing-root/child"));

    lh_os_fs_file_deinit(&file);
    lh_os_fs_file_deinit(&root);
    lh_fs_path_deinit(&path);
    lh_test_check_eq(test, remove(name), 0);
}

/* Appends from two opens land one after the other; the file then goes. */
lh_void
os_fs_file_append_adds_at_the_end_and_remove_deletes(lh_test_t *test)
{
    const lh_char_t *name = "lh-test-append.log";
    lh_char_t text[8] = {0};

    lh_os_fs_file_t file;
    lh_os_fs_file_init(&file);
    lh_test_require(test, lh_os_fs_file_open_cstr(&file, name, lh_fs_file_mode_write));
    lh_os_fs_file_close(&file);
    lh_test_require(test, lh_os_fs_file_open_cstr(&file, name, lh_fs_file_mode_append));
    lh_test_require(test, lh_os_fs_file_write_all(&file, "ab", 2U));
    lh_os_fs_file_close(&file);
    lh_test_require(test, lh_os_fs_file_open_cstr(&file, name, lh_fs_file_mode_append));
    lh_test_require(test, lh_os_fs_file_write_all(&file, "cd", 2U));
    lh_os_fs_file_close(&file);
    lh_test_require(test, lh_os_fs_file_open_cstr(&file, name, lh_fs_file_mode_read));
    lh_test_check_eq(test, lh_os_fs_file_read(&file, text, sizeof(text)), 4);
    lh_os_fs_file_close(&file);
    lh_os_fs_file_deinit(&file);
    lh_test_check_text_eq(test, text, "abcd");

    lh_fs_path_t path;
    lh_fs_path_init(&path);
    lh_str_view_t view;
    lh_str_view_init(&view, name);
    lh_fs_path_set(&path, view, lh_fs_path_style_posix);
    lh_test_check(test, lh_os_fs_file_remove(&path));
    lh_test_check(test, !lh_os_fs_file_remove(&path));
    lh_fs_path_deinit(&path);
}

lh_void
os_fs_file_read_all_by_path_appends_the_whole_file(lh_test_t *test)
{
    const char *const name = "lh-test-read-all.txt";
    lh_test_buffer_t body;
    lh_test_buffer_init(&body, LH_OS_FS_FILE_READ_CHUNK + 7U, 'x');
    body.data[LH_OS_FS_FILE_READ_CHUNK] = 'y';
    FILE *raw = fopen(name, "wb");
    lh_test_require_ne(test, raw, lh_null);
    fwrite(body.data, 1U, body.size, raw);
    fclose(raw);

    lh_fs_path_t path;
    lh_fs_path_init(&path);
    lh_str_view_t view;
    lh_str_view_init(&view, name);
    lh_fs_path_set(&path, view, lh_fs_path_style_posix);

    lh_str_t text;
    lh_str_init(&text);
    lh_str_append(&text, "<", 1U);
    lh_test_require(test, lh_os_fs_file_read_all_by_path(&path, &text));
    lh_test_require_eq(test, lh_str_get_size(&text), body.size + 1U);
    lh_test_check(test, memcmp(lh_str_get_data(&text) + 1, body.data, body.size) == 0);
    lh_test_buffer_deinit(&body);
    lh_str_deinit(&text);

    lh_test_check(test, lh_os_fs_file_remove(&path));
    lh_str_init(&text);
    lh_test_check(test, !lh_os_fs_file_read_all_by_path(&path, &text));
    lh_test_check_eq(test, lh_str_get_size(&text), 0U);
    lh_str_deinit(&text);
    lh_fs_path_deinit(&path);
}

static const lh_test_entry_t entries[] = {
#if defined(_WIN32)
    lh_test_entry_of(os_fs_file_at, opens_a_file_below_the_root_and_refuses_escapes),
#endif /* defined(_WIN32) */
#if !defined(_WIN32)
    lh_test_entry_of(os_fs_file_at, opens_regular_file_and_borrows_root),
    lh_test_entry_of(os_fs_file_at,
                     rejects_traversal_links_and_special_files_without_changing_size),
    lh_test_entry_of(os_fs_file_at, follows_the_open_root_after_its_path_is_renamed),
#endif /* !defined(_WIN32) */
    lh_test_entry_of(os_fs_file, opens_a_file_relative_to_a_borrowed_root),
    lh_test_entry_of(os_fs_file, append_adds_at_the_end_and_remove_deletes),
    lh_test_entry_of(os_fs_file, read_all_by_path_appends_the_whole_file),
};

const lh_test_list_t lh_os_fs_file_tests = lh_test_list_initializer(entries);
