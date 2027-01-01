#include <stdlib.h>
#include <string.h>

#include <lh/core/attribute/unused.h>
#include <lh/os/app.h>
#include <lh/os/window.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/near.h>
#include <lh/test/string.h>

#if LH_LIBRARY_OPTION_OS_WINDOW
#    include <lh/os/app/backend/system.h>
#    include <lh/os/system/window.h>
#    include <lh/os/tick.h>
#    include <lh/os/window/backend/system.h>
#endif

#if LH_LIBRARY_OPTION_OS_WINDOW
/* A test that opens a real window needs a screen to open it on. Windows always has
   one; Linux has one when $DISPLAY names an X server, and a CI machine has none --
   there the test is skipped, not failed: no window is what a headless machine is. */
lh_bool_t
lh_test_has_display(lh_void)
{
#    if defined(_WIN32)
    return lh_bool_true;
#    else
    const char *display = getenv("DISPLAY");

    return display != lh_null && lh_ptr_deref(display) != '\0';
#    endif
}

/* The system backends, installed on @p app the way a desktop host installs them: the
   tables are the host's and outlive the application. */
lh_void
lh_test_use_system(lh_os_app_t *app)
{
    static lh_os_app_backend_t loop;
    static lh_os_window_backend_t windows;

    lh_os_app_backend_system_init(lh_addr_of(loop));
    lh_os_window_backend_system_init(lh_addr_of(windows));
    lh_os_app_install_backend(app, lh_addr_of(loop), lh_null);
    lh_os_app_install_window_backend(app, lh_addr_of(windows), lh_null);
}
#endif /* LH_LIBRARY_OPTION_OS_WINDOW */

/* -- The portable half: the tree, the place, the reactions ------------------- */

/* What the application heard about the size of its window. */
struct place_log
{
    int count;
    int width;
    int height;
};

typedef struct place_log place_log_t;

lh_void
on_place_resize(lh_os_window_t *self, int width, int height, lh_ptr context)
{
    LH_ATTRIBUTE_UNUSED(self);
    place_log_t *log = (place_log_t *)context;

    log->count++;
    log->width = width;
    log->height = height;
}

lh_void
os_window_a_window_starts_with_no_place(lh_test_t *test)
{
    lh_os_window_t window = {0};
    int x = -1;
    int y = -1;
    int width = -1;
    int height = -1;

    lh_os_window_init(lh_addr_of(window));
    lh_os_window_get_rect(lh_addr_of(window), lh_addr_of(x), lh_addr_of(y), lh_addr_of(width),
                          lh_addr_of(height));
    lh_test_check_eq(test, x, 0);
    lh_test_check_eq(test, y, 0);
    lh_test_check_eq(test, width, 0);
    lh_test_check_eq(test, height, 0);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_the_place_is_what_the_application_says(lh_test_t *test)
{
    lh_os_window_t window = {0};
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_rect(lh_addr_of(window), 10, 20, 300, 200);
    lh_os_window_get_rect(lh_addr_of(window), lh_addr_of(x), lh_addr_of(y), lh_addr_of(width),
                          lh_addr_of(height));
    lh_test_check_eq(test, x, 10);
    lh_test_check_eq(test, y, 20);
    lh_test_check_eq(test, width, 300);
    lh_test_check_eq(test, height, 200);

    lh_os_window_get_size(lh_addr_of(window), lh_addr_of(width), lh_addr_of(height));
    lh_test_check_eq(test, width, 300);
    lh_test_check_eq(test, height, 200);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_a_size_change_is_told_to_the_application(lh_test_t *test)
{
    lh_os_window_t window = {0};
    place_log_t log = {0, -1, -1};

    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_on_resize(lh_addr_of(window), on_place_resize, lh_addr_of(log));

    lh_os_window_set_size(lh_addr_of(window), 320, 240);
    lh_test_check_eq(test, log.count, 1);
    lh_test_check_eq(test, log.width, 320);
    lh_test_check_eq(test, log.height, 240);

    /* The place is one thing: a rectangle carries the size too, and the application
       hears about it the same way. */
    lh_os_window_set_rect(lh_addr_of(window), 5, 6, 800, 600);
    lh_test_check_eq(test, log.count, 2);
    lh_test_check_eq(test, log.width, 800);
    lh_test_check_eq(test, log.height, 600);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_a_window_belongs_to_nobody_until_the_application_takes_it(lh_test_t *test)
{
    lh_os_window_t window = {0};
    lh_os_app_t app = {0};

    lh_os_window_init(lh_addr_of(window));
    lh_test_check_eq(test, lh_os_window_get_app(lh_addr_of(window)), lh_null);
    lh_test_check_eq(test, lh_os_window_get_parent(lh_addr_of(window)), lh_null);
    lh_test_check_eq(test, lh_os_window_get_first_child(lh_addr_of(window)), lh_null);
    lh_test_check_eq(test, lh_os_window_is_modal(lh_addr_of(window)), lh_bool_false);
    lh_test_check_eq(test, lh_os_window_is_closing(lh_addr_of(window)), lh_bool_false);

    lh_os_window_set_app(lh_addr_of(window), lh_addr_of(app));
    lh_test_check_eq(test, lh_os_window_get_app(lh_addr_of(window)), lh_addr_of(app));
    lh_os_window_set_app(lh_addr_of(window), lh_null);
    lh_test_check_eq(test, lh_os_window_get_app(lh_addr_of(window)), lh_null);
    lh_os_window_deinit(lh_addr_of(window));
}

struct zone_log
{
    int count;
    int x;
    int y;
    lh_os_window_zone_t last;
    int top;
};

typedef struct zone_log zone_log_t;

/* A frame of the caller's own: the top ::top rows are the caption, and a box in the
   middle of it is the caller's own button, which must stay its own. */
lh_os_window_zone_t
on_zone(lh_os_window_t *self, int x, int y, lh_ptr context)
{
    LH_ATTRIBUTE_UNUSED(self);
    zone_log_t *log = (zone_log_t *)context;

    log->count++;
    log->x = x;
    log->y = y;
    if (y < log->top && !(x >= 100 && x < 130 && y >= 4 && y < 28))
    {
        log->last = lh_os_window_zone_caption;
    }
    else
    {
        log->last = lh_os_window_zone_client;
    }
    return log->last;
}

struct close_log
{
    int count;
    lh_os_window_close_reason_t reason;
};

typedef struct close_log close_log_t;

lh_void
on_close(lh_os_window_t *self, lh_os_window_close_reason_t reason, lh_ptr context)
{
    LH_ATTRIBUTE_UNUSED(self);
    close_log_t *log = (close_log_t *)context;

    log->count++;
    log->reason = reason;
}

struct close_request_log
{
    int count;
    lh_bool_t answer;
};

typedef struct close_request_log close_request_log_t;

lh_bool_t
on_close_request(lh_os_window_t *self, lh_ptr context)
{
    LH_ATTRIBUTE_UNUSED(self);
    close_request_log_t *log = (close_request_log_t *)context;

    log->count++;
    return log->answer;
}

struct input_log
{
    int count;
    lh_input_kind_t kind;
    lh_input_button_t button;
    lh_input_coord_t x;
    lh_input_coord_t y;
    lh_u32_t buttons_seen_by_window;
};

typedef struct input_log input_log_t;

/* The window is the context too, so the sink can read what the window already
   believes at the moment an event reaches it. */
struct input_sink
{
    input_log_t log;
    lh_os_window_t *window;
};

typedef struct input_sink input_sink_t;

lh_void
on_input(lh_self_ptr self, const lh_input_event_ptr event)
{
    input_sink_t *sink = (input_sink_t *)self;

    sink->log.count++;
    sink->log.kind = lh_input_event_get_kind(event);
    sink->log.button = lh_input_event_get_button(event);
    sink->log.x = lh_input_event_get_x(event);
    sink->log.y = lh_input_event_get_y(event);
    sink->log.buttons_seen_by_window = lh_os_window_get_pressed_buttons(sink->window);
}

/* One mouse event of @p kind about @p button, leaving @p buttons held, at (x, y). */
lh_input_event_t
mouse_event(lh_input_kind_t kind, lh_input_button_t button, lh_u32_t buttons, int x, int y)
{
    lh_input_event_t event = {0};

    lh_input_event_init_pointer(lh_addr_of(event), kind, lh_input_device_kind_mouse, 0U, button,
                                lh_input_coord_from_int(x), lh_input_coord_from_int(y), 0U);
    lh_input_event_set_buttons(lh_addr_of(event), buttons);
    return event;
}

struct resize_log
{
    int count;
    int width;
    int height;
};

typedef struct resize_log resize_log_t;

lh_void
on_resize(lh_os_window_t *self, int width, int height, lh_ptr context)
{
    LH_ATTRIBUTE_UNUSED(self);
    resize_log_t *log = (resize_log_t *)context;

    log->count++;
    log->width = width;
    log->height = height;
}

/* -- The contract: a window on a backend that is not a system -------------- */

/* A backend of the test's own: what a board's panel would be, with every call
   recorded. It holds the window's native state as a pointer to itself, closes
   synchronously like Win32, and keeps a clock the test moves by hand. */
struct fake_backend
{
    lh_os_window_backend_t table;
    int opens;
    int closes;
    int timers;
    lh_u32_t last_timer;
    int enables;
    lh_bool_t last_enabled;
    int clock_reads;
    lh_tick_t now;
    lh_os_window_t *last_owner;
    lh_bool_t refuse;
};

typedef struct fake_backend fake_backend_t;

lh_bool_t
window_fake_open(lh_ptr context, lh_os_window_t *window, const lh_char_t *title, int width,
                 int height, lh_os_window_t *owner)
{
    LH_ATTRIBUTE_UNUSED(title);
    fake_backend_t *fake = (fake_backend_t *)context;

    fake->opens++;
    fake->last_owner = owner;
    if (fake->refuse)
    {
        return lh_bool_false;
    }
    lh_os_window_set_native(window, fake);
    lh_os_window_on_native_resize(window, width, height, lh_bool_false);
    return lh_bool_true;
}

lh_void
window_fake_close(lh_ptr context, lh_os_window_t *window)
{
    ((fake_backend_t *)context)->closes++;
    lh_os_window_on_native_destroy(window);
}

lh_tick_t
window_fake_now(lh_ptr context)
{
    fake_backend_t *fake = (fake_backend_t *)context;

    fake->clock_reads++;
    return fake->now;
}

lh_void
fake_set_timer(lh_ptr context, lh_os_window_t *window, lh_u32_t ms)
{
    LH_ATTRIBUTE_UNUSED(window);
    fake_backend_t *fake = (fake_backend_t *)context;

    fake->timers++;
    fake->last_timer = ms;
}

lh_void
fake_set_enabled(lh_ptr context, lh_os_window_t *window, lh_bool_t enabled)
{
    LH_ATTRIBUTE_UNUSED(window);
    fake_backend_t *fake = (fake_backend_t *)context;

    fake->enables++;
    fake->last_enabled = enabled;
}

/* What the slots that act on an open window were asked for. */
struct fake_actions
{
    fake_backend_t fake; /* first: the slots above read the context as one */
    int topmosts;
    lh_bool_t last_topmost;
    int icons;
    lh_u32_t last_icon_width;
    int moves;
};

typedef struct fake_actions fake_actions_t;

lh_void
fake_set_topmost(lh_ptr context, lh_os_window_t *window, lh_bool_t topmost)
{
    LH_ATTRIBUTE_UNUSED(window);
    fake_actions_t *actions = (fake_actions_t *)context;

    actions->topmosts++;
    actions->last_topmost = topmost;
}

lh_void
fake_set_icon(lh_ptr context, lh_os_window_t *window, const lh_os_window_surface_t *icon)
{
    LH_ATTRIBUTE_UNUSED(window);
    fake_actions_t *actions = (fake_actions_t *)context;

    actions->icons++;
    actions->last_icon_width = lh_os_window_surface_get_width(icon);
}

lh_void
fake_start_move(lh_ptr context, lh_os_window_t *window)
{
    LH_ATTRIBUTE_UNUSED(window);
    ((fake_actions_t *)context)->moves++;
}

/* The required slots only, plus a timer and the modal switch; the rest stay empty so
   the window's own answers are the ones tested. */
lh_void
fake_app(lh_os_app_t *app, fake_backend_t *fake)
{
    lh_os_window_backend_init(lh_addr_of(fake->table));
    lh_os_window_backend_set_open(lh_addr_of(fake->table), window_fake_open);
    lh_os_window_backend_set_close(lh_addr_of(fake->table), window_fake_close);
    lh_os_window_backend_set_now(lh_addr_of(fake->table), window_fake_now);
    lh_os_window_backend_set_set_timer(lh_addr_of(fake->table), fake_set_timer);
    lh_os_window_backend_set_set_enabled(lh_addr_of(fake->table), fake_set_enabled);
    lh_os_app_init(app);
    lh_os_app_install_window_backend(app, lh_addr_of(fake->table), fake);
}

lh_void
os_window_a_window_opens_on_the_backend_its_application_installed(lh_test_t *test)
{
    fake_backend_t fake = {0};
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    resize_log_t log = {0, -1, -1};

    fake_app(lh_addr_of(app), lh_addr_of(fake));
    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_on_resize(lh_addr_of(window), on_resize, lh_addr_of(log));
    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(window)), lh_bool_false);

    lh_test_require_eq(test,
                       lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "board", 480, 320),
                       lh_bool_true);
    lh_test_check_eq(test, fake.opens, 1);
    /* A top-level window has no owner. */
    lh_test_check_eq(test, fake.last_owner, lh_null);
    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(window)), lh_bool_true);
    lh_test_check_eq(test, lh_os_window_get_native(lh_addr_of(window)), lh_addr_of(fake));
    lh_test_check_eq(test, lh_os_window_get_backend(lh_addr_of(window)), lh_addr_of(fake.table));
    lh_test_check_eq(test, lh_os_app_get_window(lh_addr_of(app)), lh_addr_of(window));
    /* The backend's size reached the application. */
    lh_test_check_eq(test, log.count, 1);
    lh_test_check_eq(test, log.width, 480);

    lh_os_window_close(lh_addr_of(window));
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

lh_void
os_window_a_backend_that_cannot_open_leaves_the_window_closed(lh_test_t *test)
{
    fake_backend_t fake = {0};
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};

    fake_app(lh_addr_of(app), lh_addr_of(fake));
    fake.refuse = lh_bool_true;
    lh_os_window_init(lh_addr_of(window));
    lh_test_check_eq(test, lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "no", 10, 10),
                     lh_bool_false);
    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(window)), lh_bool_false);
    lh_test_check_eq(test, lh_os_app_get_window(lh_addr_of(app)), lh_null);
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

lh_void
os_window_what_is_asked_of_an_open_window_reaches_the_backend(lh_test_t *test)
{
    fake_actions_t actions = {0};
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    const lh_byte_t pixels[2 * 4] = {0};
    lh_os_window_surface_t icon;

    fake_app(lh_addr_of(app), lh_addr_of(actions.fake));
    lh_os_app_set_window_backend_context(lh_addr_of(app), lh_addr_of(actions));
    lh_os_window_backend_set_set_topmost(lh_addr_of(actions.fake.table), fake_set_topmost);
    lh_os_window_backend_set_set_icon(lh_addr_of(actions.fake.table), fake_set_icon);
    lh_os_window_backend_set_start_move(lh_addr_of(actions.fake.table), fake_start_move);
    lh_os_window_surface_init(lh_addr_of(icon), pixels, 2U, 1U, 2U * 4U);
    lh_os_window_init(lh_addr_of(window));

    lh_os_window_set_topmost(lh_addr_of(window), lh_bool_true);
    lh_os_window_set_icon(lh_addr_of(window), lh_addr_of(icon));
    lh_os_window_start_move(lh_addr_of(window));
    /* The window is closed. */
    lh_test_check_eq(test, actions.topmosts + actions.icons + actions.moves, 0);

    lh_test_require_eq(test,
                       lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "board", 480, 320),
                       lh_bool_true);
    lh_os_window_set_topmost(lh_addr_of(window), lh_bool_true);
    lh_test_check_eq(test, actions.topmosts, 1);
    lh_test_check_eq(test, actions.last_topmost, lh_bool_true);
    lh_os_window_set_topmost(lh_addr_of(window), lh_bool_false);
    lh_test_check_eq(test, actions.topmosts, 2);
    lh_test_check_eq(test, actions.last_topmost, lh_bool_false);
    lh_os_window_set_icon(lh_addr_of(window), lh_addr_of(icon));
    lh_test_check_eq(test, actions.icons, 1);
    lh_test_check_eq(test, actions.last_icon_width, 2U);
    lh_os_window_surface_set_stride(lh_addr_of(icon), 4U);
    lh_os_window_set_icon(lh_addr_of(window), lh_addr_of(icon));
    lh_os_window_set_icon(lh_addr_of(window), lh_null);
    /* A surface that is not valid stays here. */
    lh_test_check_eq(test, actions.icons, 1);
    lh_os_window_start_move(lh_addr_of(window));
    lh_test_check_eq(test, actions.moves, 1);

    lh_os_window_close(lh_addr_of(window));
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

lh_void
os_window_a_backend_without_a_slot_is_not_asked(lh_test_t *test)
{
    fake_backend_t fake = {0};
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    const lh_byte_t pixels[4] = {0};
    lh_os_window_surface_t icon;

    fake_app(lh_addr_of(app), lh_addr_of(fake));
    lh_os_window_surface_init(lh_addr_of(icon), pixels, 1U, 1U, 4U);
    lh_os_window_init(lh_addr_of(window));
    lh_test_require_eq(test,
                       lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "board", 480, 320),
                       lh_bool_true);
    lh_os_window_set_topmost(lh_addr_of(window), lh_bool_true);
    lh_os_window_set_icon(lh_addr_of(window), lh_addr_of(icon));
    lh_os_window_start_move(lh_addr_of(window));
    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(window)), lh_bool_true);
    lh_os_window_close(lh_addr_of(window));
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

lh_void
os_window_translucency_is_asked_for_before_the_window_opens(lh_test_t *test)
{
    fake_backend_t fake = {0};
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};

    fake_app(lh_addr_of(app), lh_addr_of(fake));
    lh_os_window_init(lh_addr_of(window));
    lh_test_check_eq(test, lh_os_window_is_translucent(lh_addr_of(window)), lh_bool_false);
    lh_os_window_set_translucent_v(lh_addr_of(window), lh_bool_true);
    lh_test_check_eq(test, lh_os_window_is_translucent(lh_addr_of(window)), lh_bool_true);
    lh_test_require_eq(test,
                       lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "board", 480, 320),
                       lh_bool_true);
    lh_test_check_death_of_assert(
        test, lh_os_window_set_translucent_v(lh_addr_of(window), lh_bool_false));
    lh_os_window_close(lh_addr_of(window));
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

lh_void
os_window_an_application_without_a_window_backend_cannot_open_one(lh_test_t *test)
{
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};

    lh_os_app_init(lh_addr_of(app));
    lh_os_window_init(lh_addr_of(window));
    lh_test_check_death(test,
                        lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "none", 10, 10));
    lh_os_app_deinit(lh_addr_of(app));
}

lh_void
os_window_closing_goes_through_the_backend_and_quits_with_the_main_window(lh_test_t *test)
{
    fake_backend_t fake = {0};
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    close_log_t log = {0};

    fake_app(lh_addr_of(app), lh_addr_of(fake));
    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_on_close(lh_addr_of(window), on_close, lh_addr_of(log));
    lh_test_require_eq(test, lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "main", 10, 10),
                       lh_bool_true);
    lh_test_check_eq(test, lh_os_app_is_running(lh_addr_of(app)), lh_bool_true);

    lh_os_window_close(lh_addr_of(window));
    lh_test_check_eq(test, fake.closes, 1);
    lh_test_check_eq(test, log.count, 1);
    lh_test_check_eq(test, log.reason, lh_os_window_close_reason_api);
    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(window)), lh_bool_false);
    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_true);
    lh_test_check_eq(test, lh_os_app_is_running(lh_addr_of(app)), lh_bool_false);

    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

/* The backend says the window is gone (a user closed it on its side): the reason is
   the backend's, not the API's. */
lh_void
os_window_a_close_the_backend_reports_is_not_an_api_close(lh_test_t *test)
{
    fake_backend_t fake = {0};
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    close_log_t log = {0};

    fake_app(lh_addr_of(app), lh_addr_of(fake));
    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_on_close(lh_addr_of(window), on_close, lh_addr_of(log));
    lh_test_require_eq(test, lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "main", 10, 10),
                       lh_bool_true);
    lh_os_window_on_native_destroy(lh_addr_of(window));
    lh_test_check_eq(test, log.count, 1);
    lh_test_check_eq(test, log.reason, lh_os_window_close_reason_os);
    lh_test_check_eq(test, fake.closes, 0);
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

lh_void
os_window_the_application_answers_whether_a_user_may_close(lh_test_t *test)
{
    lh_os_window_t window = {0};
    close_request_log_t log = {0, lh_bool_false};

    lh_os_window_init(lh_addr_of(window));
    /* Nobody to ask. */
    lh_test_check_eq(test, lh_os_window_can_close(lh_addr_of(window)), lh_bool_true);
    lh_os_window_set_on_close_request(lh_addr_of(window), on_close_request, lh_addr_of(log));
    lh_test_check_eq(test, lh_os_window_can_close(lh_addr_of(window)), lh_bool_false);
    log.answer = lh_bool_true;
    lh_test_check_eq(test, lh_os_window_can_close(lh_addr_of(window)), lh_bool_true);
    lh_test_check_eq(test, log.count, 2);
    lh_os_window_set_on_close_request(lh_addr_of(window), lh_null, lh_null);
    lh_test_check_eq(test, lh_os_window_can_close(lh_addr_of(window)), lh_bool_true);
    lh_test_check_eq(test, log.count, 2);
    lh_os_window_deinit(lh_addr_of(window));
}

/* The application has decided: its own close is not asked about. */
lh_void
os_window_a_close_of_the_application_does_not_ask(lh_test_t *test)
{
    fake_backend_t fake = {0};
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    close_request_log_t log = {0, lh_bool_false};

    fake_app(lh_addr_of(app), lh_addr_of(fake));
    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_on_close_request(lh_addr_of(window), on_close_request, lh_addr_of(log));
    lh_test_require_eq(test, lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "main", 10, 10),
                       lh_bool_true);
    lh_os_window_close(lh_addr_of(window));
    lh_test_check_eq(test, log.count, 0);
    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(window)), lh_bool_false);
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

lh_void
os_window_a_modal_child_takes_its_parents_backend_and_disables_it(lh_test_t *test)
{
    fake_backend_t fake = {0};
    lh_os_app_t app = {0};
    lh_os_window_t parent = {0};
    lh_os_window_t child = {0};

    fake_app(lh_addr_of(app), lh_addr_of(fake));
    lh_os_window_init(lh_addr_of(parent));
    lh_os_window_init(lh_addr_of(child));
    lh_test_require_eq(test,
                       lh_os_window_open(lh_addr_of(app), lh_addr_of(parent), "parent", 10, 10),
                       lh_bool_true);
    lh_test_require_eq(
        test, lh_os_window_open_modal(lh_addr_of(parent), lh_addr_of(child), "child", 5, 5),
        lh_bool_true);
    lh_test_check_eq(test, fake.last_owner, lh_addr_of(parent));
    lh_test_check_eq(test, lh_os_window_get_backend(lh_addr_of(child)), lh_addr_of(fake.table));
    lh_test_check_eq(test, fake.enables, 1);
    lh_test_check_eq(test, fake.last_enabled, lh_bool_false);

    lh_os_window_close(lh_addr_of(child));
    lh_test_check_eq(test, fake.enables, 2);
    /* The parent takes input again. */
    lh_test_check_eq(test, fake.last_enabled, lh_bool_true);
    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_false);

    lh_os_window_close(lh_addr_of(parent));
    lh_os_window_deinit(lh_addr_of(child));
    lh_os_window_deinit(lh_addr_of(parent));
    lh_os_app_deinit(lh_addr_of(app));
}

/* A period asked for before the window existed is armed on opening, and one asked for
   after, at once; closing stops it. */
lh_void
os_window_the_tick_period_reaches_the_backends_timer(lh_test_t *test)
{
    fake_backend_t fake = {0};
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};

    fake_app(lh_addr_of(app), lh_addr_of(fake));
    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_on_tick(lh_addr_of(window), lh_null, lh_null, 20U);
    /* Nothing to arm before the window is open. */
    lh_test_check_eq(test, fake.timers, 0);
    lh_test_require_eq(test, lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "tick", 10, 10),
                       lh_bool_true);
    lh_test_check_eq(test, fake.timers, 1);
    lh_test_check_eq(test, fake.last_timer, 20U);
    lh_os_window_set_on_tick(lh_addr_of(window), lh_null, lh_null, 50U);
    lh_test_check_eq(test, fake.last_timer, 50U);
    lh_os_window_close(lh_addr_of(window));
    lh_test_check_eq(test, fake.last_timer, 0U);
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

/* Without the backend's own answers, the window answers with what it keeps. */
lh_void
os_window_the_size_and_position_fall_back_to_the_place(lh_test_t *test)
{
    fake_backend_t fake = {0};
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    int width = 0;
    int height = 0;
    int x = -1;
    int y = -1;

    fake_app(lh_addr_of(app), lh_addr_of(fake));
    lh_os_window_init(lh_addr_of(window));
    /* A closed window has no client. */
    lh_test_check_eq(
        test,
        lh_os_window_get_client_size(lh_addr_of(window), lh_addr_of(width), lh_addr_of(height)),
        lh_bool_false);
    lh_test_require_eq(test,
                       lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "place", 64, 48),
                       lh_bool_true);
    lh_os_window_set_rect(lh_addr_of(window), 7, 9, 64, 48);
    lh_test_check_eq(
        test,
        lh_os_window_get_client_size(lh_addr_of(window), lh_addr_of(width), lh_addr_of(height)),
        lh_bool_true);
    lh_test_check_eq(test, width, 64);
    lh_test_check_eq(test, height, 48);
    lh_test_check_eq(test,
                     lh_os_window_get_position(lh_addr_of(window), lh_addr_of(x), lh_addr_of(y)),
                     lh_bool_true);
    lh_test_check_eq(test, x, 7);
    lh_test_check_eq(test, y, 9);
    lh_os_window_close(lh_addr_of(window));
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

#if LH_LIBRARY_OPTION_OS_WINDOW
lh_void
os_window_top_level_open_close_api(lh_test_t *test)
{
    if (!lh_test_has_display())
    {
        lh_test_skip(test, "no display to open a window on");
        return;
    }
    lh_os_app_t app = {0};
    lh_os_window_t main_win = {0};
    close_log_t log = {0};

    lh_os_app_init(lh_addr_of(app));
    lh_test_use_system(lh_addr_of(app));
    lh_os_window_init(lh_addr_of(main_win));
    lh_os_window_set_on_close(lh_addr_of(main_win), on_close, lh_addr_of(log));

    lh_test_require_eq(
        test, lh_os_window_open(lh_addr_of(app), lh_addr_of(main_win), "lh-test-main", 320, 200),
        lh_bool_true);
    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(main_win)), lh_bool_true);
    lh_test_check_eq(test, lh_os_app_get_window(lh_addr_of(app)), lh_addr_of(main_win));
    lh_test_check_eq(test, lh_os_window_get_app(lh_addr_of(main_win)), lh_addr_of(app));
    lh_test_check_eq(test, lh_os_window_get_parent(lh_addr_of(main_win)), lh_null);

    lh_os_window_close(lh_addr_of(main_win));
    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(main_win)), lh_bool_false);
    lh_test_check_eq(test, log.count, 1);
    lh_test_check_eq(test, log.reason, lh_os_window_close_reason_api);
    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_true);
    lh_test_check_eq(test, lh_os_app_get_window(lh_addr_of(app)), lh_null);

    lh_os_window_deinit(lh_addr_of(main_win));
    lh_os_app_deinit(lh_addr_of(app));
}
#endif

#if LH_LIBRARY_OPTION_OS_WINDOW
lh_void
os_window_a_real_translucent_window_takes_pixels_and_what_is_asked_of_it(lh_test_t *test)
{
    if (!lh_test_has_display())
    {
        lh_test_skip(test, "no display to open a window on");
        return;
    }
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    lh_math_rect_t area = {0};
    /* Left half a half-seen red, right half not there at all. */
    lh_byte_t pixels[64U * 48U * 4U];

    memset(pixels, lh_type_cast(lh_byte_t, 0), sizeof(pixels));

    for (lh_usize_t i = 0U; i < 64U * 48U; ++i)
    {
        if (i % 64U < 32U)
        {
            pixels[i * 4U] = 0xFFU;
            pixels[i * 4U + 3U] = 0x80U;
        }
    }
    lh_os_window_surface_t surface;

    lh_os_window_surface_init(lh_addr_of(surface), pixels, 64U, 48U, 64U * 4U);
    lh_os_app_init(lh_addr_of(app));
    lh_test_use_system(lh_addr_of(app));
    lh_test_require_eq(test, lh_os_app_try_get_work_area(lh_addr_of(app), lh_addr_of(area)),
                       lh_bool_true);
    lh_test_check_gt(test, lh_math_rect_get_width(lh_addr_of(area)), 0);
    lh_test_check_gt(test, lh_math_rect_get_height(lh_addr_of(area)), 0);

    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_frame_v(lh_addr_of(window), lh_os_window_frame_own);
    lh_os_window_set_translucent_v(lh_addr_of(window), lh_bool_true);
    lh_os_window_set_placement_v(lh_addr_of(window), lh_os_window_placement_center);
    lh_test_require_eq(
        test, lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "translucent", 64, 48),
        lh_bool_true);
    lh_test_check_eq(test, lh_os_window_present(lh_addr_of(window), lh_addr_of(surface), lh_null),
                     lh_bool_true);
    lh_math_rect_t damage;

    lh_math_rect_init(lh_addr_of(damage), 30, 10, 8, 8);
    lh_test_check_eq(
        test, lh_os_window_present(lh_addr_of(window), lh_addr_of(surface), lh_addr_of(damage)),
        lh_bool_true);
    lh_os_window_set_topmost(lh_addr_of(window), lh_bool_true);
    lh_os_window_set_topmost(lh_addr_of(window), lh_bool_false);
    lh_os_window_set_icon(lh_addr_of(window), lh_addr_of(surface));
    lh_os_window_set_icon(lh_addr_of(window), lh_addr_of(surface));
    int width = 0;
    int height = 0;

    lh_test_require_eq(
        test,
        lh_os_window_get_client_size(lh_addr_of(window), lh_addr_of(width), lh_addr_of(height)),
        lh_bool_true);
    lh_test_check_eq(test, width, 64);
    lh_test_check_eq(test, height, 48);
    lh_os_window_close(lh_addr_of(window));
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

lh_void
os_window_second_top_level_is_not_main(lh_test_t *test)
{
    if (!lh_test_has_display())
    {
        lh_test_skip(test, "no display to open a window on");
        return;
    }
    lh_os_app_t app = {0};
    lh_os_window_t main_win = {0};
    lh_os_window_t other = {0};

    lh_os_app_init(lh_addr_of(app));
    lh_test_use_system(lh_addr_of(app));
    lh_os_window_init(lh_addr_of(main_win));
    lh_os_window_init(lh_addr_of(other));

    lh_test_require_eq(
        test, lh_os_window_open(lh_addr_of(app), lh_addr_of(main_win), "lh-test-main", 200, 100),
        lh_bool_true);
    lh_test_require_eq(
        test, lh_os_window_open(lh_addr_of(app), lh_addr_of(other), "lh-test-other", 200, 100),
        lh_bool_true);

    lh_test_check_eq(test, lh_os_app_get_first_window(lh_addr_of(app)), lh_addr_of(main_win));
    lh_test_check_eq(test, lh_os_app_get_next_window(lh_addr_of(app), lh_addr_of(main_win)),
                     lh_addr_of(other));
    lh_test_check_eq(test, lh_os_app_get_next_window(lh_addr_of(app), lh_addr_of(other)), lh_null);

    lh_os_window_close(lh_addr_of(other));
    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_false);
    lh_test_check_eq(test, lh_os_app_get_window(lh_addr_of(app)), lh_addr_of(main_win));

    lh_os_window_close(lh_addr_of(main_win));
    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_true);

    lh_os_window_deinit(lh_addr_of(other));
    lh_os_window_deinit(lh_addr_of(main_win));
    lh_os_app_deinit(lh_addr_of(app));
}
#endif

#if LH_LIBRARY_OPTION_OS_WINDOW
lh_void
os_window_modal_child_links_and_closes(lh_test_t *test)
{
    if (!lh_test_has_display())
    {
        lh_test_skip(test, "no display to open a window on");
        return;
    }
    lh_os_app_t app = {0};
    lh_os_window_t parent = {0};
    lh_os_window_t child = {0};
    close_log_t child_log = {0};

    lh_os_app_init(lh_addr_of(app));
    lh_test_use_system(lh_addr_of(app));
    lh_os_window_init(lh_addr_of(parent));
    lh_os_window_init(lh_addr_of(child));
    lh_os_window_set_on_close(lh_addr_of(child), on_close, lh_addr_of(child_log));

    lh_test_require_eq(
        test, lh_os_window_open(lh_addr_of(app), lh_addr_of(parent), "lh-test-parent", 240, 160),
        lh_bool_true);
    lh_test_require_eq(
        test,
        lh_os_window_open_modal(lh_addr_of(parent), lh_addr_of(child), "lh-test-modal", 180, 120),
        lh_bool_true);

    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(child)), lh_bool_true);
    lh_test_check_eq(test, lh_os_window_get_parent(lh_addr_of(child)), lh_addr_of(parent));
    lh_test_check_eq(test, lh_os_window_get_app(lh_addr_of(child)), lh_null);
    lh_test_check_eq(test, lh_os_window_get_first_child(lh_addr_of(parent)), lh_addr_of(child));
    lh_test_check_eq(test, lh_os_window_get_next_child(lh_addr_of(parent), lh_addr_of(child)),
                     lh_null);

    lh_os_window_close(lh_addr_of(child));
    lh_test_check_eq(test, child_log.count, 1);
    lh_test_check_eq(test, child_log.reason, lh_os_window_close_reason_api);
    lh_test_check_eq(test, lh_os_window_get_first_child(lh_addr_of(parent)), lh_null);
    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(parent)), lh_bool_true);
    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_false);

    lh_os_window_close(lh_addr_of(parent));
    lh_os_window_deinit(lh_addr_of(child));
    lh_os_window_deinit(lh_addr_of(parent));
    lh_os_app_deinit(lh_addr_of(app));
}
#endif

#if LH_LIBRARY_OPTION_OS_WINDOW
lh_void
os_window_close_parent_closes_modal_child(lh_test_t *test)
{
    if (!lh_test_has_display())
    {
        lh_test_skip(test, "no display to open a window on");
        return;
    }
    lh_os_app_t app = {0};
    lh_os_window_t parent = {0};
    lh_os_window_t child = {0};
    close_log_t child_log = {0};

    lh_os_app_init(lh_addr_of(app));
    lh_test_use_system(lh_addr_of(app));
    lh_os_window_init(lh_addr_of(parent));
    lh_os_window_init(lh_addr_of(child));
    lh_os_window_set_on_close(lh_addr_of(child), on_close, lh_addr_of(child_log));

    lh_test_require_eq(
        test, lh_os_window_open(lh_addr_of(app), lh_addr_of(parent), "lh-test-parent2", 240, 160),
        lh_bool_true);
    lh_test_require_eq(
        test,
        lh_os_window_open_modal(lh_addr_of(parent), lh_addr_of(child), "lh-test-modal2", 180, 120),
        lh_bool_true);

    lh_os_window_close(lh_addr_of(parent));
    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(child)), lh_bool_false);
    lh_test_check_eq(test, lh_os_window_is_open(lh_addr_of(parent)), lh_bool_false);
    lh_test_check_ge(test, child_log.count, 1);
    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_true);

    lh_os_window_deinit(lh_addr_of(child));
    lh_os_window_deinit(lh_addr_of(parent));
    lh_os_app_deinit(lh_addr_of(app));
}
#endif

lh_void
os_window_on_native_input_reaches_the_sink_as_it_came(lh_test_t *test)
{
    lh_os_window_t window = {0};
    input_sink_t sink = {0};
    const lh_u32_t primary = lh_input_button_to_mask(lh_input_button_primary);
    lh_input_event_t down =
        mouse_event(lh_input_kind_pointer_down, lh_input_button_primary, primary, 12, 34);

    lh_os_window_init(lh_addr_of(window));
    sink.window = lh_addr_of(window);
    lh_os_window_set_on_input(lh_addr_of(window), on_input, lh_addr_of(sink));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(down));
    lh_test_check_eq(test, sink.log.count, 1);
    lh_test_check_eq(test, sink.log.kind, lh_input_kind_pointer_down);
    lh_test_check_eq(test, sink.log.button, lh_input_button_primary);
    lh_test_check_eq(test, sink.log.x, lh_input_coord_from_int(12));
    lh_test_check_eq(test, sink.log.y, lh_input_coord_from_int(34));
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_an_event_with_no_sink_is_dropped(lh_test_t *test)
{
    lh_os_window_t window = {0};
    lh_input_event_t key = {0};

    lh_os_window_init(lh_addr_of(window));
    lh_input_event_init_key(lh_addr_of(key), lh_key_tab, lh_bool_true, lh_bool_false, 0U, 0U);
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(key));
    lh_test_check_eq(test, lh_os_window_get_pressed_buttons(lh_addr_of(window)), 0U);
    lh_os_window_deinit(lh_addr_of(window));
}

/* The window keeps what the last pointer event left held, and has it already by the
   time the sink runs: a sink asking "is a button down" gets the answer the event gives. */
lh_void
os_window_pressed_buttons_follow_the_pointer_events(lh_test_t *test)
{
    lh_os_window_t window = {0};
    input_sink_t sink = {0};
    const lh_u32_t primary = lh_input_button_to_mask(lh_input_button_primary);
    const lh_u32_t secondary = lh_input_button_to_mask(lh_input_button_secondary);
    lh_input_event_t first =
        mouse_event(lh_input_kind_pointer_down, lh_input_button_primary, primary, 1, 2);
    lh_input_event_t second = mouse_event(lh_input_kind_pointer_down, lh_input_button_secondary,
                                          primary | secondary, 1, 2);
    lh_input_event_t move =
        mouse_event(lh_input_kind_pointer_move, lh_input_button_none, primary | secondary, 3, 4);
    lh_input_event_t up =
        mouse_event(lh_input_kind_pointer_up, lh_input_button_primary, secondary, 3, 4);

    lh_os_window_init(lh_addr_of(window));
    sink.window = lh_addr_of(window);
    lh_os_window_set_on_input(lh_addr_of(window), on_input, lh_addr_of(sink));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(first));
    lh_test_check_eq(test, sink.log.buttons_seen_by_window, primary);
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(second));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(move));
    lh_test_check_eq(test, lh_os_window_get_pressed_buttons(lh_addr_of(window)),
                     primary | secondary);
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(up));
    lh_test_check_eq(test, lh_os_window_get_pressed_buttons(lh_addr_of(window)), secondary);
    lh_test_check_eq(test, sink.log.count, 4);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_a_cancel_or_a_focus_loss_lets_every_button_go(lh_test_t *test)
{
    lh_os_window_t window = {0};
    const lh_u32_t primary = lh_input_button_to_mask(lh_input_button_primary);
    lh_input_event_t down =
        mouse_event(lh_input_kind_pointer_down, lh_input_button_primary, primary, 1, 2);
    lh_input_event_t cancel =
        mouse_event(lh_input_kind_pointer_cancel, lh_input_button_none, primary, 0, 0);
    lh_input_event_t focus_out = {0};

    lh_input_event_init(lh_addr_of(focus_out), lh_input_kind_focus_out,
                        lh_input_device_kind_keyboard, 0U);
    lh_os_window_init(lh_addr_of(window));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(down));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(cancel));
    /* A cancel says nothing is held, whatever its mask. */
    lh_test_check_eq(test, lh_os_window_get_pressed_buttons(lh_addr_of(window)), 0U);
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(down));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(focus_out));
    lh_test_check_eq(test, lh_os_window_get_pressed_buttons(lh_addr_of(window)), 0U);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_a_key_event_leaves_the_buttons_alone(lh_test_t *test)
{
    lh_os_window_t window = {0};
    const lh_u32_t primary = lh_input_button_to_mask(lh_input_button_primary);
    lh_input_event_t down =
        mouse_event(lh_input_kind_pointer_down, lh_input_button_primary, primary, 1, 2);
    lh_input_event_t key = {0};

    lh_input_event_init_key(lh_addr_of(key), lh_key_tab, lh_bool_true, lh_bool_false, 0U, 0U);
    lh_os_window_init(lh_addr_of(window));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(down));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(key));
    lh_test_check_eq(test, lh_os_window_get_pressed_buttons(lh_addr_of(window)), primary);
    lh_os_window_deinit(lh_addr_of(window));
}

/* What reached the end of a window's chain, raw events and gestures alike. */
struct chain_log
{
    int seen;
    int raw;
    int long_presses;
    int cancels;
    int focus_outs;
    lh_input_kind_t last;
};

typedef struct chain_log chain_log_t;

lh_void
chain_sink(lh_self_ptr self, const lh_input_event_ptr event)
{
    chain_log_t *log = (chain_log_t *)self;
    const lh_input_kind_t kind = lh_input_event_get_kind(event);

    log->seen++;
    log->raw += lh_input_event_is_synthesized(event) ? 0 : 1;
    log->long_presses += kind == lh_input_kind_long_press ? 1 : 0;
    log->cancels +=
        (kind == lh_input_kind_pointer_cancel && lh_input_event_is_synthesized(event)) ? 1 : 0;
    log->focus_outs += kind == lh_input_kind_focus_out ? 1 : 0;
    log->last = kind;
}

/* With a recognizer in front, the sink gets every raw event and after each the gestures
   it completes; cleared, the raw events alone. */
lh_void
os_window_a_recognizer_puts_the_gestures_after_each_event(lh_test_t *test)
{
    lh_os_window_t window = {0};
    lh_input_recognizer_t recognizer = {0};
    chain_log_t log = {0};
    const lh_u32_t primary = lh_input_button_to_mask(lh_input_button_primary);
    lh_input_event_t down =
        mouse_event(lh_input_kind_pointer_down, lh_input_button_primary, primary, 5, 6);
    lh_input_event_t up = mouse_event(lh_input_kind_pointer_up, lh_input_button_primary, 0U, 5, 6);

    lh_os_window_init(lh_addr_of(window));
    lh_input_recognizer_init(lh_addr_of(recognizer), lh_null);
    lh_os_window_set_on_input(lh_addr_of(window), chain_sink, lh_addr_of(log));
    lh_test_check_eq(test, lh_os_window_get_recognizer(lh_addr_of(window)), lh_null);
    lh_os_window_set_recognizer(lh_addr_of(window), lh_addr_of(recognizer));
    lh_test_check_eq(test, lh_os_window_get_recognizer(lh_addr_of(window)), lh_addr_of(recognizer));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(down));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(up));
    lh_test_check_eq(test, log.raw, 2);
    lh_test_check_eq(test, log.seen, 3);
    /* The recognizer's click follows the release. */
    lh_test_check_eq(test, log.last, lh_input_kind_click);
    lh_os_window_set_recognizer(lh_addr_of(window), lh_null);
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(down));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(up));
    lh_test_check_eq(test, log.raw, 4);
    /* No recognizer, no click. */
    lh_test_check_eq(test, log.seen, 5);
    lh_os_window_deinit(lh_addr_of(window));
}

/* A focus loss is one more event down the chain: the recognizer cancels the pointer it
   held, and nothing else needs calling. */
lh_void
os_window_a_focus_loss_reaches_the_recognizer_and_cancels_its_pointers(lh_test_t *test)
{
    lh_os_window_t window = {0};
    lh_input_recognizer_t recognizer = {0};
    chain_log_t log = {0};
    const lh_u32_t primary = lh_input_button_to_mask(lh_input_button_primary);
    lh_input_event_t down =
        mouse_event(lh_input_kind_pointer_down, lh_input_button_primary, primary, 5, 6);
    lh_input_event_t focus_out = {0};

    lh_input_event_init(lh_addr_of(focus_out), lh_input_kind_focus_out,
                        lh_input_device_kind_keyboard, 0U);
    lh_os_window_init(lh_addr_of(window));
    lh_input_recognizer_init(lh_addr_of(recognizer), lh_null);
    lh_os_window_set_on_input(lh_addr_of(window), chain_sink, lh_addr_of(log));
    lh_os_window_set_recognizer(lh_addr_of(window), lh_addr_of(recognizer));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(down));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(focus_out));
    /* The sink hears the focus loss itself. */
    lh_test_check_eq(test, log.raw, 2);
    lh_test_check_eq(test, log.cancels, 1);
    lh_os_window_deinit(lh_addr_of(window));
}

/* Without a sink there is nobody to send to: the recognizer is not fed, and has nothing
   to wait for. */
lh_void
os_window_a_recognizer_without_a_sink_is_left_alone(lh_test_t *test)
{
    lh_os_window_t window = {0};
    lh_input_recognizer_t recognizer = {0};
    const lh_u32_t primary = lh_input_button_to_mask(lh_input_button_primary);
    lh_input_event_t down =
        mouse_event(lh_input_kind_pointer_down, lh_input_button_primary, primary, 5, 6);
    lh_tick_t deadline = 0U;

    lh_os_window_init(lh_addr_of(window));
    lh_input_recognizer_init(lh_addr_of(recognizer), lh_null);
    lh_os_window_set_recognizer(lh_addr_of(window), lh_addr_of(recognizer));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(down));
    lh_test_check_eq(test, lh_input_recognizer_get_phase(lh_addr_of(recognizer), 0U),
                     lh_input_recognizer_phase_idle);
    lh_test_check(test,
                  !lh_os_window_get_recognizer_deadline(lh_addr_of(window), lh_addr_of(deadline)));
    lh_os_window_deinit(lh_addr_of(window));
}

/* The tick updates the recognizer at the backend's time, before `on_tick`: a press held
   past the long-press time is a long press with no event after it. */
lh_void
os_window_a_tick_updates_the_recognizer_at_the_backends_time(lh_test_t *test)
{
    fake_backend_t fake = {0};
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    lh_input_recognizer_t recognizer = {0};
    chain_log_t log = {0};
    const lh_u32_t primary = lh_input_button_to_mask(lh_input_button_primary);
    lh_input_event_t down =
        mouse_event(lh_input_kind_pointer_down, lh_input_button_primary, primary, 5, 6);

    fake_app(lh_addr_of(app), lh_addr_of(fake));
    lh_os_window_init(lh_addr_of(window));
    lh_input_recognizer_init(lh_addr_of(recognizer), lh_null);
    lh_os_window_set_on_input(lh_addr_of(window), chain_sink, lh_addr_of(log));
    lh_test_require_eq(test, lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "tick", 10, 10),
                       lh_bool_true);
    lh_os_window_set_recognizer(lh_addr_of(window), lh_addr_of(recognizer));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(down));
    fake.now = 100U;
    lh_os_window_on_native_tick(lh_addr_of(window));
    /* Not yet. */
    lh_test_check_eq(test, log.long_presses, 0);
    fake.now = 1000U;
    lh_os_window_on_native_tick(lh_addr_of(window));
    lh_test_check_eq(test, log.long_presses, 1);
    /* The time is the backend's. */
    lh_test_check_ge(test, fake.clock_reads, 2);
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

/* A window that was never opened has no clock: a tick reaches `on_tick`, but the
   recognizer is not updated against a time nobody gave. */
lh_void
os_window_a_window_without_a_backend_does_not_update_its_recognizer(lh_test_t *test)
{
    lh_os_window_t window = {0};
    lh_input_recognizer_t recognizer = {0};
    chain_log_t log = {0};
    const lh_u32_t primary = lh_input_button_to_mask(lh_input_button_primary);
    lh_input_event_t down =
        mouse_event(lh_input_kind_pointer_down, lh_input_button_primary, primary, 5, 6);

    lh_os_window_init(lh_addr_of(window));
    lh_input_recognizer_init(lh_addr_of(recognizer), lh_null);
    lh_os_window_set_on_input(lh_addr_of(window), chain_sink, lh_addr_of(log));
    lh_os_window_set_recognizer(lh_addr_of(window), lh_addr_of(recognizer));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(down));
    const int seen = log.seen;
    lh_os_window_on_native_tick(lh_addr_of(window));
    lh_test_check_eq(test, log.seen, seen);
    lh_os_window_deinit(lh_addr_of(window));
}

/* A touch contact is not the mouse: the mask the window keeps for a lost capture is
   pointer 0's alone. */
lh_void
os_window_a_touch_contact_leaves_the_mouse_buttons_alone(lh_test_t *test)
{
    lh_os_window_t window = {0};
    const lh_u32_t primary = lh_input_button_to_mask(lh_input_button_primary);
    lh_input_event_t touch = {0};
    lh_input_event_t cancel = {0};

    lh_input_event_init_pointer(lh_addr_of(touch), lh_input_kind_pointer_down,
                                lh_input_device_kind_touch, 1U, lh_input_button_primary,
                                lh_input_coord_from_int(1), lh_input_coord_from_int(2), 0U);
    lh_input_event_set_buttons(lh_addr_of(touch), primary);
    lh_input_event_init_pointer(lh_addr_of(cancel), lh_input_kind_pointer_cancel,
                                lh_input_device_kind_touch, 1U, lh_input_button_none,
                                lh_input_coord_from_int(1), lh_input_coord_from_int(2), 0U);
    lh_os_window_init(lh_addr_of(window));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(touch));
    lh_test_check_eq(test, lh_os_window_get_pressed_buttons(lh_addr_of(window)), 0U);
    lh_input_event_t mouse =
        mouse_event(lh_input_kind_pointer_down, lh_input_button_primary, primary, 1, 2);
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(mouse));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(cancel));
    /* The cancel of a contact does not let go of the mouse. */
    lh_test_check_eq(test, lh_os_window_get_pressed_buttons(lh_addr_of(window)), primary);
    lh_os_window_deinit(lh_addr_of(window));
}

#if LH_LIBRARY_OPTION_OS_WINDOW
/* No on_tick: the window arms its timer for the recognizer's deadline by itself, and the
   long press arrives through the message pump alone. */
lh_void
os_window_a_long_press_comes_due_on_the_window_timer_alone(lh_test_t *test)
{
    if (!lh_test_has_display())
    {
        lh_test_skip(test, "no display to open a window on");
        return;
    }
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    lh_input_recognizer_t recognizer = {0};
    chain_log_t log = {0};
    lh_input_event_t down = {0};

    lh_os_app_init(lh_addr_of(app));
    lh_test_use_system(lh_addr_of(app));
    lh_os_window_init(lh_addr_of(window));
    lh_input_recognizer_init(lh_addr_of(recognizer), lh_null);
    lh_os_window_set_on_input(lh_addr_of(window), chain_sink, lh_addr_of(log));
    lh_os_window_set_recognizer(lh_addr_of(window), lh_addr_of(recognizer));
    lh_test_require_eq(
        test,
        lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "lh_test long press", 160, 120),
        lh_bool_true);
    lh_input_event_init_pointer(lh_addr_of(down), lh_input_kind_pointer_down,
                                lh_input_device_kind_touch, 1U, lh_input_button_primary,
                                lh_input_coord_from_int(10), lh_input_coord_from_int(10),
                                lh_os_tick_ms());
    lh_input_event_set_buttons(lh_addr_of(down), lh_input_button_to_mask(lh_input_button_primary));
    lh_os_window_on_native_input(lh_addr_of(window), lh_addr_of(down));
    lh_tick_t started = lh_os_tick_ms();
    while (log.long_presses == 0 && lh_tick_elapsed(started, lh_os_tick_ms()) < 3000U)
    {
        (lh_void) lh_os_system_window_pump_wait(50U);
    }
    /* A real window on a shared desktop: another one opening (a console, a parallel
       test) takes the focus, and a focus loss rightly cancels the press before its
       long press is due. That is the window doing its job, not the timer failing. */
    if (log.long_presses == 0 && log.focus_outs > 0)
    {
        lh_os_window_close(lh_addr_of(window));
        lh_os_app_deinit(lh_addr_of(app));
        lh_test_skip(test, "the window lost the focus, which cancels the press");
        return;
    }
    lh_test_check_eq(test, log.long_presses, 1);
    lh_os_window_close(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}
#endif

lh_void
os_window_zone_is_client_until_the_caller_says_otherwise(lh_test_t *test)
{
    lh_os_window_t window = {0};

    lh_os_window_init(lh_addr_of(window));
    /* No callback is the ordinary window: every point is the app's, which is what
       keeps a press reaching a listener instead of being swallowed as a caption. */
    lh_test_check_eq(test, lh_os_window_zone_at(lh_addr_of(window), 0, 0),
                     lh_os_window_zone_client);
    lh_test_check_eq(test, lh_os_window_zone_at(lh_addr_of(window), 400, 300),
                     lh_os_window_zone_client);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_zone_answers_with_the_callers_own_layout(lh_test_t *test)
{
    lh_os_window_t window = {0};
    zone_log_t log = {0, -1, -1, lh_os_window_zone_client, 36};

    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_on_zone(lh_addr_of(window), on_zone, lh_addr_of(log));

    lh_test_check_eq(test, lh_os_window_zone_at(lh_addr_of(window), 300, 18),
                     lh_os_window_zone_caption);
    lh_test_check_eq(test, log.count, 1);
    lh_test_check_eq(test, log.x, 300);
    lh_test_check_eq(test, log.y, 18);

    /* The button the caller drew on its own title bar: still its own, so a press
       there clicks it instead of moving the window. */
    lh_test_check_eq(test, lh_os_window_zone_at(lh_addr_of(window), 110, 10),
                     lh_os_window_zone_client);
    lh_test_check_eq(test, lh_os_window_zone_at(lh_addr_of(window), 110, 40),
                     lh_os_window_zone_client);
    lh_test_check_eq(test, lh_os_window_zone_at(lh_addr_of(window), 400, 300),
                     lh_os_window_zone_client);
    lh_test_check_eq(test, log.count, 4);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_a_window_starts_with_the_system_frame_and_square_corners(lh_test_t *test)
{
    lh_os_window_t window = {0};

    lh_os_window_init(lh_addr_of(window));
    /* Both default to what a window that says nothing wants: the OS frame, and no
       cut on its corners. Both are the application's asks, read by the backend when
       the window opens. */
    lh_test_check_eq(test, lh_os_window_get_frame(lh_addr_of(window)), lh_os_window_frame_system);
    lh_test_check_eq(test, lh_os_window_get_corner(lh_addr_of(window)), 0);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_corner_radius_is_kept_and_clamped_to_square(lh_test_t *test)
{
    lh_os_window_t window = {0};

    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_corner_radius(lh_addr_of(window), 14);
    lh_test_check_eq(test, lh_os_window_get_corner(lh_addr_of(window)), 14);
    /* A negative radius is not an error, it is square: the caller asking for nothing
       should not have to special-case the ask. */
    lh_os_window_set_corner_radius(lh_addr_of(window), -3);
    lh_test_check_eq(test, lh_os_window_get_corner(lh_addr_of(window)), 0);
    lh_os_window_set_corner_radius(lh_addr_of(window), 0);
    lh_test_check_eq(test, lh_os_window_get_corner(lh_addr_of(window)), 0);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_frame_and_zone_do_not_interfere(lh_test_t *test)
{
    lh_os_window_t window = {0};
    zone_log_t log = {0, -1, -1, lh_os_window_zone_client, 36};

    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_frame_v(lh_addr_of(window), lh_os_window_frame_own);
    /* Naming zones is what the caller's own frame has instead of an OS one: with a
       system frame the OS already moves and resizes the window, and the zones say
       nothing about that. */
    lh_os_window_set_on_zone(lh_addr_of(window), on_zone, lh_addr_of(log));

    lh_test_check_eq(test, lh_os_window_get_frame(lh_addr_of(window)), lh_os_window_frame_own);
    lh_test_check_eq(test, lh_os_window_zone_at(lh_addr_of(window), 300, 18),
                     lh_os_window_zone_caption);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_a_resize_reports_the_client_and_the_maximized_state(lh_test_t *test)
{
    lh_os_window_t window = {0};
    resize_log_t log = {0, -1, -1};

    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_on_resize(lh_addr_of(window), on_resize, lh_addr_of(log));

    lh_os_window_on_native_resize(lh_addr_of(window), 2560, 1440, lh_bool_true);
    lh_test_check_eq(test, log.count, 1);
    lh_test_check_eq(test, log.width, 2560);
    lh_test_check_eq(test, log.height, 1440);
    lh_test_check_eq(test, lh_os_window_is_maximized(lh_addr_of(window)), lh_bool_true);

    lh_os_window_on_native_resize(lh_addr_of(window), 800, 600, lh_bool_false);
    lh_test_check_eq(test, log.count, 2);
    lh_test_check_eq(test, lh_os_window_is_maximized(lh_addr_of(window)), lh_bool_false);
    lh_os_window_deinit(lh_addr_of(window));
}

/* The message that makes a window appear carries the size before creation has
   applied the one it was created with, and a minimized window really does have no
   client at all. Neither is a size to lay out for: an app that laid out for one puts
   every entity at the origin or off it — a title bar 0 wide is invisible. The
   maximized flag is a state, not a size, so it is still recorded. */
lh_void
os_window_an_empty_client_is_not_a_size_to_lay_out_for(lh_test_t *test)
{
    lh_os_window_t window = {0};
    resize_log_t log = {0, -1, -1};

    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_on_resize(lh_addr_of(window), on_resize, lh_addr_of(log));

    lh_os_window_on_native_resize(lh_addr_of(window), 0, 0, lh_bool_false);
    lh_test_check_eq(test, log.count, 0);
    lh_os_window_on_native_resize(lh_addr_of(window), 800, 0, lh_bool_false);
    lh_test_check_eq(test, log.count, 0);
    lh_os_window_on_native_resize(lh_addr_of(window), 0, 600, lh_bool_false);
    lh_test_check_eq(test, log.count, 0);
    lh_os_window_on_native_resize(lh_addr_of(window), -800, -600, lh_bool_false);
    lh_test_check_eq(test, log.count, 0);

    /* Minimizing a maximized window is the same message with nothing to draw into,
       and the state still has to change: the app asks it to draw the right glyph. */
    lh_os_window_on_native_resize(lh_addr_of(window), 2560, 1440, lh_bool_true);
    lh_os_window_on_native_resize(lh_addr_of(window), 0, 0, lh_bool_false);
    lh_test_check_eq(test, lh_os_window_is_maximized(lh_addr_of(window)), lh_bool_false);
    lh_test_check_eq(test, log.count, 1);

    /* The next real size is the one the app lays out for. */
    lh_os_window_on_native_resize(lh_addr_of(window), 800, 600, lh_bool_false);
    lh_test_check_eq(test, log.count, 2);
    lh_test_check_eq(test, log.width, 800);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_a_window_without_a_resize_callback_still_keeps_its_state(lh_test_t *test)
{
    lh_os_window_t window = {0};

    lh_os_window_init(lh_addr_of(window));
    lh_os_window_on_native_resize(lh_addr_of(window), 0, 0, lh_bool_true);
    lh_test_check_eq(test, lh_os_window_is_maximized(lh_addr_of(window)), lh_bool_true);
    lh_os_window_deinit(lh_addr_of(window));
}

lh_void
os_window_a_window_opens_where_the_window_system_wants_by_default(lh_test_t *test)
{
    lh_os_window_t window = {0};

    lh_os_window_init(lh_addr_of(window));
    /* Saying nothing is a choice too: the window system's own placement, which is
       not the middle of the screen. */
    lh_test_check_eq(test, lh_os_window_get_placement(lh_addr_of(window)),
                     lh_os_window_placement_default);
    lh_os_window_set_placement_v(lh_addr_of(window), lh_os_window_placement_center);
    lh_test_check_eq(test, lh_os_window_get_placement(lh_addr_of(window)),
                     lh_os_window_placement_center);
    lh_os_window_deinit(lh_addr_of(window));
}

#if LH_LIBRARY_OPTION_OS_WINDOW
lh_void
os_window_a_centred_window_centres_on_what_the_system_left_usable(lh_test_t *test)
{
    if (!lh_test_has_display())
    {
        lh_test_skip(test, "no display to open a window on");
        return;
    }
    lh_os_app_t app = {0};
    lh_os_window_t plain = {0};
    lh_os_window_t small = {0};
    lh_os_window_t large = {0};
    int plain_x = 0;
    int plain_y = 0;
    int small_x = 0;
    int small_y = 0;
    int small_width = 0;
    int small_height = 0;
    int large_x = 0;
    int large_y = 0;
    int large_width = 0;
    int large_height = 0;

    lh_os_app_init(lh_addr_of(app));
    lh_test_use_system(lh_addr_of(app));

    /* The same window three ways. The work area — the monitor without the taskbar
       and any docked app bars — is what "centred" is measured against, and there
       is no call that asks what it is, so this checks the two things that hold
       whatever that area turns out to be on this machine. */
    lh_os_window_init(lh_addr_of(plain));
    lh_os_window_set_frame_v(lh_addr_of(plain), lh_os_window_frame_own);
    lh_test_require_eq(
        test, lh_os_window_open(lh_addr_of(app), lh_addr_of(plain), "lh-test-plain", 320, 200),
        lh_bool_true);
    lh_test_require_eq(
        test,
        lh_os_window_get_position(lh_addr_of(plain), lh_addr_of(plain_x), lh_addr_of(plain_y)),
        lh_bool_true);
    lh_os_window_close(lh_addr_of(plain));

    lh_os_window_init(lh_addr_of(small));
    lh_os_window_set_frame_v(lh_addr_of(small), lh_os_window_frame_own);
    lh_os_window_set_placement_v(lh_addr_of(small), lh_os_window_placement_center);
    lh_test_require_eq(
        test, lh_os_window_open(lh_addr_of(app), lh_addr_of(small), "lh-test-centred", 320, 200),
        lh_bool_true);
    lh_test_require_eq(
        test,
        lh_os_window_get_position(lh_addr_of(small), lh_addr_of(small_x), lh_addr_of(small_y)),
        lh_bool_true);
    lh_test_require_eq(test,
                       lh_os_window_get_client_size(lh_addr_of(small), lh_addr_of(small_width),
                                                    lh_addr_of(small_height)),
                       lh_bool_true);
    lh_os_window_close(lh_addr_of(small));

    lh_os_window_init(lh_addr_of(large));
    lh_os_window_set_frame_v(lh_addr_of(large), lh_os_window_frame_own);
    lh_os_window_set_placement_v(lh_addr_of(large), lh_os_window_placement_center);
    lh_test_require_eq(
        test, lh_os_window_open(lh_addr_of(app), lh_addr_of(large), "lh-test-centred2", 500, 300),
        lh_bool_true);
    lh_test_require_eq(
        test,
        lh_os_window_get_position(lh_addr_of(large), lh_addr_of(large_x), lh_addr_of(large_y)),
        lh_bool_true);
    lh_test_require_eq(test,
                       lh_os_window_get_client_size(lh_addr_of(large), lh_addr_of(large_width),
                                                    lh_addr_of(large_height)),
                       lh_bool_true);

    /* The window system's own answer is a cascade from the corner, which is not
       the middle of anything, so moving off it is what says the placement was read
       at creation rather than ignored. */
    lh_test_check(test, small_x != plain_x || small_y != plain_y);

    /* Two centred windows of different sizes share one centre — left plus right
       edges twice, so no rounding hides a pixel — and that holds whichever area was
       centred on, which is why this does not need to know what it was. */
    lh_test_check_eq(test, small_x * 2 + small_width, large_x * 2 + large_width);
    lh_test_check_eq(test, small_y * 2 + small_height, large_y * 2 + large_height);

    lh_os_window_close(lh_addr_of(large));
    lh_os_app_deinit(lh_addr_of(app));
}
#endif

#if LH_LIBRARY_OPTION_OS_WINDOW
lh_void
os_window_a_window_bigger_than_the_screen_keeps_its_title_reachable(lh_test_t *test)
{
    if (!lh_test_has_display())
    {
        lh_test_skip(test, "no display to open a window on");
        return;
    }
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};
    int x = 0;
    int y = 0;

    lh_os_app_init(lh_addr_of(app));
    lh_test_use_system(lh_addr_of(app));
    lh_os_window_init(lh_addr_of(window));
    lh_os_window_set_frame_v(lh_addr_of(window), lh_os_window_frame_own);
    lh_os_window_set_placement_v(lh_addr_of(window), lh_os_window_placement_center);
    /* Far wider and taller than any desktop, so the centred corner would be well
       off the screen and the title bar with it. */
    lh_test_require_eq(
        test, lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "lh-test-huge", 20000, 20000),
        lh_bool_true);
    lh_test_require_eq(test,
                       lh_os_window_get_position(lh_addr_of(window), lh_addr_of(x), lh_addr_of(y)),
                       lh_bool_true);

    /* Not resized — the size asked for is the size asked for — but the corner lands
       on the work area, so the window is still a window the user can move. */
    lh_test_check_ge(test, x, 0);
    lh_test_check_ge(test, y, 0);
    lh_test_check_lt(test, x, 20000);
    lh_test_check_lt(test, y, 20000);

    lh_os_window_close(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}
#endif

struct window_attr_mock
{
    int open_count;
    int close_count;
    lh_test_string_t title;
    lh_os_window_cursor_t cursor;
    int cursor_calls;
    int min_w;
    int min_h;
    int min_calls;
    lh_float_t scale;
    int invalidate_calls;
    int paint_calls;
    int drop_calls;
    lh_test_string_t dropped_first;
};

typedef struct window_attr_mock window_attr_mock_t;

lh_bool_t
attr_mock_open(lh_ptr context, lh_os_window_t *window, const lh_char_t *title, int w, int h,
               lh_os_window_t *owner)
{
    LH_ATTRIBUTE_UNUSED(title);
    LH_ATTRIBUTE_UNUSED(w);
    LH_ATTRIBUTE_UNUSED(h);
    LH_ATTRIBUTE_UNUSED(owner);
    window_attr_mock_t *m = (window_attr_mock_t *)context;
    m->open_count++;
    lh_os_window_set_native(window, context);
    return lh_bool_true;
}

lh_void
attr_mock_close(lh_ptr context, lh_os_window_t *window)
{
    window_attr_mock_t *m = (window_attr_mock_t *)context;
    m->close_count++;
    lh_os_window_set_native(window, lh_null);
}

lh_tick_t
attr_mock_now(lh_ptr context)
{
    LH_ATTRIBUTE_UNUSED(context);
    return 1U;
}

lh_void
attr_mock_set_title(lh_ptr context, lh_os_window_t *window, const lh_char_t *title)
{
    LH_ATTRIBUTE_UNUSED(window);
    window_attr_mock_t *m = (window_attr_mock_t *)context;
    m->title = lh_test_string_from(title);
}

lh_void
attr_mock_set_cursor(lh_ptr context, lh_os_window_t *window, lh_os_window_cursor_t cursor)
{
    LH_ATTRIBUTE_UNUSED(window);
    window_attr_mock_t *m = (window_attr_mock_t *)context;
    m->cursor = cursor;
    m->cursor_calls++;
}

lh_void
attr_mock_set_min_size(lh_ptr context, lh_os_window_t *window, int min_width, int min_height)
{
    LH_ATTRIBUTE_UNUSED(window);
    window_attr_mock_t *m = (window_attr_mock_t *)context;
    m->min_w = min_width;
    m->min_h = min_height;
    m->min_calls++;
}

lh_float_t
attr_mock_get_scale(lh_ptr context, const lh_os_window_t *window)
{
    LH_ATTRIBUTE_UNUSED(window);
    const window_attr_mock_t *m = (const window_attr_mock_t *)context;
    return m->scale;
}

lh_void
attr_mock_invalidate(lh_ptr context, lh_os_window_t *window)
{
    LH_ATTRIBUTE_UNUSED(window);
    window_attr_mock_t *m = (window_attr_mock_t *)context;
    m->invalidate_calls++;
}

lh_void
attr_mock_on_paint(lh_os_window_t *window, lh_ptr context)
{
    LH_ATTRIBUTE_UNUSED(window);
    window_attr_mock_t *m = (window_attr_mock_t *)context;
    m->paint_calls++;
}

lh_void
attr_mock_on_drop_files(lh_os_window_t *window, const lh_str_view_t *paths, lh_usize_t count,
                        lh_ptr context)
{
    LH_ATTRIBUTE_UNUSED(window);
    window_attr_mock_t *m = (window_attr_mock_t *)context;
    m->drop_calls++;
    if (count > 0U)
    {
        m->dropped_first = lh_test_string_from_bytes(lh_str_view_get_data(lh_addr_of(paths[0])),
                                                     lh_str_view_get_size(lh_addr_of(paths[0])));
    }
}

lh_void
os_window_window_attributes_default_and_delegate_through_backend_slots(lh_test_t *test)
{
    window_attr_mock_t mock = {0};
    mock.scale = 2.0f;
    lh_os_app_t app = {0};
    lh_os_app_backend_t app_backend = {0};
    lh_os_window_backend_t win_backend = {0};
    lh_os_window_t window = {0};

    lh_os_window_backend_init(lh_addr_of(win_backend));
    lh_os_window_backend_set_open(lh_addr_of(win_backend), attr_mock_open);
    lh_os_window_backend_set_close(lh_addr_of(win_backend), attr_mock_close);
    lh_os_window_backend_set_now(lh_addr_of(win_backend), attr_mock_now);

    lh_os_app_init(lh_addr_of(app));
    lh_os_app_install_backend(lh_addr_of(app), lh_addr_of(app_backend), lh_null);
    lh_os_app_install_window_backend(lh_addr_of(app), lh_addr_of(win_backend), lh_addr_of(mock));
    lh_os_window_init(lh_addr_of(window));

    lh_test_check_float_eq(test, lh_os_window_get_scale(lh_addr_of(window)), 1.0f);

    lh_os_window_backend_set_set_title(lh_addr_of(win_backend), attr_mock_set_title);
    lh_os_window_backend_set_set_cursor(lh_addr_of(win_backend), attr_mock_set_cursor);
    lh_os_window_backend_set_set_min_size(lh_addr_of(win_backend), attr_mock_set_min_size);
    lh_os_window_backend_set_get_scale(lh_addr_of(win_backend), attr_mock_get_scale);
    lh_os_window_backend_set_invalidate(lh_addr_of(win_backend), attr_mock_invalidate);

    lh_test_require_eq(test,
                       lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "init", 640, 480),
                       lh_bool_true);
    lh_test_check_eq(test, lh_os_window_on_native_paint(lh_addr_of(window)), lh_bool_false);

    lh_os_window_set_on_paint(lh_addr_of(window), attr_mock_on_paint, lh_addr_of(mock));
    lh_os_window_set_on_drop_files(lh_addr_of(window), attr_mock_on_drop_files, lh_addr_of(mock));
    lh_os_window_invalidate(lh_addr_of(window));
    lh_test_check_eq(test, lh_os_window_on_native_paint(lh_addr_of(window)), lh_bool_true);

    const lh_str_view_t drop_view = lh_str_view_lit("/tmp/dropped.md");
    lh_os_window_on_native_drop_files(lh_addr_of(window), lh_addr_of(drop_view), 1U);

    lh_test_check_eq(test, mock.invalidate_calls, 1);
    lh_test_check_eq(test, mock.paint_calls, 1);
    lh_test_check_eq(test, mock.drop_calls, 1);
    lh_test_check_string_eq(test, mock.dropped_first, "/tmp/dropped.md");
    lh_os_window_set_title(lh_addr_of(window), "Satz - notes.md");
    lh_os_window_set_cursor(lh_addr_of(window), lh_os_window_cursor_text);
    lh_os_window_set_min_size(lh_addr_of(window), 320, 240);
    lh_os_window_set_min_size(lh_addr_of(window), -1, 100);

    lh_test_check_string_eq(test, mock.title, "Satz - notes.md");
    lh_test_check_eq(test, mock.cursor, lh_os_window_cursor_text);
    lh_test_check_eq(test, mock.cursor_calls, 1);
    lh_test_check_eq(test, mock.min_w, 320);
    lh_test_check_eq(test, mock.min_h, 240);
    lh_test_check_eq(test, mock.min_calls, 1);
    lh_test_check_float_eq(test, lh_os_window_get_scale(lh_addr_of(window)), 2.0f);

    lh_os_window_close(lh_addr_of(window));
    lh_test_check_float_eq(test, lh_os_window_get_scale(lh_addr_of(window)), 1.0f);
    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}

#if LH_LIBRARY_OPTION_OS_WINDOW
lh_void
os_window_system_window_supports_title_cursor_min_size_and_scale(lh_test_t *test)
{
    if (!lh_test_has_display())
    {
        lh_test_skip(test, "no display to open a window on");
        return;
    }
    lh_os_app_t app = {0};
    lh_os_window_t window = {0};

    lh_os_app_init(lh_addr_of(app));
    lh_test_use_system(lh_addr_of(app));
    lh_os_window_init(lh_addr_of(window));
    lh_test_require_eq(
        test, lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "lh-test-attr", 360, 240),
        lh_bool_true);

    lh_os_window_set_title(lh_addr_of(window), "lh-test-attr-updated");
    lh_os_window_set_cursor(lh_addr_of(window), lh_os_window_cursor_text);
    lh_os_window_set_cursor(lh_addr_of(window), lh_os_window_cursor_pointer);
    lh_os_window_set_cursor(lh_addr_of(window), lh_os_window_cursor_default);
    lh_os_window_set_min_size(lh_addr_of(window), 240, 180);
    lh_os_window_invalidate(lh_addr_of(window));
    lh_test_check_real_ge(test, lh_os_window_get_scale(lh_addr_of(window)), 1.0f);

    lh_os_window_close(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
}
#endif

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_window, a_window_starts_with_no_place),
    lh_test_entry_of(os_window, the_place_is_what_the_application_says),
    lh_test_entry_of(os_window, a_size_change_is_told_to_the_application),
    lh_test_entry_of(os_window, a_window_belongs_to_nobody_until_the_application_takes_it),
    lh_test_entry_of(os_window, a_window_opens_on_the_backend_its_application_installed),
    lh_test_entry_of(os_window, a_backend_that_cannot_open_leaves_the_window_closed),
    lh_test_entry_of(os_window, what_is_asked_of_an_open_window_reaches_the_backend),
    lh_test_entry_of(os_window, a_backend_without_a_slot_is_not_asked),
    lh_test_entry_of(os_window, translucency_is_asked_for_before_the_window_opens),
    lh_test_entry_of(os_window, an_application_without_a_window_backend_cannot_open_one),
    lh_test_entry_of(os_window, closing_goes_through_the_backend_and_quits_with_the_main_window),
    lh_test_entry_of(os_window, a_close_the_backend_reports_is_not_an_api_close),
    lh_test_entry_of(os_window, the_application_answers_whether_a_user_may_close),
    lh_test_entry_of(os_window, a_close_of_the_application_does_not_ask),
    lh_test_entry_of(os_window, a_modal_child_takes_its_parents_backend_and_disables_it),
    lh_test_entry_of(os_window, the_tick_period_reaches_the_backends_timer),
    lh_test_entry_of(os_window, the_size_and_position_fall_back_to_the_place),
#if LH_LIBRARY_OPTION_OS_WINDOW
    lh_test_entry_of(os_window, top_level_open_close_api),
    lh_test_entry_of(os_window, a_real_translucent_window_takes_pixels_and_what_is_asked_of_it),
    lh_test_entry_of(os_window, second_top_level_is_not_main),
    lh_test_entry_of(os_window, modal_child_links_and_closes),
    lh_test_entry_of(os_window, close_parent_closes_modal_child),
#endif /* LH_LIBRARY_OPTION_OS_WINDOW */
    lh_test_entry_of(os_window, on_native_input_reaches_the_sink_as_it_came),
    lh_test_entry_of(os_window, an_event_with_no_sink_is_dropped),
    lh_test_entry_of(os_window, pressed_buttons_follow_the_pointer_events),
    lh_test_entry_of(os_window, a_cancel_or_a_focus_loss_lets_every_button_go),
    lh_test_entry_of(os_window, a_key_event_leaves_the_buttons_alone),
    lh_test_entry_of(os_window, a_recognizer_puts_the_gestures_after_each_event),
    lh_test_entry_of(os_window, a_focus_loss_reaches_the_recognizer_and_cancels_its_pointers),
    lh_test_entry_of(os_window, a_recognizer_without_a_sink_is_left_alone),
    lh_test_entry_of(os_window, a_tick_updates_the_recognizer_at_the_backends_time),
    lh_test_entry_of(os_window, a_window_without_a_backend_does_not_update_its_recognizer),
    lh_test_entry_of(os_window, a_touch_contact_leaves_the_mouse_buttons_alone),
#if LH_LIBRARY_OPTION_OS_WINDOW
    lh_test_entry_of(os_window, a_long_press_comes_due_on_the_window_timer_alone),
#endif /* LH_LIBRARY_OPTION_OS_WINDOW */
    lh_test_entry_of(os_window, zone_is_client_until_the_caller_says_otherwise),
    lh_test_entry_of(os_window, zone_answers_with_the_callers_own_layout),
    lh_test_entry_of(os_window, a_window_starts_with_the_system_frame_and_square_corners),
    lh_test_entry_of(os_window, corner_radius_is_kept_and_clamped_to_square),
    lh_test_entry_of(os_window, frame_and_zone_do_not_interfere),
    lh_test_entry_of(os_window, a_resize_reports_the_client_and_the_maximized_state),
    lh_test_entry_of(os_window, an_empty_client_is_not_a_size_to_lay_out_for),
    lh_test_entry_of(os_window, a_window_without_a_resize_callback_still_keeps_its_state),
    lh_test_entry_of(os_window, a_window_opens_where_the_window_system_wants_by_default),
#if LH_LIBRARY_OPTION_OS_WINDOW
    lh_test_entry_of(os_window, a_centred_window_centres_on_what_the_system_left_usable),
    lh_test_entry_of(os_window, a_window_bigger_than_the_screen_keeps_its_title_reachable),
#endif /* LH_LIBRARY_OPTION_OS_WINDOW */
    lh_test_entry_of(os_window, window_attributes_default_and_delegate_through_backend_slots),
#if LH_LIBRARY_OPTION_OS_WINDOW
    lh_test_entry_of(os_window, system_window_supports_title_cursor_min_size_and_scale),
#endif /* LH_LIBRARY_OPTION_OS_WINDOW */
};

const lh_test_list_t lh_os_window_tests = lh_test_list_initializer(entries);
