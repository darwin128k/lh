#include <lh/core/exception/origin.h>
#include <lh/core/exception/origin/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* -- getters --------------------------------------------------------------- */

lh_void
exception_origin_getters_read_filled_origin(lh_test_t *test)
{
    static const lh_exception_origin_t origin = {"file.c", "fn", "x > 0", "x must be positive",
                                                 42u};

    lh_test_check_string_eq(test, lh_test_string_from(lh_exception_origin_get_file(&origin)),
                            "file.c");
    lh_test_check_string_eq(test, lh_test_string_from(lh_exception_origin_get_function(&origin)),
                            "fn");
    lh_test_check_string_eq(test, lh_test_string_from(lh_exception_origin_get_condition(&origin)),
                            "x > 0");
    lh_test_check_string_eq(test, lh_test_string_from(lh_exception_origin_get_message(&origin)),
                            "x must be positive");
    lh_test_check_eq(test, lh_exception_origin_get_line(&origin), 42u);
}

lh_void
exception_origin_getters_return_stored_pointers(lh_test_t *test)
{
    static const lh_exception_origin_t origin = {"file.c", "fn", "x > 0", "x must be positive",
                                                 42u};

    lh_test_check_eq(test, lh_exception_origin_get_file(&origin), origin.file);
    lh_test_check_eq(test, lh_exception_origin_get_function(&origin), origin.function);
    lh_test_check_eq(test, lh_exception_origin_get_condition(&origin), origin.condition);
    lh_test_check_eq(test, lh_exception_origin_get_message(&origin), origin.message);
}

lh_void
exception_origin_getters_read_null_origin(lh_test_t *test)
{
    static const lh_exception_origin_t origin = {lh_null, lh_null, lh_null, lh_null, 0u};

    lh_test_check_eq(test, lh_exception_origin_get_file(&origin), lh_null);
    lh_test_check_eq(test, lh_exception_origin_get_function(&origin), lh_null);
    lh_test_check_eq(test, lh_exception_origin_get_condition(&origin), lh_null);
    lh_test_check_eq(test, lh_exception_origin_get_message(&origin), lh_null);
    lh_test_check_eq(test, lh_exception_origin_get_line(&origin), 0u);
}

/* -- predicates ------------------------------------------------------------ */

lh_void
exception_origin_has_is_true_on_filled_origin(lh_test_t *test)
{
    static const lh_exception_origin_t origin = {"file.c", "fn", "x > 0", "x must be positive",
                                                 42u};

    lh_test_check(test, lh_exception_origin_has_file(&origin));
    lh_test_check(test, lh_exception_origin_has_function(&origin));
    lh_test_check(test, lh_exception_origin_has_condition(&origin));
    lh_test_check(test, lh_exception_origin_has_message(&origin));
}

lh_void
exception_origin_has_is_false_on_null_origin(lh_test_t *test)
{
    static const lh_exception_origin_t origin = {lh_null, lh_null, lh_null, lh_null, 0u};

    lh_test_check(test, !lh_exception_origin_has_file(&origin));
    lh_test_check(test, !lh_exception_origin_has_function(&origin));
    lh_test_check(test, !lh_exception_origin_has_condition(&origin));
    lh_test_check(test, !lh_exception_origin_has_message(&origin));
}

lh_void
exception_origin_has_is_false_on_empty_text(lh_test_t *test)
{
    static const lh_exception_origin_t origin = {"", "", "", "", 7u};

    lh_test_check(test, !lh_exception_origin_has_file(&origin));
    lh_test_check(test, !lh_exception_origin_has_function(&origin));
    lh_test_check(test, !lh_exception_origin_has_condition(&origin));
    lh_test_check(test, !lh_exception_origin_has_message(&origin));
    lh_test_check_eq(test, lh_exception_origin_get_line(&origin), 7u);
}

lh_void
exception_origin_location_level_origin(lh_test_t *test)
{
    static const lh_exception_origin_t origin = {"a/b.c", lh_null, lh_null, lh_null, 7u};

    lh_test_check(test, lh_exception_origin_has_file(&origin));
    lh_test_check(test, !lh_exception_origin_has_function(&origin));
    lh_test_check(test, !lh_exception_origin_has_condition(&origin));
    lh_test_check(test, !lh_exception_origin_has_message(&origin));
    lh_test_check_string_eq(test, lh_test_string_from(lh_exception_origin_get_file(&origin)),
                            "a/b.c");
    lh_test_check_eq(test, lh_exception_origin_get_line(&origin), 7u);
}

/* -- initializers ---------------------------------------------------------- */

lh_void
exception_origin_initializer_fills_members_in_order(lh_test_t *test)
{
    static const lh_exception_origin_t origin =
        lh_exception_origin_initializer("file.c", "fn", "x > 0", "x must be positive", 42u);

    lh_test_check_string_eq(test, lh_test_string_from(lh_exception_origin_get_file(&origin)),
                            "file.c");
    lh_test_check_string_eq(test, lh_test_string_from(lh_exception_origin_get_function(&origin)),
                            "fn");
    lh_test_check_string_eq(test, lh_test_string_from(lh_exception_origin_get_condition(&origin)),
                            "x > 0");
    lh_test_check_string_eq(test, lh_test_string_from(lh_exception_origin_get_message(&origin)),
                            "x must be positive");
    lh_test_check_eq(test, lh_exception_origin_get_line(&origin), 42u);
}

lh_void
exception_origin_empty_initializer_leaves_nothing_filled(lh_test_t *test)
{
    static const lh_exception_origin_t origin = lh_exception_origin_empty_initializer();

    lh_test_check(test, !lh_exception_origin_has_file(&origin));
    lh_test_check(test, !lh_exception_origin_has_function(&origin));
    lh_test_check(test, !lh_exception_origin_has_condition(&origin));
    lh_test_check(test, !lh_exception_origin_has_message(&origin));
    lh_test_check_eq(test, lh_exception_origin_get_line(&origin), 0u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(exception_origin, getters_read_filled_origin),
    lh_test_entry_of(exception_origin, getters_return_stored_pointers),
    lh_test_entry_of(exception_origin, getters_read_null_origin),
    lh_test_entry_of(exception_origin, has_is_true_on_filled_origin),
    lh_test_entry_of(exception_origin, has_is_false_on_null_origin),
    lh_test_entry_of(exception_origin, has_is_false_on_empty_text),
    lh_test_entry_of(exception_origin, location_level_origin),
    lh_test_entry_of(exception_origin_initializer, fills_members_in_order),
    lh_test_entry_of(exception_origin_empty_initializer, leaves_nothing_filled),
};

const lh_test_list_t lh_core_exception_origin_tests = lh_test_list_initializer(entries);
