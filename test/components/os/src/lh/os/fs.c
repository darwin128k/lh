/**
 * @file fs.c
 * @brief Tests for `lh/os/fs.h` and `lh/os/fs/backend/system.h`.
 */

#include <lh/core/memory.h>
#include <lh/os/fs.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

#if LH_LIBRARY_OPTION_OS
#    include <lh/os/fs/backend/system.h>
#endif

/* A file system of one file, which is also the handle of it. */
struct memory_fs
{
    lh_bool_t exists;
    lh_test_string_t path;
    lh_test_string_t content;
    lh_usize_t cursor;
};

lh_bool_t
memory_fs_has(const struct memory_fs *self, const lh_char_t *path)
{
    const lh_test_string_t wanted = lh_test_string_from(path);

    return self->exists && lh_test_string_is_equal(&self->path, &wanted);
}

lh_ptr
memory_fs_open(lh_ptr context, const lh_char_t *path, lh_fs_file_mode_t mode)
{
    struct memory_fs *self = context;

    if (mode == lh_fs_file_mode_read && !memory_fs_has(self, path))
    {
        return lh_null;
    }
    if (mode == lh_fs_file_mode_write)
    {
        self->path = lh_test_string_from(path);
        lh_test_string_clear(&self->content);
        self->exists = lh_bool_true;
    }
    self->cursor = 0U;
    return self;
}

lh_void
memory_fs_close(lh_ptr context, lh_ptr handle)
{
    (lh_void) context;
    (lh_void) handle;
}

lh_ssize_t
memory_fs_read(lh_ptr context, lh_ptr handle, lh_ptr buf, lh_usize_t size)
{
    struct memory_fs *self = handle;
    const lh_usize_t left = self->content.size - self->cursor;
    const lh_usize_t taken = left < size ? left : size;

    (lh_void) context;
    lh_memory_copy(buf, size, self->content.data + self->cursor, taken);
    self->cursor += taken;
    return (lh_ssize_t)taken;
}

lh_ssize_t
memory_fs_write(lh_ptr context, lh_ptr handle, const lh_void *buf, lh_usize_t size)
{
    struct memory_fs *self = handle;

    (lh_void) context;
    lh_test_string_append_bytes(&self->content, buf, size);
    return (lh_ssize_t)size;
}

lh_bool_t
memory_fs_remove(lh_ptr context, const lh_char_t *path)
{
    struct memory_fs *self = context;
    const lh_bool_t existed = memory_fs_has(self, path);

    if (existed)
    {
        self->exists = lh_bool_false;
    }
    return existed;
}

lh_void
os_fs_empty_fs_without_backend_fails_safely(lh_test_t *test)
{
    lh_os_fs_t fs;
    char buf[16];

    lh_os_fs_init(lh_addr_of(fs), lh_null, lh_null);
    lh_test_check_eq(test, lh_os_fs_open(lh_addr_of(fs), "doc.md", lh_fs_file_mode_read), lh_null);
    lh_test_check_eq(test, lh_os_fs_read(lh_addr_of(fs), buf, buf, sizeof(buf)), -1);
    lh_test_check_eq(test, lh_os_fs_write(lh_addr_of(fs), buf, "hi", 2U), -1);
    lh_test_check_eq(test, lh_os_fs_remove(lh_addr_of(fs), "doc.md"), lh_bool_false);
}

lh_void
os_fs_custom_backend_roundtrips_write_read_and_remove(lh_test_t *test)
{
    struct memory_fs ctx = {0};
    lh_os_fs_backend_t backend;
    lh_os_fs_t fs;

    lh_os_fs_backend_init(lh_addr_of(backend));
    lh_os_fs_backend_set_open(lh_addr_of(backend), memory_fs_open);
    lh_os_fs_backend_set_close(lh_addr_of(backend), memory_fs_close);
    lh_os_fs_backend_set_read(lh_addr_of(backend), memory_fs_read);
    lh_os_fs_backend_set_write(lh_addr_of(backend), memory_fs_write);
    lh_os_fs_backend_set_remove(lh_addr_of(backend), memory_fs_remove);
    lh_os_fs_init(lh_addr_of(fs), lh_addr_of(backend), lh_addr_of(ctx));

    lh_ptr wh = lh_os_fs_open(lh_addr_of(fs), "/mem/note.md", lh_fs_file_mode_write);
    lh_test_require_ne(test, wh, lh_null);
    lh_test_check_eq(test, lh_os_fs_write(lh_addr_of(fs), wh, "hello", 5U), 5);
    lh_os_fs_close(lh_addr_of(fs), wh);

    lh_ptr rh = lh_os_fs_open(lh_addr_of(fs), "/mem/note.md", lh_fs_file_mode_read);
    lh_test_require_ne(test, rh, lh_null);
    char out[16] = {0};
    lh_test_check_eq(test, lh_os_fs_read(lh_addr_of(fs), rh, out, sizeof(out) - 1U), 5);
    lh_test_check_text_eq(test, out, "hello");
    lh_os_fs_close(lh_addr_of(fs), rh);

    lh_test_check_eq(test, lh_os_fs_remove(lh_addr_of(fs), "/mem/note.md"), lh_bool_true);
    lh_test_check_eq(test, lh_os_fs_open(lh_addr_of(fs), "/mem/note.md", lh_fs_file_mode_read),
                     lh_null);
}

#if LH_LIBRARY_OPTION_OS
lh_void
os_fs_system_backend_init_populates_all_slots(lh_test_t *test)
{
    lh_os_fs_backend_t backend;

    lh_os_fs_backend_system_init(lh_addr_of(backend));
    lh_test_check(test, lh_os_fs_backend_get_open(lh_addr_of(backend)) != lh_null);
    lh_test_check(test, lh_os_fs_backend_get_close(lh_addr_of(backend)) != lh_null);
    lh_test_check(test, lh_os_fs_backend_get_read(lh_addr_of(backend)) != lh_null);
    lh_test_check(test, lh_os_fs_backend_get_write(lh_addr_of(backend)) != lh_null);
    lh_test_check(test, lh_os_fs_backend_get_remove(lh_addr_of(backend)) != lh_null);
}
#endif

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_fs, empty_fs_without_backend_fails_safely),
    lh_test_entry_of(os_fs, custom_backend_roundtrips_write_read_and_remove),
#if LH_LIBRARY_OPTION_OS
    lh_test_entry_of(os_fs, system_backend_init_populates_all_slots),
#endif /* LH_LIBRARY_OPTION_OS */
};

const lh_test_list_t lh_os_fs_tests = lh_test_list_initializer(entries);
