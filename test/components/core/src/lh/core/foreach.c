#include <lh/core/foreach.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
foreach_visits_every_element_in_order(lh_test_t *test)
{
    int v[3] = {1, 2, 3};
    int seen[3] = {0, 0, 0};
    lh_usize_t i = 0;

    lh_foreach(int, it, v, 3)
    {
        seen[i++] = *it;
    }

    lh_test_check_eq(test, i, 3U);
    lh_test_check_eq(test, seen[0], 1);
    lh_test_check_eq(test, seen[1], 2);
    lh_test_check_eq(test, seen[2], 3);
}

lh_void
foreach_can_mutate_elements_in_place(lh_test_t *test)
{
    int v[3] = {1, 2, 3};
    lh_foreach(int, it, v, 3)
    {
        *it *= 2;
    }
    lh_test_check_eq(test, v[0], 2);
    lh_test_check_eq(test, v[1], 4);
    lh_test_check_eq(test, v[2], 6);
}

lh_void
foreach_over_zero_elements_does_not_execute_body(lh_test_t *test)
{
    int v[1] = {42};
    lh_usize_t n = 0;
    int calls = 0;

    lh_foreach(int, it, v, n)
    {
        (lh_void) it;
        ++calls;
    }

    lh_test_check_eq(test, calls, 0);
}

lh_void
foreach_can_be_nested_without_name_collision(lh_test_t *test)
{
    int outer[2] = {1, 2};
    int inner[2] = {10, 20};
    int sum = 0;

    lh_foreach(int, it, outer, 2)
    {
        lh_foreach(int, jt, inner, 2)
        {
            sum += *it * *jt;
        }
    }

    // (1*10 + 1*20) + (2*10 + 2*20) = 30 + 60 = 90
    lh_test_check_eq(test, sum, 90);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(foreach, visits_every_element_in_order),
    lh_test_entry_of(foreach, can_mutate_elements_in_place),
    lh_test_entry_of(foreach, over_zero_elements_does_not_execute_body),
    lh_test_entry_of(foreach, can_be_nested_without_name_collision),
};

const lh_test_list_t lh_core_foreach_tests = lh_test_list_initializer(entries);
