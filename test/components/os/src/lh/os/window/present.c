#include <lh/os/app.h>
#include <lh/os/window.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

struct present_log
{
    int calls;
    const lh_os_window_surface_t *surface;
    const lh_math_rect_t *damage;
    lh_ptr native;
    lh_ptr context;
    lh_bool_t result;
};

typedef struct present_log present_log_t;

lh_bool_t
present_fake_open(lh_ptr context, lh_os_window_t *window, const lh_char_t *unused, int width,
                  int height, lh_os_window_t *unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
    lh_os_window_set_native(window, context);
    lh_os_window_on_native_resize(window, width, height, lh_bool_false);
    return lh_bool_true;
}

lh_void
present_fake_close(lh_ptr unused, lh_os_window_t *window)
{
    (lh_void) unused;
    lh_os_window_on_native_destroy(window);
}

lh_tick_t
present_fake_now(lh_ptr unused)
{
    (lh_void) unused;
    return 0U;
}

lh_bool_t
fake_present(lh_ptr context, lh_ptr native, const lh_os_window_surface_t *surface,
             const lh_math_rect_t *damage)
{
    present_log_t *log = (present_log_t *)context;
    log->calls++;
    log->surface = surface;
    log->damage = damage;
    log->native = native;
    log->context = context;
    return log->result;
}

lh_void
init_backend(lh_os_window_backend_t *table, lh_bool_t with_present)
{
    lh_os_window_backend_init(table);
    lh_os_window_backend_set_open(table, present_fake_open);
    lh_os_window_backend_set_close(table, present_fake_close);
    lh_os_window_backend_set_now(table, present_fake_now);
    if (with_present)
    {
        lh_os_window_backend_set_present(table, fake_present);
    }
}

lh_void
os_window_present_forwards_surface_damage_native_and_context_unchanged(lh_test_t *test)
{
    lh_os_window_backend_t table;
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    present_log_t log = {0, lh_null, lh_null, lh_null, lh_null, lh_bool_true};
    const lh_byte_t pixels[] = {1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U};
    lh_os_window_surface_t surface;
    lh_math_rect_t damage;

    init_backend(&table, lh_bool_true);
    lh_os_window_surface_init(&surface, pixels, 2U, 1U, 12U);
    lh_math_rect_init(&damage, 1, 0, 1, 1);
    lh_os_app_init(&app);
    lh_os_app_install_window_backend(&app, &table, &log);
    lh_os_window_init(&window);
    lh_test_require_eq(test, lh_os_window_open(&app, &window, "present", 2, 1), lh_bool_true);

    lh_test_check_eq(test, lh_os_window_present(&window, &surface, &damage), lh_bool_true);
    lh_test_check_eq(test, log.calls, 1);
    lh_test_check_eq(test, log.surface, &surface);
    lh_test_check_eq(test, log.damage, &damage);
    lh_test_check_eq(test, log.native, &log);
    lh_test_check_eq(test, log.context, &log);

    lh_os_window_close(&window);
    lh_os_window_deinit(&window);
    lh_os_app_deinit(&app);
}

lh_void
os_window_present_reports_false_when_present_slot_is_null(lh_test_t *test)
{
    lh_os_window_backend_t table;
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    present_log_t log = {0, lh_null, lh_null, lh_null, lh_null, lh_bool_true};
    const lh_byte_t pixels[] = {1U, 2U, 3U, 4U};
    lh_os_window_surface_t surface;

    init_backend(&table, lh_bool_false);
    lh_os_window_surface_init(&surface, pixels, 1U, 1U, 4U);
    lh_os_app_init(&app);
    lh_os_app_install_window_backend(&app, &table, &log);
    lh_os_window_init(&window);
    lh_test_require_eq(test, lh_os_window_open(&app, &window, "present", 1, 1), lh_bool_true);

    lh_test_check_eq(test, lh_os_window_present(&window, &surface, lh_null), lh_bool_false);
    lh_test_check_eq(test, log.calls, 0);

    lh_os_window_close(&window);
    lh_os_window_deinit(&window);
    lh_os_app_deinit(&app);
}

lh_void
os_window_present_reports_false_when_window_is_closed(lh_test_t *test)
{
    lh_os_window_t window = {0};
    const lh_byte_t pixels[] = {1U, 2U, 3U, 4U};
    lh_os_window_surface_t surface;

    lh_os_window_surface_init(&surface, pixels, 1U, 1U, 4U);
    lh_os_window_init(&window);
    lh_test_check_eq(test, lh_os_window_present(&window, &surface, lh_null), lh_bool_false);
    lh_os_window_deinit(&window);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_window_present, forwards_surface_damage_native_and_context_unchanged),
    lh_test_entry_of(os_window_present, reports_false_when_present_slot_is_null),
    lh_test_entry_of(os_window_present, reports_false_when_window_is_closed),
};

const lh_test_list_t lh_os_window_present_tests = lh_test_list_initializer(entries);
