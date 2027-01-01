#include <lh/core/runtime/terminate/handler.h>
#include <lh/core/runtime/terminate/handler/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

static int g_calls = 0;
static lh_ptr g_seen = lh_null;

lh_void
count_call(lh_self_ptr self)
{
    ++g_calls;
    g_seen = self;
}

lh_void
runtime_terminate_handler_initializer_holds_the_call_and_context(lh_test_t *test)
{
    int context = 0;
    const lh_runtime_terminate_handler_t handler =
        lh_runtime_terminate_handler_initializer(count_call, &context);
    lh_test_check_eq(test, lh_runtime_terminate_handler_get_call_cb(&handler), count_call);
    lh_test_check_eq(test, lh_runtime_terminate_handler_get_context(&handler), &context);
}

lh_void
runtime_terminate_handler_set_each_field_stands_alone(lh_test_t *test)
{
    int context = 0;
    lh_runtime_terminate_handler_t handler =
        lh_runtime_terminate_handler_initializer(lh_null, lh_null);
    lh_runtime_terminate_handler_set_call_cb(&handler, count_call);
    lh_test_check_eq(test, lh_runtime_terminate_handler_get_call_cb(&handler), count_call);
    lh_test_check_eq(test, lh_runtime_terminate_handler_get_context(&handler), lh_null);
    lh_runtime_terminate_handler_set_context(&handler, &context);
    lh_test_check_eq(test, lh_runtime_terminate_handler_get_context(&handler), &context);
}

lh_void
runtime_terminate_handler_init_and_assign_copy_both_fields(lh_test_t *test)
{
    int context = 0;
    lh_runtime_terminate_handler_t a;
    lh_runtime_terminate_handler_init(&a, count_call, &context);
    lh_runtime_terminate_handler_t b;
    lh_runtime_terminate_handler_assign(&b, &a);
    lh_test_check_eq(test, lh_runtime_terminate_handler_get_call_cb(&b), count_call);
    lh_test_check_eq(test, lh_runtime_terminate_handler_get_context(&b), &context);
}

lh_void
runtime_terminate_handler_call_hands_the_context_to_the_call(lh_test_t *test)
{
    int context = 0;
    g_calls = 0;
    const lh_runtime_terminate_handler_t handler =
        lh_runtime_terminate_handler_initializer(count_call, &context);
    lh_runtime_terminate_handler_call(&handler);
    lh_test_check_eq(test, g_calls, 1);
    lh_test_check_eq(test, g_seen, &context);
}

lh_void
runtime_terminate_handler_call_does_nothing_without_a_call(lh_test_t *test)
{
    g_calls = 0;
    const lh_runtime_terminate_handler_t handler =
        lh_runtime_terminate_handler_initializer(lh_null, lh_null);
    lh_runtime_terminate_handler_call(&handler);
    lh_test_check_eq(test, g_calls, 0);
}

lh_void
runtime_terminate_handler_death_rejects_null_handler(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_runtime_terminate_handler_get_call_cb(lh_null));
    lh_test_check_death_of_assert(test, lh_runtime_terminate_handler_set_context(lh_null, lh_null));
    lh_test_check_death_of_assert(test, lh_runtime_terminate_handler_call(lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(runtime_terminate_handler_initializer, holds_the_call_and_context),
    lh_test_entry_of(runtime_terminate_handler_set, each_field_stands_alone),
    lh_test_entry_of(runtime_terminate_handler_init_and_assign, copy_both_fields),
    lh_test_entry_of(runtime_terminate_handler_call, hands_the_context_to_the_call),
    lh_test_entry_of(runtime_terminate_handler_call, does_nothing_without_a_call),
    lh_test_entry_of(runtime_terminate_handler_death, rejects_null_handler),
};

const lh_test_list_t lh_core_runtime_terminate_handler_tests = lh_test_list_initializer(entries);
