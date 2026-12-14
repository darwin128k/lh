#include <gtest/gtest.h>

#include <lh/os/app.h>
#include <lh/os/window.h>

namespace
{
struct PresentLog
{
    int calls;
    const lh_os_window_surface_t *surface;
    const lh_math_rect_t *damage;
    lh_ptr native;
    lh_ptr context;
    lh_bool_t result;
};

lh_bool_t
fake_open(lh_ptr context, lh_os_window_t *window, const lh_char_t *, int width, int height,
          lh_os_window_t *)
{
    lh_os_window_set_native(window, context);
    lh_os_window_on_native_resize(window, width, height, lh_bool_false);
    return lh_bool_true;
}

lh_void
fake_close(lh_ptr, lh_os_window_t *window)
{
    lh_os_window_on_native_destroy(window);
}

lh_tick_t
fake_now(lh_ptr)
{
    return 0U;
}

lh_bool_t
fake_present(lh_ptr context, lh_ptr native, const lh_os_window_surface_t *surface,
             const lh_math_rect_t *damage)
{
    auto *log = static_cast<PresentLog *>(context);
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
    lh_os_window_backend_set_open(table, fake_open);
    lh_os_window_backend_set_close(table, fake_close);
    lh_os_window_backend_set_now(table, fake_now);
    if (with_present)
    {
        lh_os_window_backend_set_present(table, fake_present);
    }
}

TEST(os_window_present, forwards_surface_damage_native_and_context_unchanged)
{
    lh_os_window_backend_t table;
    lh_os_app_t app{};
    lh_os_window_t window{};
    PresentLog log{0, nullptr, nullptr, nullptr, nullptr, lh_bool_true};
    const lh_byte_t pixels[] = {1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U};
    lh_os_window_surface_t surface;
    lh_math_rect_t damage;

    init_backend(&table, lh_bool_true);
    lh_os_window_surface_init(&surface, pixels, 2U, 1U, 12U);
    lh_math_rect_init(&damage, 1, 0, 1, 1);
    lh_os_app_init(&app);
    lh_os_app_install_window_backend(&app, &table, &log);
    lh_os_window_init(&window);
    ASSERT_EQ(lh_os_window_open(&app, &window, "present", 2, 1), lh_bool_true);

    EXPECT_EQ(lh_os_window_present(&window, &surface, &damage), lh_bool_true);
    EXPECT_EQ(log.calls, 1);
    EXPECT_EQ(log.surface, &surface);
    EXPECT_EQ(log.damage, &damage);
    EXPECT_EQ(log.native, &log);
    EXPECT_EQ(log.context, &log);

    lh_os_window_close(&window);
    lh_os_window_deinit(&window);
    lh_os_app_deinit(&app);
}

TEST(os_window_present, reports_false_when_present_slot_is_null)
{
    lh_os_window_backend_t table;
    lh_os_app_t app{};
    lh_os_window_t window{};
    PresentLog log{0, nullptr, nullptr, nullptr, nullptr, lh_bool_true};
    const lh_byte_t pixels[] = {1U, 2U, 3U, 4U};
    lh_os_window_surface_t surface;

    init_backend(&table, lh_bool_false);
    lh_os_window_surface_init(&surface, pixels, 1U, 1U, 4U);
    lh_os_app_init(&app);
    lh_os_app_install_window_backend(&app, &table, &log);
    lh_os_window_init(&window);
    ASSERT_EQ(lh_os_window_open(&app, &window, "present", 1, 1), lh_bool_true);

    EXPECT_EQ(lh_os_window_present(&window, &surface, nullptr), lh_bool_false);
    EXPECT_EQ(log.calls, 0);

    lh_os_window_close(&window);
    lh_os_window_deinit(&window);
    lh_os_app_deinit(&app);
}

TEST(os_window_present, reports_false_when_window_is_closed)
{
    lh_os_window_t window{};
    const lh_byte_t pixels[] = {1U, 2U, 3U, 4U};
    lh_os_window_surface_t surface;

    lh_os_window_surface_init(&surface, pixels, 1U, 1U, 4U);
    lh_os_window_init(&window);
    EXPECT_EQ(lh_os_window_present(&window, &surface, nullptr), lh_bool_false);
    lh_os_window_deinit(&window);
}
} // namespace
