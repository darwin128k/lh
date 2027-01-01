#include <lh/core/lanes.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* -- Lanes: priority that starves nobody ------------------------------------
   Three lanes: 0 urgent requests, 1 interactive ones, 2 background work. Ready
   masks are written as bits: 0b101 is lanes 0 and 2. */

lh_void
lh_lanes_with_no_patience_the_lowest_ready_lane_always_goes(lh_test_t *test)
{
    lh_lanes_t lanes;

    lh_lanes_init(&lanes, 3);
    for (int i = 0; i < 100; ++i)
    {
        /* Plain priority: 2 waits for ever. */
        lh_test_check_eq(test, lh_lanes_pick(&lanes, 0b110), 1);
    }
    /* Until 1 is idle. */
    lh_test_check_eq(test, lh_lanes_pick(&lanes, 0b100), 2);
    /* Nothing ready: the count. */
    lh_test_check_eq(test, lh_lanes_pick(&lanes, 0), 3);
}

lh_void
lh_lanes_patience_one_makes_two_busy_lanes_alternate(lh_test_t *test)
{
    lh_lanes_t lanes;

    lh_lanes_init(&lanes, 3);
    lh_lanes_set_patience(&lanes, 2, 1);
    int got[6];
    for (lh_usize_t i_g = 0; i_g < sizeof(got) / sizeof(got[0]); ++i_g)
    {
        int *g = &got[i_g];

        (*g) = lh_lanes_pick(&lanes, 0b110);
    }
    const int expected[6] = {1, 2, 1, 2, 1, 2};
    for (int i = 0; i < 6; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, got[i], expected[i]);
    }
}

lh_void
lh_lanes_patience_three_gives_a_lane_every_fourth_turn(lh_test_t *test)
{
    lh_lanes_t lanes;

    lh_lanes_init(&lanes, 3);
    lh_lanes_set_patience(&lanes, 2, 3);
    int background = 0;
    for (int i = 0; i < 40; ++i)
    {
        background += lh_lanes_pick(&lanes, 0b111) == 2 ? 1 : 0;
    }
    lh_test_check_eq(test, background, 10);
}

lh_void
lh_lanes_a_lane_that_was_idle_has_not_been_waiting(lh_test_t *test)
{
    lh_lanes_t lanes;

    lh_lanes_init(&lanes, 3);
    lh_lanes_set_patience(&lanes, 2, 2);
    lh_test_check_eq(test, lh_lanes_pick(&lanes, 0b011), 0);
    lh_test_check_eq(test, lh_lanes_pick(&lanes, 0b011), 0);
    /* Turns it was not ready for do not count. */
    lh_test_check_eq(test, lh_lanes_get_waited(&lanes, 2), 0);
    lh_test_check_eq(test, lh_lanes_pick(&lanes, 0b101), 0);
    lh_test_check_eq(test, lh_lanes_pick(&lanes, 0b101), 0);
    /* Two turns let go by: its patience. */
    lh_test_check_eq(test, lh_lanes_pick(&lanes, 0b101), 2);
}

lh_void
lh_lanes_the_highest_impatient_lane_goes_first(lh_test_t *test)
{
    lh_lanes_t lanes;

    lh_lanes_init(&lanes, 3);
    lh_lanes_set_patience(&lanes, 1, 1);
    lh_lanes_set_patience(&lanes, 2, 1);
    lh_test_check_eq(test, lh_lanes_pick(&lanes, 0b111), 0);
    /* 1 and 2 both impatient: 1 is higher. */
    lh_test_check_eq(test, lh_lanes_pick(&lanes, 0b111), 1);
    lh_test_check_eq(test, lh_lanes_pick(&lanes, 0b111), 2);
}

lh_void
lh_lanes_waiting_saturates_instead_of_wrapping(lh_test_t *test)
{
    lh_lanes_t lanes;

    lh_lanes_init(&lanes, 2);
    for (int i = 0; i < 300; ++i)
    {
        lh_lanes_pick(&lanes, 0b11);
    }
    lh_test_check_eq(test, lh_lanes_get_waited(&lanes, 1), 255);
    lh_lanes_set_patience(&lanes, 1, 200);
    /* 255 waited is past any patience. */
    lh_test_check_eq(test, lh_lanes_pick(&lanes, 0b11), 1);
}

lh_void
lh_lanes_more_lanes_than_the_most_are_the_most(lh_test_t *test)
{
    lh_lanes_t lanes;

    lh_lanes_init(&lanes, 200);
    lh_test_check_eq(test, lh_lanes_get_count(&lanes), LH_LANES_MAX);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_lanes, with_no_patience_the_lowest_ready_lane_always_goes),
    lh_test_entry_of(lh_lanes, patience_one_makes_two_busy_lanes_alternate),
    lh_test_entry_of(lh_lanes, patience_three_gives_a_lane_every_fourth_turn),
    lh_test_entry_of(lh_lanes, a_lane_that_was_idle_has_not_been_waiting),
    lh_test_entry_of(lh_lanes, the_highest_impatient_lane_goes_first),
    lh_test_entry_of(lh_lanes, waiting_saturates_instead_of_wrapping),
    lh_test_entry_of(lh_lanes, more_lanes_than_the_most_are_the_most),
};

const lh_test_list_t lh_core_lanes_tests = lh_test_list_initializer(entries);
