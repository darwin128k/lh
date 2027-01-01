#include <lh/test/os/fs/file.h>

#include <lh/os/system/fs/file.h>

lh_bool_t
lh_test_os_fs_file_write(lh_str_cptr path, lh_str_cptr text)
{
    const lh_test_string_t content = lh_test_string_from(text);
    const lh_os_system_fs_file_handle_t file =
        lh_os_system_fs_file_open(path, lh_fs_file_mode_write);
    lh_bool_t is_whole;

    if (file == LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID)
    {
        return lh_bool_false;
    }
    is_whole = content.size == 0U ||
               lh_os_system_fs_file_write(file, (lh_ptr)content.data, content.size) ==
                   (lh_ssize_t)content.size;
    lh_os_system_fs_file_close(file);
    return is_whole;
}

lh_test_string_t
lh_test_os_fs_file_read(lh_str_cptr path)
{
    lh_test_string_t content = lh_test_string_from(lh_null);
    const lh_os_system_fs_file_handle_t file =
        lh_os_system_fs_file_open(path, lh_fs_file_mode_read);
    lh_char_t piece[64];
    lh_ssize_t got;

    if (file == LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID)
    {
        return content;
    }
    while ((got = lh_os_system_fs_file_read(file, piece, sizeof(piece))) > 0)
    {
        lh_test_string_append_bytes(&content, piece, (lh_usize_t)got);
    }
    lh_os_system_fs_file_close(file);
    return content;
}
