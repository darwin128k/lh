#include <lh/test/os/fs/path.h>

lh_void
lh_test_os_fs_path_init(lh_fs_path_t *self, lh_str_cptr text)
{
    lh_str_view_t view;

    lh_str_view_init(&view, text);
    lh_fs_path_init(self);
    lh_fs_path_set(self, view, lh_fs_path_style_posix);
}
