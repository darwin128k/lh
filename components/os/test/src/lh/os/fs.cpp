/**
 * @file fs.cpp
 * @brief Tests for `lh/os/fs.h` and `lh/os/fs/backend/system.h`.
 */

#include <gtest/gtest.h>

#include <lh/core/memory.h>
#include <lh/os/fs.h>

#if LH_LIBRARY_OPTION_OS
#    include <lh/os/fs/backend/system.h>
#endif

#include <string>
#include <unordered_map>

namespace
{

struct mem_file_handle
{
    std::string *storage;
    lh_usize_t cursor;
};

struct mem_fs_ctx
{
    std::unordered_map<std::string, std::string> files;
};

lh_ptr
mem_open(lh_ptr context, const lh_char_t *path, lh_fs_file_mode_t mode)
{
    mem_fs_ctx *ctx = lh_ptr_rcast(mem_fs_ctx, context);
    std::string key(path);

    if (mode == lh_fs_file_mode_read && ctx->files.find(key) == ctx->files.end())
    {
        return lh_null;
    }
    if (mode == lh_fs_file_mode_write)
    {
        ctx->files[key].clear();
    }
    mem_file_handle *h = new mem_file_handle();
    h->storage = &ctx->files[key];
    h->cursor = 0U;
    return h;
}

lh_void
mem_close(lh_ptr context, lh_ptr handle)
{
    (void)context;
    delete static_cast<mem_file_handle *>(handle);
}

lh_ssize_t
mem_read(lh_ptr context, lh_ptr handle, lh_ptr buf, lh_usize_t size)
{
    (void)context;
    mem_file_handle *h = static_cast<mem_file_handle *>(handle);
    if (h->cursor >= h->storage->size())
    {
        return 0;
    }
    const lh_usize_t avail = h->storage->size() - h->cursor;
    const lh_usize_t take = avail < size ? avail : size;
    lh_memory_copy(buf, size, h->storage->data() + h->cursor, take);
    h->cursor += take;
    return lh_cast_static(lh_ssize_t, take);
}

lh_ssize_t
mem_write(lh_ptr context, lh_ptr handle, const lh_void *buf, lh_usize_t size)
{
    (void)context;
    mem_file_handle *h = static_cast<mem_file_handle *>(handle);
    h->storage->append(static_cast<const char *>(buf), size);
    return lh_cast_static(lh_ssize_t, size);
}

lh_bool_t
mem_remove(lh_ptr context, const lh_char_t *path)
{
    mem_fs_ctx *ctx = lh_ptr_rcast(mem_fs_ctx, context);
    return ctx->files.erase(path) > 0U ? lh_bool_true : lh_bool_false;
}

} // namespace

TEST(os_fs, empty_fs_without_backend_fails_safely)
{
    lh_os_fs_t fs;
    char buf[16];

    lh_os_fs_init(lh_addr_of(fs), lh_null, lh_null);
    EXPECT_EQ(lh_os_fs_open(lh_addr_of(fs), "doc.md", lh_fs_file_mode_read), lh_null);
    EXPECT_EQ(lh_os_fs_read(lh_addr_of(fs), buf, buf, sizeof(buf)), -1);
    EXPECT_EQ(lh_os_fs_write(lh_addr_of(fs), buf, "hi", 2U), -1);
    EXPECT_EQ(lh_os_fs_remove(lh_addr_of(fs), "doc.md"), lh_bool_false);
}

TEST(os_fs, custom_backend_roundtrips_write_read_and_remove)
{
    mem_fs_ctx ctx;
    lh_os_fs_backend_t backend;
    lh_os_fs_t fs;

    lh_os_fs_backend_init(lh_addr_of(backend));
    lh_os_fs_backend_set_open(lh_addr_of(backend), mem_open);
    lh_os_fs_backend_set_close(lh_addr_of(backend), mem_close);
    lh_os_fs_backend_set_read(lh_addr_of(backend), mem_read);
    lh_os_fs_backend_set_write(lh_addr_of(backend), mem_write);
    lh_os_fs_backend_set_remove(lh_addr_of(backend), mem_remove);
    lh_os_fs_init(lh_addr_of(fs), lh_addr_of(backend), lh_addr_of(ctx));

    lh_ptr wh = lh_os_fs_open(lh_addr_of(fs), "/mem/note.md", lh_fs_file_mode_write);
    ASSERT_NE(wh, lh_null);
    EXPECT_EQ(lh_os_fs_write(lh_addr_of(fs), wh, "hello", 5U), 5);
    lh_os_fs_close(lh_addr_of(fs), wh);

    lh_ptr rh = lh_os_fs_open(lh_addr_of(fs), "/mem/note.md", lh_fs_file_mode_read);
    ASSERT_NE(rh, lh_null);
    char out[16] = {};
    EXPECT_EQ(lh_os_fs_read(lh_addr_of(fs), rh, out, sizeof(out) - 1U), 5);
    EXPECT_STREQ(out, "hello");
    lh_os_fs_close(lh_addr_of(fs), rh);

    EXPECT_EQ(lh_os_fs_remove(lh_addr_of(fs), "/mem/note.md"), lh_bool_true);
    EXPECT_EQ(lh_os_fs_open(lh_addr_of(fs), "/mem/note.md", lh_fs_file_mode_read), lh_null);
}

#if LH_LIBRARY_OPTION_OS
TEST(os_fs, system_backend_init_populates_all_slots)
{
    lh_os_fs_backend_t backend;

    lh_os_fs_backend_system_init(lh_addr_of(backend));
    EXPECT_NE(lh_os_fs_backend_get_open(lh_addr_of(backend)), lh_null);
    EXPECT_NE(lh_os_fs_backend_get_close(lh_addr_of(backend)), lh_null);
    EXPECT_NE(lh_os_fs_backend_get_read(lh_addr_of(backend)), lh_null);
    EXPECT_NE(lh_os_fs_backend_get_write(lh_addr_of(backend)), lh_null);
    EXPECT_NE(lh_os_fs_backend_get_remove(lh_addr_of(backend)), lh_null);
}
#endif
