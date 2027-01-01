#include <lh/core/memory/std.h>
#include <lh/core/random.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
random_init_stores_the_seed(lh_test_t *test)
{
    lh_random_t self;

    lh_memory_std_set(&self, 0xFF, sizeof self);
    lh_random_init(&self, 42U);
    lh_test_check_eq(test, lh_random_get_state(&self), 42U);
}

lh_void
random_init_replaces_the_zero_seed(lh_test_t *test)
{
    lh_random_t self;

    lh_random_init(&self, 0U);
    lh_test_check_eq(test, lh_random_get_state(&self), LH_RANDOM_ZERO_SEED_STATE);
    lh_test_check_ne(test, lh_random_next(&self), 0U);
}

/* xorshift32 (13, 17, 5) from the state 1, computed by hand. */
lh_void
random_next_known_values(lh_test_t *test)
{
    lh_random_t self;

    lh_random_init(&self, 1U);
    lh_test_check_eq(test, lh_random_next(&self), 270369U);
    lh_test_check_eq(test, lh_random_next(&self), 67634689U);
    lh_test_check_eq(test, lh_random_next(&self), 2647435461U);
    lh_test_check_eq(test, lh_random_get_state(&self), 2647435461U);
}

lh_void
random_same_seed_same_sequence(lh_test_t *test)
{
    lh_random_t a;
    lh_random_t b;

    lh_random_init(&a, 2026U);
    lh_random_init(&b, 2026U);
    for (int i = 0; i < 100; ++i)
    {
        lh_test_check_eq(test, lh_random_next(&a), lh_random_next(&b));
    }
}

lh_void
random_set_state_replays(lh_test_t *test)
{
    lh_random_t self;

    lh_random_init(&self, 7U);
    const lh_u32_t saved = lh_random_get_state(&self);
    const lh_u32_t first = lh_random_next(&self);

    lh_random_set_state(&self, saved);
    lh_test_check_eq(test, lh_random_next(&self), first);
}

lh_void
random_is_hit_bounds_and_one_step(lh_test_t *test)
{
    lh_random_t self;
    lh_random_t twin;

    lh_random_init(&self, 7U);
    lh_random_init(&twin, 7U);
    for (int i = 0; i < 100; ++i)
    {
        lh_test_check_eq(test, lh_random_is_hit(&self, 0U), lh_bool_false);
        lh_test_check_eq(test, lh_random_is_hit(&self, 100U), lh_bool_true);
        lh_random_next(&twin);
        lh_random_next(&twin);
    }
    lh_test_check_eq(test, lh_random_get_state(&self), lh_random_get_state(&twin));
}

lh_void
random_is_hit_rate_is_close(lh_test_t *test)
{
    lh_random_t self;
    int hits = 0;

    lh_random_init(&self, 1U);
    for (int i = 0; i < 10000; ++i)
    {
        hits += lh_random_is_hit(&self, 30U) ? 1 : 0;
    }
    lh_test_check_gt(test, hits, 2800);
    lh_test_check_lt(test, hits, 3200);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(random, init_stores_the_seed),
    lh_test_entry_of(random, init_replaces_the_zero_seed),
    lh_test_entry_of(random, next_known_values),
    lh_test_entry_of(random, same_seed_same_sequence),
    lh_test_entry_of(random, set_state_replays),
    lh_test_entry_of(random, is_hit_bounds_and_one_step),
    lh_test_entry_of(random, is_hit_rate_is_close),
};

const lh_test_list_t lh_core_random_tests = lh_test_list_initializer(entries);
