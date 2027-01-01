#include <lh/test/os/fs/dir.h>

#if defined(_WIN32)
#    include <direct.h>
#else
#    include <unistd.h>
#endif

lh_bool_t
lh_test_os_fs_dir_remove(lh_str_cptr path)
{
#if defined(_WIN32)
    return _rmdir(path) == 0;
#else
    return rmdir(path) == 0;
#endif
}
