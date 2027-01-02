#include <lh/os/shared.h>
#include <lh/os/loader.h>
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

/** A mapped root must stop its methods before giving the native reference back. */
struct shared_module_fixture
{
    unsigned starts;
    unsigned stops;
    lh_bool_t mapped_at_stop;
};

typedef struct shared_module_fixture shared_module_fixture_t;

lh_bool_t
shared_module_start(lh_os_module_t *module)
{
    shared_module_fixture_t *fixture = lh_os_module_get_data(module);
    ++fixture->starts;
    return lh_bool_true;
}

lh_void
shared_module_stop(lh_os_module_t *module)
{
    shared_module_fixture_t *fixture = lh_os_module_get_data(module);
    ++fixture->stops;
    fixture->mapped_at_stop = lh_os_module_is_loaded(module);
}

lh_void
os_shared_module_close_stops_before_native_release(lh_test_t *test)
{
    lh_os_module_t module;
    lh_os_module_init(&module);
    lh_test_require(test, lh_os_module_bind_executable(&module));
    shared_module_fixture_t fixture = {0};
    lh_os_module_api_t api;
    lh_os_module_api_set_start_fn(&api, shared_module_start);
    lh_os_module_api_set_stop_fn(&api, shared_module_stop);
    lh_os_module_set_api(&module, &api);
    lh_os_module_set_data(&module, &fixture);
    lh_test_require(test, lh_os_module_start(&module));
    lh_test_require(test, lh_os_module_close(&module));
    lh_test_check_eq(test, fixture.starts, 1U);
    lh_test_check_eq(test, fixture.stops, 1U);
    lh_test_check(test, fixture.mapped_at_stop);
    lh_test_check(test, !lh_os_module_is_loaded(&module));
    lh_test_check_eq(test, lh_os_module_get_api(&module), lh_null);
    lh_test_check(test, lh_os_module_close(&module));
    lh_test_check_eq(test, fixture.stops, 1U);
    lh_os_module_deinit(&module);
}

lh_void
os_shared_module_loader_rolls_back_plain_library(lh_test_t *test)
{
    lh_os_module_t root;
    lh_os_module_init(&root);
    lh_os_module_t child;
    lh_os_module_init(&child);
    lh_os_loader_t loader;
    lh_os_loader_init(&loader, &root, "lh_nonexistent_module_entry_for_test");
    lh_fs_path_t path;
    lh_fs_path_init(&path);
    lh_str_view_t name;
    lh_str_view_init(&name, k_library);
    lh_fs_path_set(&path, name, lh_os_system_fs_path_style_native());
    /* Prove the candidate really can be opened, then exercise the actual
       module loader with an absent method table. */
    lh_test_require(test, lh_os_module_open(&child, &path));
    lh_test_require(test, lh_os_module_close(&child));
    lh_test_check(test, !lh_os_loader_bring_up(&loader, &child, &path));
    lh_test_check(test, !lh_os_module_is_loaded(&child));
    lh_test_check(test, !lh_os_module_is_started(&child));
    lh_test_check_eq(test, lh_os_module_get_api(&child), lh_null);
    lh_test_check_eq(test, lh_os_loader_get_loaded(&loader), 0U);
    lh_fs_path_deinit(&path);
    lh_os_module_deinit(&child);
    lh_os_loader_deinit(&loader);
    lh_os_module_deinit(&root);
}

/** The independent reference lets the test inspect the real module after its owner unloads it. */
lh_void
os_shared_module_loader_runs_real_image(lh_test_t *test)
{
    lh_fs_path_t path;
    lh_fs_path_init(&path);
    lh_str_view_t name;
    lh_str_view_init(&name, LH_TEST_LOADER_FIXTURE_PATH);
    lh_fs_path_set(&path, name, lh_os_system_fs_path_style_native());
    lh_os_shared_t observer;
    lh_os_shared_init(&observer);
    lh_test_require(test, lh_os_shared_open(&observer, &path));
    const lh_uint_t *counts = lh_os_shared_get_sym(&observer, "lh_test_loader_counts");
    lh_test_require_ne(test, counts, lh_null);
    lh_test_check_eq(test, counts[0], 0U);
    lh_test_check_eq(test, counts[1], 0U);

    lh_os_module_t root;
    lh_os_module_init(&root);
    lh_os_loader_t loader;
    lh_os_loader_init(&loader, &root, "lh_test_loader_entry");
    lh_os_module_t *child = lh_os_loader_load(&loader, &path);
    lh_test_require_ne(test, child, lh_null);
    lh_test_check(test, lh_os_module_is_started(child));
    lh_test_check_eq(test, lh_os_loader_get_loaded(&loader), 1U);
    lh_test_check_eq(test, counts[0], 1U);
    lh_test_check_eq(test, counts[1], 0U);
    lh_os_loader_unload_child(&loader, child);
    lh_test_check_eq(test, lh_os_loader_get_loaded(&loader), 0U);
    lh_test_check_eq(test, counts[0], 1U);
    lh_test_check_eq(test, counts[1], 1U);
    lh_os_loader_deinit(&loader);
    lh_os_module_deinit(&root);
    lh_test_check(test, lh_os_shared_close(&observer));
    lh_os_shared_deinit(&observer);
    lh_fs_path_deinit(&path);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_shared, module_loader_runs_real_image),
    lh_test_entry_of(os_shared, module_close_stops_before_native_release),
    lh_test_entry_of(os_shared, module_loader_rolls_back_plain_library),
    lh_test_entry_of(os_shared, get_fn_hands_back_a_callable_function),
    lh_test_entry_of(os_shared, get_fn_is_null_for_a_missing_name_or_a_closed_image),
    lh_test_entry_of(os_shared, bind_name_takes_an_image_already_loaded),
    lh_test_entry_of(os_shared, bind_addr_retains_the_original_image),
    lh_test_entry_of(os_shared, bind_name_never_loads),
    lh_test_entry_of(os_shared, get_local_sym_finds_what_the_image_keeps_to_itself),
    lh_test_entry_of(os_shared, try_get_code_spans_the_code_of_the_image),
};

const lh_test_list_t lh_os_shared_tests = lh_test_list_initializer(entries);
