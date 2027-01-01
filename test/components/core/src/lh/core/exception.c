#include <lh/core/exception.h>
#include <lh/core/exception/initializer.h>
#include <lh/core/runtime/error/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
desc_of(const lh_exception_t *exception)
{
    const char *desc = lh_runtime_error_get_desc(lh_exception_get_error(exception));
    return desc == lh_null ? lh_test_string_from("") : lh_test_string_from(desc);
}

lh_void
exception_getters_read_error_and_site(lh_test_t *test)
{
    static const lh_exception_origin_t origin = {"file.c", "fn", "x > 0", lh_null, 42u};
    const lh_exception_t exception = lh_exception_initializer(
        lh_runtime_error_initializer(lh_runtime_error_code_invalid_argument, "x must be positive"),
        &origin);

    lh_test_check_eq(test, lh_exception_get_code(&exception),
                     lh_runtime_error_code_invalid_argument);
    lh_test_check_eq(test, lh_runtime_error_get_code(lh_exception_get_error(&exception)),
                     lh_runtime_error_code_invalid_argument);
    lh_test_check_string_eq(test, desc_of(&exception), "x must be positive");
    lh_test_check_eq(test, lh_exception_get_origin(&exception), &origin);
    lh_test_check_eq(test, lh_exception_origin_get_line(lh_exception_get_origin(&exception)), 42u);
}

lh_void
exception_empty_message_and_no_site(lh_test_t *test)
{
    const lh_exception_t exception = lh_exception_initializer(
        lh_runtime_error_initializer(lh_runtime_error_code_overflow, lh_null), lh_null);

    lh_test_check_eq(test, lh_exception_get_code(&exception), lh_runtime_error_code_overflow);
    lh_test_check_string_eq(test, desc_of(&exception), "");
    lh_test_check_eq(test, lh_exception_get_origin(&exception), lh_null);
}

lh_test_string_t
format_of(lh_test_t *test, const lh_exception_t *exception)
{
    char text[512];
    const lh_usize_t n = lh_exception_format(exception, text, sizeof(text));
    lh_test_check_eq(test, n, lh_exception_format_size(exception));
    return lh_test_string_from_bytes(text, n);
}

lh_void
exception_format_full_report(lh_test_t *test)
{
    static const lh_exception_origin_t origin = {"file.c", "fn", "x > 0", lh_null, 42u};
    const lh_exception_t exception = lh_exception_initializer(
        lh_runtime_error_initializer(lh_runtime_error_code_invalid_argument, "x must be positive"),
        &origin);

    lh_test_check_string_eq(test, format_of(test, &exception),
                            "lh: runtime check failed: error 9, x must be positive\n"
                            "  condition: x > 0\n"
                            "  at file.c:42 in fn\n");
}

lh_void
exception_format_code_only_without_origin(lh_test_t *test)
{
    const lh_exception_t exception = lh_exception_initializer(
        lh_runtime_error_initializer(lh_runtime_error_code_overflow, lh_null), lh_null);

    lh_test_check_string_eq(test, format_of(test, &exception),
                            "lh: runtime check failed: error 13\n");
}

lh_void
exception_format_location_level_has_no_condition_or_function(lh_test_t *test)
{
    static const lh_exception_origin_t origin = {"a/b.c", lh_null, lh_null, lh_null, 7u};
    const lh_exception_t exception = lh_exception_initializer(
        lh_runtime_error_initializer(lh_runtime_error_code_null_pointer, lh_null), &origin);

    lh_test_check_string_eq(test, format_of(test, &exception),
                            "lh: runtime check failed: error 2\n  at a/b.c:7\n");
}

lh_void
exception_format_too_small_writes_nothing(lh_test_t *test)
{
    static const lh_exception_origin_t origin = {"file.c", "fn", "x > 0", lh_null, 42u};
    const lh_exception_t exception = lh_exception_initializer(
        lh_runtime_error_initializer(lh_runtime_error_code_invalid_argument, lh_null), &origin);
    const lh_usize_t size = lh_exception_format_size(&exception);
    char text[512];
    text[0] = '#';

    lh_test_check_eq(test, lh_exception_format(&exception, text, size - 1), 0u);
    lh_test_check_eq(test, text[0], '#');
    lh_test_check_eq(test, lh_exception_format(&exception, text, size), size);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(exception, getters_read_error_and_site),
    lh_test_entry_of(exception, empty_message_and_no_site),
    lh_test_entry_of(exception_format, full_report),
    lh_test_entry_of(exception_format, code_only_without_origin),
    lh_test_entry_of(exception_format, location_level_has_no_condition_or_function),
    lh_test_entry_of(exception_format, too_small_writes_nothing),
};

const lh_test_list_t lh_core_exception_tests = lh_test_list_initializer(entries);
