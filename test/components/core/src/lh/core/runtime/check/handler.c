#include <lh/core/exception/initializer.h>
#include <lh/core/runtime/check/handler.h>
#include <lh/core/runtime/check/handler/initializer.h>
#include <lh/core/runtime/error/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

static int g_calls = 0;
static lh_ptr g_seen_self = lh_null;
static const lh_exception_t *g_seen_exception = lh_null;

lh_void
count_fail(lh_self_ptr self, const lh_exception_t *exception)
{
    ++g_calls;
    g_seen_self = self;
    g_seen_exception = exception;
}

lh_void
runtime_check_handler_initializer_holds_the_call_and_context(lh_test_t *test)
{
    int context = 0;
    const lh_runtime_check_handler_t handler =
        lh_runtime_check_handler_initializer(count_fail, &context);
    lh_test_check_eq(test, lh_runtime_check_handler_get_fail_cb(&handler), count_fail);
    lh_test_check_eq(test, lh_runtime_check_handler_get_context(&handler), &context);
}

lh_void
runtime_check_handler_set_each_field_stands_alone(lh_test_t *test)
{
    int context = 0;
    lh_runtime_check_handler_t handler = lh_runtime_check_handler_initializer(lh_null, lh_null);
    lh_runtime_check_handler_set_fail_cb(&handler, count_fail);
    lh_test_check_eq(test, lh_runtime_check_handler_get_fail_cb(&handler), count_fail);
    lh_test_check_eq(test, lh_runtime_check_handler_get_context(&handler), lh_null);
    lh_runtime_check_handler_set_context(&handler, &context);
    lh_test_check_eq(test, lh_runtime_check_handler_get_context(&handler), &context);
}

lh_void
runtime_check_handler_init_and_assign_copy_both_fields(lh_test_t *test)
{
    int context = 0;
    lh_runtime_check_handler_t a;
    lh_runtime_check_handler_init(&a, count_fail, &context);
    lh_runtime_check_handler_t b;
    lh_runtime_check_handler_assign(&b, &a);
    lh_test_check_eq(test, lh_runtime_check_handler_get_fail_cb(&b), count_fail);
    lh_test_check_eq(test, lh_runtime_check_handler_get_context(&b), &context);
}

lh_void
runtime_check_handler_call_hands_context_and_exception_to_the_call(lh_test_t *test)
{
    int context = 0;
    const lh_exception_t exception = lh_exception_initializer(
        lh_runtime_error_initializer(lh_runtime_error_code_overflow, lh_null), lh_null);
    g_calls = 0;
    const lh_runtime_check_handler_t handler =
        lh_runtime_check_handler_initializer(count_fail, &context);
    lh_runtime_check_handler_call(&handler, &exception);
    lh_test_check_eq(test, g_calls, 1);
    lh_test_check_eq(test, g_seen_self, &context);
    lh_test_check_eq(test, g_seen_exception, &exception);
}

lh_void
runtime_check_handler_call_does_nothing_without_a_call(lh_test_t *test)
{
    const lh_exception_t exception = lh_exception_initializer(
        lh_runtime_error_initializer(lh_runtime_error_code_overflow, lh_null), lh_null);
    g_calls = 0;
    const lh_runtime_check_handler_t handler =
        lh_runtime_check_handler_initializer(lh_null, lh_null);
    lh_runtime_check_handler_call(&handler, &exception);
    lh_test_check_eq(test, g_calls, 0);
}

lh_void
runtime_check_handler_death_rejects_null_handler(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_runtime_check_handler_get_fail_cb(lh_null));
    lh_test_check_death_of_assert(test, lh_runtime_check_handler_set_context(lh_null, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(runtime_check_handler_initializer, holds_the_call_and_context),
    lh_test_entry_of(runtime_check_handler_set, each_field_stands_alone),
    lh_test_entry_of(runtime_check_handler_init_and_assign, copy_both_fields),
    lh_test_entry_of(runtime_check_handler_call, hands_context_and_exception_to_the_call),
    lh_test_entry_of(runtime_check_handler_call, does_nothing_without_a_call),
    lh_test_entry_of(runtime_check_handler_death, rejects_null_handler),
};

const lh_test_list_t lh_core_runtime_check_handler_tests = lh_test_list_initializer(entries);
