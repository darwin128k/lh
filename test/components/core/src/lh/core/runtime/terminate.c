#include <lh/config.h>
#include <lh/core/runtime/terminate.h>
#include <lh/core/runtime/terminate/handler/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/thread.h>

/* A stand-in compared by address; no test calls it. */
lh_void
test_terminate_b(lh_self_ptr self)
{
    (lh_void) self;
}

lh_void
look_up_call_cb(lh_ptr context)
{
    lh_runtime_terminate_cb *seen = context;

    *seen = lh_runtime_terminate_handler_get_call_cb(lh_runtime_terminate_get());
}

/* The call a fresh thread finds in its own handler. */
lh_runtime_terminate_cb
call_cb_on_new_thread(lh_void)
{
    lh_runtime_terminate_cb seen = lh_null;

    lh_test_thread_run(look_up_call_cb, &seen);
    return seen;
}

lh_void
runtime_terminate_unless_returns_when_the_invariant_holds(lh_test_t *test)
{
    lh_runtime_terminate_unless(lh_bool_true);
}

lh_void
runtime_terminate_get_is_the_same_object_read_only(lh_test_t *test)
{
    lh_test_check_eq(test, lh_runtime_terminate_get(), lh_runtime_terminate_get_mut());
}

/* One object for the whole program: a change on one thread is seen on all. */
lh_void
runtime_terminate_get_mut_is_one_handler_for_every_thread(lh_test_t *test)
{
    lh_runtime_terminate_handler_t saved;
    lh_runtime_terminate_handler_assign(&saved, lh_runtime_terminate_get());
    lh_runtime_terminate_handler_set_call_cb(lh_runtime_terminate_get_mut(), test_terminate_b);
    lh_test_check_eq(test, call_cb_on_new_thread(), test_terminate_b);
    lh_runtime_terminate_handler_assign(lh_runtime_terminate_get_mut(), &saved);
}

lh_void
runtime_terminate_death_unless_terminates_when_the_invariant_breaks(lh_test_t *test)
{
    lh_test_check_death(test, lh_runtime_terminate_unless(lh_bool_false));
}

/* With no call installed the process still stops: a compiler trap. */
lh_void
terminate_with_an_empty_handler(lh_void)
{
    lh_runtime_terminate_handler_set_call_cb(lh_runtime_terminate_get_mut(), lh_null);
    lh_runtime_terminate();
}

lh_void
runtime_terminate_death_an_empty_handler_traps(lh_test_t *test)
{
    lh_test_check_death(test, terminate_with_an_empty_handler());
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(runtime_terminate, unless_returns_when_the_invariant_holds),
    lh_test_entry_of(runtime_terminate_get, is_the_same_object_read_only),
    lh_test_entry_of(runtime_terminate_get_mut, is_one_handler_for_every_thread),
    lh_test_entry_of(runtime_terminate_death, unless_terminates_when_the_invariant_breaks),
    lh_test_entry_of(runtime_terminate_death, an_empty_handler_traps),
};

const lh_test_list_t lh_core_runtime_terminate_tests = lh_test_list_initializer(entries);
