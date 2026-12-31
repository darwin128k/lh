/**
 * @file error.c
 * @brief Implementation of `lh/core/csv/error.h`.
 */

#include <lh/core/csv/error.h>

const lh_str_ptr
lh_csv_error_get_message(lh_csv_error_t error)
{
    switch (error)
    {
    case lh_csv_error_none:
        return "no error";
    case lh_csv_error_expected_quote:
        return "field does not start with a quote";
    case lh_csv_error_unterminated_quote:
        return "quoted field is not closed";
    case lh_csv_error_text_after_quote:
        return "text after the closing quote of a field";
    default:
        return "unknown error";
    }
}
