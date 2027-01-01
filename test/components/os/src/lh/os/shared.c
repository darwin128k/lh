#include <lh/os/shared.h>
#include <lh/os/system/fs/path.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

#if defined(_WIN32)
#    include <windows.h>
#else
#    include <unistd.h>
#endif

#if !defined(_WIN32)
/* Hidden: in the executable's symbol table, not among its exports. */
__attribute__((noinline, used, visibility("hidden"))) int
lh_test_os_shared_local(lh_void)
{
    return 42;
}
#endif

/* A system library every process of this OS can open, and a function in it
   whose answer can be checked against the direct call. */
#if defined(_WIN32)
static const char *const k_library = "kernel32.dll";
static const char *const k_function = "GetCurrentProcessId";
typedef DWORD(WINAPI process_id_fn)(lh_void);

unsigned long
shared_direct_process_id(lh_void)
{
    return GetCurrentProcessId();
}
#else
#    if defined(__APPLE__)
static const char *const k_library = "libSystem.B.dylib";
#    else
static const char *const k_library = "libc.so.6";
#    endif
static const char *const k_function = "getpid";
typedef pid_t(process_id_fn)(lh_void);

unsigned long
shared_direct_process_id(lh_void)
{
    return (unsigned long)getpid();
}
#endif

struct opened
{
    lh_os_shared_t image;
    lh_bool_t ok;
};

typedef struct opened opened_t;

lh_void
opened_init(opened_t *self)
{
    const opened_t zero = {0};

    *self = zero;

    lh_os_shared_init(&self->image);
    lh_fs_path_t path;
    lh_fs_path_init(&path);
    lh_str_view_t name;
    lh_str_view_init(&name, k_library);
    lh_fs_path_set(&path, name, lh_os_system_fs_path_style_native());
    self->ok = lh_os_shared_open(&self->image, &path);
    lh_fs_path_deinit(&path);
}

lh_void
opened_deinit(opened_t *self)
{
    lh_os_shared_deinit(&self->image);
}

lh_void
os_shared_get_fn_hands_back_a_callable_function(lh_test_t *test)
{
    opened_t o;

    opened_init(&o);
    lh_test_at(test, k_library);
    lh_test_require(test, o.ok);

    const lh_os_shared_fn_t fn = lh_os_shared_get_fn(&o.image, k_function);
    lh_test_require_ne(test, fn, lh_null);
    process_id_fn *process_id = (process_id_fn *)fn;
    lh_test_check_eq(test, (unsigned long)process_id(), shared_direct_process_id());
    opened_deinit(&o);
}

lh_void
os_shared_get_fn_is_null_for_a_missing_name_or_a_closed_image(lh_test_t *test)
{
    opened_t o;

    opened_init(&o);
    lh_test_at(test, k_library);
    lh_test_require(test, o.ok);
    lh_test_check(test, lh_os_shared_get_fn(&o.image, "lh_no_such_function_anywhere") == lh_null);

    lh_os_shared_close(&o.image);
    lh_test_check(test, lh_os_shared_get_fn(&o.image, k_function) == lh_null);
    opened_deinit(&o);
}

lh_void
os_shared_bind_name_takes_an_image_already_loaded(lh_test_t *test)
{
    lh_os_shared_t image;

    /* The test links the C runtime / kernel32, so the image is in the process. */
    lh_os_shared_init(&image);
    lh_test_at(test, k_library);
    lh_test_require(test, lh_os_shared_bind_name(&image, k_library));
    lh_test_check_ne(test, lh_os_shared_get_sym(&image, k_function), lh_null);
    lh_test_check(test, lh_os_shared_close(&image));
    lh_os_shared_deinit(&image);
}

lh_void
os_shared_bind_addr_retains_the_original_image(lh_test_t *test)
{
    opened_t o;

    opened_init(&o);
    lh_test_at(test, k_library);
    lh_test_require(test, o.ok);
    lh_ptr const address = lh_os_shared_get_sym(&o.image, k_function);
    lh_test_require_ne(test, address, lh_null);

    lh_os_shared_t image;
    lh_os_shared_init(&image);
    lh_test_require(test, lh_os_shared_bind(&image, address));
    lh_test_require(test, lh_os_shared_close(&o.image));
    lh_test_check_eq(test, lh_os_shared_get_sym(&image, k_function), address);
    lh_test_check(test, lh_os_shared_close(&image));
    lh_os_shared_deinit(&image);
    opened_deinit(&o);
}

lh_void
os_shared_bind_name_never_loads(lh_test_t *test)
{
    lh_os_shared_t image;

    lh_os_shared_init(&image);
    lh_test_check(test, !lh_os_shared_bind_name(&image, "lh_no_such_library_loaded.so"));
    lh_test_check(test, !lh_os_shared_is_open(&image));
    lh_os_shared_deinit(&image);
}

lh_void
os_shared_get_local_sym_finds_what_the_image_keeps_to_itself(lh_test_t *test)
{
    lh_os_shared_t image;

    lh_os_shared_init(&image);
    lh_test_require(test, lh_os_shared_bind_executable(&image));
#if defined(_WIN32)
    /* PE: no symbol table in the image. */
    lh_test_check_eq(test, lh_os_shared_get_local_sym(&image, "lh_test_os_shared_local"), lh_null);
#else
    lh_test_check_eq(test, lh_os_shared_get_local_sym(&image, "lh_test_os_shared_local"),
                     (lh_ptr)&lh_test_os_shared_local);
#endif
    lh_test_check_eq(test, lh_os_shared_get_local_sym(&image, "lh_no_such_symbol_anywhere"),
                     lh_null);
    lh_os_shared_close(&image);
    lh_os_shared_deinit(&image);
}

/* The program's code holds LH's, linked in: one of its functions lies inside. */
lh_void
os_shared_try_get_code_spans_the_code_of_the_image(lh_test_t *test)
{
    lh_ptr begin = lh_null;
    lh_usize_t size = 0U;

    lh_os_shared_t image;
    lh_os_shared_init(&image);
    lh_test_check(test, !lh_os_shared_try_get_code(&image, &begin, &size)); /* not open */
    lh_test_require(test, lh_os_shared_bind_executable(&image));
    lh_test_require(test, lh_os_shared_try_get_code(&image, &begin, &size));
    const unsigned char *first = (const unsigned char *)begin;
    const unsigned char *code = (const unsigned char *)&lh_os_shared_try_get_code;
    lh_test_check_gt(test, size, 0U);
    lh_test_check_ge(test, code, first);
    lh_test_check_lt(test, code, first + size);
    lh_os_shared_close(&image);
    lh_os_shared_deinit(&image);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_shared, get_fn_hands_back_a_callable_function),
    lh_test_entry_of(os_shared, get_fn_is_null_for_a_missing_name_or_a_closed_image),
    lh_test_entry_of(os_shared, bind_name_takes_an_image_already_loaded),
    lh_test_entry_of(os_shared, bind_addr_retains_the_original_image),
    lh_test_entry_of(os_shared, bind_name_never_loads),
    lh_test_entry_of(os_shared, get_local_sym_finds_what_the_image_keeps_to_itself),
    lh_test_entry_of(os_shared, try_get_code_spans_the_code_of_the_image),
};

const lh_test_list_t lh_os_shared_tests = lh_test_list_initializer(entries);
