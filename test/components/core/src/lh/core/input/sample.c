#include <lh/core/input/sample.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
input_sample_find_returns_the_first_match(lh_test_t *test)
{
    lh_input_sample_t samples[2];
    lh_u8_t index = 9U;

    lh_input_sample_init(lh_addr_of(samples[0]), 4U, lh_input_coord_from_int(1),
                         lh_input_coord_from_int(2));
    lh_input_sample_init(lh_addr_of(samples[1]), 8U, lh_input_coord_from_int(3),
                         lh_input_coord_from_int(4));
    lh_test_check(test, !lh_input_sample_find(lh_null, 1U, 4U, lh_addr_of(index)));
    lh_test_check_eq(test, index, 9U);
    lh_test_require(test, lh_input_sample_find(samples, 2U, 8U, lh_addr_of(index)));
    lh_test_check_eq(test, index, 1U);
    lh_test_check_eq(test, lh_input_sample_get_x(lh_addr_of(samples[1])),
                     lh_input_coord_from_int(3));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(input_sample, find_returns_the_first_match),
};

const lh_test_list_t lh_core_input_sample_tests = lh_test_list_initializer(entries);
