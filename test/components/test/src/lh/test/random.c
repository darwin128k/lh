/**
 * @file random.c
 * @brief The numbers of a seed are the same in every run.
 */

#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/random.h>

lh_void
test_random_a_seed_gives_its_own_sequence(lh_test_t *test)
{
    lh_test_random_t first;
    lh_test_random_t again;
    lh_test_random_t other;

    lh_test_random_init(&first, 1U);
    lh_test_random_init(&again, 1U);
    lh_test_random_init(&other, 2U);
    for (int i = 0; i < 100; ++i)
    {
        const lh_u64_t number = lh_test_random_next(&first);

        lh_test_at(test, i);
        lh_test_check_eq(test, number, lh_test_random_next(&again));
        lh_test_check_ne(test, number, lh_test_random_next(&other));
    }
}

lh_void
test_random_a_seed_of_zero_is_one_too(lh_test_t *test)
{
    lh_test_random_t random;

    lh_test_random_init(&random, 0U);

    const lh_u64_t number = lh_test_random_next(&random);

    lh_test_check_ne(test, number, 0U);
    lh_test_check_ne(test, number, lh_test_random_next(&random));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_random, a_seed_gives_its_own_sequence),
    lh_test_entry_of(test_random, a_seed_of_zero_is_one_too),
};

const lh_test_list_t lh_test_random_tests = lh_test_list_initializer(entries);
