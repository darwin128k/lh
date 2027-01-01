/**
 * @file app.c
 * @brief Tests for `lh/os/app.h` — the portable half: the step and the quit flag.
 *
 * The application is what the window side of the tree sits on, and it is the
 * half that works without an operating system: a step, the timers it fires,
 * and a flag. What is checked here is that the step reaches the call it was
 * given with the state it was given, and that quitting is a flag and not a
 * call into a platform.
 */

#include <lh/os/app.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

/** What the step heard. */
struct heard
{
    lh_u32_t calls;
    lh_ptr user;
};

typedef struct heard heard_t;

lh_void
on_step(lh_ptr user)
{
    heard_t *h = lh_ptr_rcast(heard_t, user);

    ++h->calls;
    h->user = user;
}

lh_void
os_app_a_new_app_is_empty_and_does_not_quit(lh_test_t *test)
{
    lh_os_app_t app;

    lh_os_app_init(lh_addr_of(app));

    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_false);
    lh_test_check(test, lh_os_app_get_step_fn(lh_addr_of(app)) == lh_null);
    lh_test_check_eq(test, lh_os_app_get_step_context(lh_addr_of(app)), lh_null);
}

lh_void
os_app_the_step_calls_what_it_was_given(lh_test_t *test)
{
    lh_os_app_t app;
    heard_t h = {0u, lh_null};

    lh_os_app_init(lh_addr_of(app));
    lh_os_app_set_step_fn(lh_addr_of(app), on_step);
    lh_os_app_set_step_context(lh_addr_of(app), lh_addr_of(h));

    lh_os_app_step(lh_addr_of(app), 100u);

    lh_test_check_eq(test, h.calls, 1u);
    lh_test_check_eq(test, h.user, lh_addr_of(h));
}

lh_void
os_app_an_app_without_a_step_says_nothing(lh_test_t *test)
{
    lh_os_app_t app;

    lh_os_app_init(lh_addr_of(app));
    lh_os_app_step(lh_addr_of(app), 100u);

    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_false);
}

lh_void
os_app_quitting_is_a_flag(lh_test_t *test)
{
    lh_os_app_t app;

    lh_os_app_init(lh_addr_of(app));
    lh_os_app_quit(lh_addr_of(app));

    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_true);

    lh_os_app_set_quit(lh_addr_of(app), lh_bool_false);
    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_false);
}

/* -- The loop on a backend of the test's own ------------------------------- */

/* A loop backend that is not a system: a clock the test moves, a wait that counts and
   says "quit" after a number of turns, and a wake that is recorded. */
struct fake_loop
{
    lh_os_app_backend_t table;
    lh_tick_t now;
    int waits;
    int quit_after;
    lh_tick_t last_timeout;
    int wakes;
    heard_t steps;
};

typedef struct fake_loop fake_loop_t;

lh_tick_t
loop_now(lh_ptr context)
{
    return ((fake_loop_t *)context)->now;
}

lh_bool_t
loop_wait(lh_ptr context, lh_tick_t timeout)
{
    fake_loop_t *loop = (fake_loop_t *)context;

    loop->waits++;
    loop->last_timeout = timeout;
    loop->now += 10U;
    return lh_cast_static(lh_bool_t, loop->waits >= loop->quit_after);
}

lh_void
loop_wake(lh_ptr context)
{
    ((fake_loop_t *)context)->wakes++;
}

lh_void
loop_step(lh_ptr user)
{
    ((heard_t *)user)->calls++;
}

lh_void
fake_loop(lh_os_app_t *app, fake_loop_t *loop)
{
    lh_os_app_backend_init(lh_addr_of(loop->table));
    lh_os_app_backend_set_now(lh_addr_of(loop->table), loop_now);
    lh_os_app_backend_set_wait(lh_addr_of(loop->table), loop_wait);
    lh_os_app_backend_set_wake(lh_addr_of(loop->table), loop_wake);
    lh_os_app_init(app);
    lh_os_app_install_backend(app, lh_addr_of(loop->table), loop);
}

lh_void
os_app_a_new_app_has_no_backends(lh_test_t *test)
{
    lh_os_app_t app;

    lh_os_app_init(lh_addr_of(app));
    lh_test_check_eq(test, lh_os_app_get_backend(lh_addr_of(app)), lh_null);
    lh_test_check_eq(test, lh_os_app_get_window_backend(lh_addr_of(app)), lh_null);
    lh_test_check_eq(test, lh_os_app_get_window(lh_addr_of(app)), lh_null);
    lh_os_app_deinit(lh_addr_of(app));
}

/* The loop is the step and a wait, turn after turn, until the backend says quit. */
lh_void
os_app_run_steps_and_waits_until_the_backend_says_quit(lh_test_t *test)
{
    fake_loop_t loop = {0};
    lh_os_app_t app;

    fake_loop(lh_addr_of(app), lh_addr_of(loop));
    loop.quit_after = 3;
    lh_os_app_set_step_fn(lh_addr_of(app), loop_step);
    lh_os_app_set_step_context(lh_addr_of(app), lh_addr_of(loop.steps));

    lh_os_app_run(lh_addr_of(app));

    lh_test_check_eq(test, loop.waits, 3);
    lh_test_check_eq(test, loop.steps.calls, 3u);
    lh_test_check_eq(test, lh_os_app_is_quit(lh_addr_of(app)), lh_bool_true);
    lh_os_app_deinit(lh_addr_of(app));
}

/* A step that quits ends the loop before another wait. */
lh_void
quitting_step(lh_ptr user)
{
    lh_os_app_quit((lh_os_app_t *)user);
}

lh_void
os_app_a_step_that_quits_ends_the_loop_and_wakes_the_backend(lh_test_t *test)
{
    fake_loop_t loop = {0};
    lh_os_app_t app;

    fake_loop(lh_addr_of(app), lh_addr_of(loop));
    loop.quit_after = 100;
    lh_os_app_set_step_fn(lh_addr_of(app), quitting_step);
    lh_os_app_set_step_context(lh_addr_of(app), lh_addr_of(app));

    lh_os_app_run(lh_addr_of(app));

    lh_test_check_eq(test, loop.waits, 0);
    lh_test_check_eq(test, loop.wakes, 1);
    lh_os_app_deinit(lh_addr_of(app));
}

lh_void
os_app_an_app_without_a_loop_backend_cannot_run(lh_test_t *test)
{
    lh_os_app_t app;

    lh_os_app_init(lh_addr_of(app));
    lh_test_check_death(test, lh_os_app_run(lh_addr_of(app)));
}

/* An application that lives in windows stops when the last one is gone; one without a
   window backend — a remote that only reads its buttons — runs until it quits. */
lh_void
os_app_running_needs_a_window_only_where_there_are_windows(lh_test_t *test)
{
    lh_os_app_t app;
    lh_os_window_backend_t windows;

    lh_os_app_init(lh_addr_of(app));
    lh_test_check_eq(test, lh_os_app_is_running(lh_addr_of(app)), lh_bool_true);

    lh_os_window_backend_init(lh_addr_of(windows));
    lh_os_app_install_window_backend(lh_addr_of(app), lh_addr_of(windows), lh_null);
    lh_test_check_eq(test, lh_os_app_is_running(lh_addr_of(app)), lh_bool_false);

    lh_os_app_install_window_backend(lh_addr_of(app), lh_null, lh_null);
    lh_os_app_quit(lh_addr_of(app));
    lh_test_check_eq(test, lh_os_app_is_running(lh_addr_of(app)), lh_bool_false);
    lh_os_app_deinit(lh_addr_of(app));
}

/* -- The work area --------------------------------------------------------- */

lh_bool_t
area_known(lh_ptr context, lh_math_rect_t *area)
{
    lh_ptr_deref(area) = lh_ptr_deref((lh_math_rect_t *)context);
    return lh_bool_true;
}

lh_void
os_app_the_work_area_is_the_window_backends_answer(lh_test_t *test)
{
    lh_os_app_t app = {0};
    lh_os_window_backend_t table;
    lh_math_rect_t want;
    lh_math_rect_t area;

    lh_math_rect_init(lh_addr_of(want), 10, 20, 1900, 1000);
    lh_math_rect_init(lh_addr_of(area), 1, 2, 3, 4);
    lh_os_app_init(lh_addr_of(app));
    /* No window backend. */
    lh_test_check_eq(test, lh_os_app_try_get_work_area(lh_addr_of(app), lh_addr_of(area)),
                     lh_bool_false);
    lh_os_window_backend_init(lh_addr_of(table));
    lh_os_app_install_window_backend(lh_addr_of(app), lh_addr_of(table), lh_addr_of(want));
    /* No slot. */
    lh_test_check_eq(test, lh_os_app_try_get_work_area(lh_addr_of(app), lh_addr_of(area)),
                     lh_bool_false);
    /* Left alone on failure. */
    lh_test_check_eq(test, lh_math_rect_get_width(lh_addr_of(area)), 3);
    lh_os_window_backend_set_get_work_area(lh_addr_of(table), area_known);
    lh_test_require_eq(test, lh_os_app_try_get_work_area(lh_addr_of(app), lh_addr_of(area)),
                       lh_bool_true);
    lh_test_check_eq(test, lh_math_rect_equals(lh_addr_of(area), lh_addr_of(want)), lh_bool_true);
    lh_os_app_deinit(lh_addr_of(app));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_app, a_new_app_is_empty_and_does_not_quit),
    lh_test_entry_of(os_app, the_step_calls_what_it_was_given),
    lh_test_entry_of(os_app, an_app_without_a_step_says_nothing),
    lh_test_entry_of(os_app, quitting_is_a_flag),
    lh_test_entry_of(os_app, a_new_app_has_no_backends),
    lh_test_entry_of(os_app, run_steps_and_waits_until_the_backend_says_quit),
    lh_test_entry_of(os_app, a_step_that_quits_ends_the_loop_and_wakes_the_backend),
    lh_test_entry_of(os_app, an_app_without_a_loop_backend_cannot_run),
    lh_test_entry_of(os_app, running_needs_a_window_only_where_there_are_windows),
    lh_test_entry_of(os_app, the_work_area_is_the_window_backends_answer),
};

const lh_test_list_t lh_os_app_tests = lh_test_list_initializer(entries);
