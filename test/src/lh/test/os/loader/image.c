#include <lh/test/os/loader/image.h>

#include <lh/os/system/shared.h>

lh_test_string_t
lh_test_os_loader_image_get_name(lh_str_cptr stem)
{
    lh_test_string_t name = lh_test_string_from(stem);
    lh_str_view_t ext;

    lh_os_system_shared_get_ext(&ext);
    lh_test_string_append_string(&name, lh_test_string_from_view(ext));
    return name;
}
