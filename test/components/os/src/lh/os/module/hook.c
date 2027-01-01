#include <lh/core/attribute/unused.h>
#include <lh/os/module/hook.h>
#include <lh/os/thread.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* What the chain did with the call: the order the handlers ran in. */
struct trace
{
    lh_test_string_t order;
};

typedef struct trace trace_t;

/* A handler that writes its letter (its context) and goes on. */
lh_bool_t
pass(lh_ptr context, lh_ptr call)
{
    lh_test_string_append_char(&((trace_t *)call)->order, *(const lh_char_t *)context);
    return lh_bool_true;
}

/* A handler that writes its letter and stops the chain. */
lh_bool_t
stop(lh_ptr context, lh_ptr call)
{
    lh_test_string_append_char(&((trace_t *)call)->order, *(const lh_char_t *)context);
    return lh_bool_false;
}

/* A handler that overruns the test's budget of 50 ms four times over, then stops. */
lh_bool_t
slow(lh_ptr context, lh_ptr call)
{
    lh_test_string_append_char(&((trace_t *)call)->order, *(const lh_char_t *)context);
    LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(200U));
    return lh_bool_false;
}

static char a = 'a';
static char b = 'b';
static char c = 'c';

lh_void
lh_os_module_hook_last_added_runs_first(lh_test_t *test)
{
    const lh_char_t *stopped_by = "x";
    lh_bool_t overran = lh_bool_true;
    int owner = 0;

    lh_os_module_hook_t hook;
    lh_os_module_hook_init(&hook);
    lh_test_require(test, lh_os_module_hook_try_add(&hook, &owner, "A", pass, &a));
    lh_test_require(test, lh_os_module_hook_try_add(&hook, &owner, "B", pass, &b));
    trace_t call = {0};

    lh_test_check(test, lh_os_module_hook_call(&hook, &call, 0U, &stopped_by, &overran));
    lh_test_check_string_eq(test, call.order, "ba");
    lh_test_check_eq(test, stopped_by, lh_null);
    lh_test_check(test, !overran);
}

lh_void
lh_os_module_hook_a_handler_stops_the_chain_and_is_named(lh_test_t *test)
{
    const lh_char_t *stopped_by = lh_null;
    int owner = 0;

    lh_os_module_hook_t hook;
    lh_os_module_hook_init(&hook);
    lh_test_require(test, lh_os_module_hook_try_add(&hook, &owner, "A", pass, &a));
    lh_test_require(test, lh_os_module_hook_try_add(&hook, &owner, "B", stop, &b));
    lh_test_require(test, lh_os_module_hook_try_add(&hook, &owner, "C", pass, &c));
    trace_t call = {0};

    lh_test_check(test, !lh_os_module_hook_call(&hook, &call, 0U, &stopped_by, lh_null));
    lh_test_check_string_eq(test, call.order, "cb");
    lh_test_check_text_eq(test, stopped_by, "B");
}

lh_void
lh_os_module_hook_an_overrunning_handler_is_dropped(lh_test_t *test)
{
    lh_bool_t overran = lh_bool_false;
    const lh_char_t *stopped_by = "x";
    int owner = 0;

    lh_os_module_hook_t hook;
    lh_os_module_hook_init(&hook);
    lh_test_require(test, lh_os_module_hook_try_add(&hook, &owner, "A", pass, &a));
    lh_test_require(test, lh_os_module_hook_try_add(&hook, &owner, "S", slow, &b));
    /* The slow one stops the call, but it overran: it is dropped and does not count. The
       budget is 50 ms, not 1: a machine busy with a build can hold back even the handler
       that does nothing for a millisecond, and drop it too. */
    trace_t call = {0};

    lh_test_check(test, lh_os_module_hook_call(&hook, &call, 50000U, &stopped_by, &overran));
    lh_test_check_string_eq(test, call.order, "ba");
    lh_test_check(test, overran);
    lh_test_check_eq(test, stopped_by, lh_null);
    lh_test_check_eq(test, lh_os_module_hook_get_count(&hook), 1U);
}

lh_void
lh_os_module_hook_removal_by_handler_and_by_owner(lh_test_t *test)
{
    int one = 0;
    int two = 0;

    lh_os_module_hook_t hook;
    lh_os_module_hook_init(&hook);
    lh_test_require(test, lh_os_module_hook_try_add(&hook, &one, lh_null, pass, &a));
    lh_test_require(test, lh_os_module_hook_try_add(&hook, &two, lh_null, pass, &b));
    lh_test_require(test, lh_os_module_hook_try_add(&hook, &one, lh_null, pass, &c));
    lh_test_check(test, !lh_os_module_hook_try_remove(&hook, &two, pass, &a));
    lh_test_check(test, lh_os_module_hook_try_remove(&hook, &one, pass, &a));
    lh_test_check(test, !lh_os_module_hook_try_remove(&hook, &one, pass, &a));
    lh_os_module_hook_remove_owner(&hook, &one);
    trace_t call = {0};

    lh_test_check(test, lh_os_module_hook_call(&hook, &call, 0U, lh_null, lh_null));
    lh_test_check_string_eq(test, call.order, "b");
}

lh_void
lh_os_module_hook_the_chain_is_bounded(lh_test_t *test)
{
    int owner = 0;

    lh_os_module_hook_t hook;
    lh_os_module_hook_init(&hook);
    lh_test_check(test, !lh_os_module_hook_try_add(&hook, &owner, lh_null, lh_null, lh_null));
    for (lh_usize_t i = 0U; i < LH_OS_MODULE_HOOK_SIZE; ++i)
    {
        lh_test_check(test, lh_os_module_hook_try_add(&hook, &owner, lh_null, pass, &a));
    }
    lh_test_check(test, !lh_os_module_hook_try_add(&hook, &owner, lh_null, pass, &a));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_os_module_hook, last_added_runs_first),
    lh_test_entry_of(lh_os_module_hook, a_handler_stops_the_chain_and_is_named),
    lh_test_entry_of(lh_os_module_hook, an_overrunning_handler_is_dropped),
    lh_test_entry_of(lh_os_module_hook, removal_by_handler_and_by_owner),
    lh_test_entry_of(lh_os_module_hook, the_chain_is_bounded),
};

const lh_test_list_t lh_os_module_hook_tests = lh_test_list_initializer(entries);
