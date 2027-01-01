/**
 * @file error.c
 * @brief CSV error descriptions.
 */

#include <lh/core/csv/error.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
csv_error_get_message_describes_every_error(lh_test_t *test)
{
    lh_test_check_text_eq(test, lh_csv_error_get_message(lh_csv_error_none), "no error");
    lh_test_check_text_eq(test, lh_csv_error_get_message(lh_csv_error_expected_quote),
                          "field does not start with a quote");
    lh_test_check_text_eq(test, lh_csv_error_get_message(lh_csv_error_unterminated_quote),
                          "quoted field is not closed");
    lh_test_check_text_eq(test, lh_csv_error_get_message(lh_csv_error_text_after_quote),
                          "text after the closing quote of a field");
    lh_test_check_text_eq(test, lh_csv_error_get_message(200U), "unknown error");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(csv_error_get_message, describes_every_error),
};

const lh_test_list_t lh_core_csv_error_tests = lh_test_list_initializer(entries);
