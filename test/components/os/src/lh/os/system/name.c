#include <lh/os/system/name.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
os_system_get_name_names_the_system_built_for(lh_test_t *test)
{
    lh_str_view_t name;
    lh_os_system_get_name(&name);
#if defined(_WIN32)
    const lh_str_view_t want = lh_str_view_lit("win32");
#elif defined(__linux__)
    const lh_str_view_t want = lh_str_view_lit("linux");
#else
    const lh_str_view_t want = name;
#endif
    lh_test_check(test, lh_str_view_equals(&name, &want, lh_bool_false));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_system_get_name, names_the_system_built_for),
};

const lh_test_list_t lh_os_system_name_tests = lh_test_list_initializer(entries);
