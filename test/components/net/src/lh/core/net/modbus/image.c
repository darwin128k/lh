#include <lh/core/net/modbus/image.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* -- The image: values that survive a failed read -----------------------------
   A master keeps what it asks for. These wants are a card in miniature: two
   one-register values, a gap, a two-register value (a 32-bit one or an io_data), and
   the last register of the address space, whose end (65536) does not fit 16 bits. */

static const lh_mb_want_t k_wants[] = {{10, 1}, {11, 1}, {14, 2}, {65535, 1}};

struct planned
{
    lh_mb_image_t image;
    lh_mb_read_t reads[4];
    lh_u16_t reads_count;
};

typedef struct planned planned_t;

lh_void
planned_init(lh_test_t *test, planned_t *self)
{
    const planned_t zero = {0};

    *self = zero;

    lh_mb_image_init(&self->image);
    lh_test_check(test, lh_mb_image_try_assign(&self->image, k_wants, 4));
    self->reads_count = lh_mb_plan_reads(k_wants, 4, self->reads, 4);
}

lh_void
planned_deinit(planned_t *self)
{
    lh_mb_image_deinit(&self->image);
}

lh_void
lh_mb_image_starts_with_every_value_unread(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);

    lh_test_require_eq(test, lh_mb_image_get_count(&p.image), 4);
    for (lh_u16_t i = 0; i < 4; ++i)
    {
        lh_test_check_eq(test, lh_mb_image_get_value_status(&p.image, i), lh_mb_value_unread);
        lh_test_check_eq(test, lh_mb_image_get_updated_us(&p.image, i), 0U);
    }
    /* 10..15 in one read, 65535 in another. */
    lh_test_require_eq(test, p.reads_count, 2U);
    planned_deinit(&p);
}

lh_void
lh_mb_image_finds_a_want_by_any_of_its_registers(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);

    lh_test_check_eq(test, lh_mb_image_find(&p.image, 10), 0);
    lh_test_check_eq(test, lh_mb_image_find(&p.image, 11), 1);
    lh_test_check_eq(test, lh_mb_image_find(&p.image, 14), 2);
    /* The second register of a 32-bit value. */
    lh_test_check_eq(test, lh_mb_image_find(&p.image, 15), 2);
    lh_test_check_eq(test, lh_mb_image_find(&p.image, 65535), 3);
    /* In the gap: no want. */
    lh_test_check_eq(test, lh_mb_image_find(&p.image, 12), 4);
    lh_test_check_eq(test, lh_mb_image_find(&p.image, 9), 4);
    lh_test_check_eq(test, lh_mb_image_find(&p.image, 16), 4);
    planned_deinit(&p);
}

lh_void
lh_mb_image_an_answer_lands_in_the_wants_it_covers(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);
    /* The answer to 10..15: the gap at 12..13 is read and thrown away. */
    const lh_u16_t answer[] = {100, 101, 0xEEEE, 0xEEEE, 0x5678, 0x1234};

    lh_mb_image_store(&p.image, &p.reads[0], answer, 6, 5000);
    lh_test_check_eq(test, lh_mb_image_get_value(&p.image, 0)[0], 100);
    lh_test_check_eq(test, lh_mb_image_get_value(&p.image, 1)[0], 101);
    lh_test_check_eq(test, lh_mb_image_get_value(&p.image, 2)[0], 0x5678);
    lh_test_check_eq(test, lh_mb_image_get_value(&p.image, 2)[1], 0x1234);
    for (lh_u16_t i = 0; i < 3; ++i)
    {
        lh_test_check_eq(test, lh_mb_image_get_value_status(&p.image, i), lh_mb_value_fresh);
        lh_test_check_eq(test, lh_mb_image_get_updated_us(&p.image, i), 5000U);
    }
    /* Not in this read. */
    lh_test_check_eq(test, lh_mb_image_get_value_status(&p.image, 3), lh_mb_value_unread);

    const lh_u16_t top[] = {0xBEEF};
    lh_mb_image_store(&p.image, &p.reads[1], top, 1, 6000);
    /* Register 65535. */
    lh_test_check_eq(test, lh_mb_image_get_value(&p.image, 3)[0], 0xBEEF);
    planned_deinit(&p);
}

lh_void
lh_mb_image_a_failed_read_keeps_the_values_and_says_they_are_old(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);
    const lh_u16_t answer[] = {100, 101, 0, 0, 7, 8};

    lh_mb_image_store(&p.image, &p.reads[0], answer, 6, 5000);
    /* The controller held the next request for a second and the read timed out. */
    lh_mb_image_fail(&p.image, &p.reads[0], lh_mb_value_stale);
    lh_test_check_eq(test, lh_mb_image_get_value_status(&p.image, 0), lh_mb_value_stale);
    /* The value is kept. */
    lh_test_check_eq(test, lh_mb_image_get_value(&p.image, 0)[0], 100);
    /* And says how old it is. */
    lh_test_check_eq(test, lh_mb_image_get_updated_us(&p.image, 0), 5000U);
    /* A value never read has nothing to be old. */
    lh_mb_image_fail(&p.image, &p.reads[1], lh_mb_value_stale);
    lh_test_check_eq(test, lh_mb_image_get_value_status(&p.image, 3), lh_mb_value_unread);
    /* The next read succeeds: fresh again. */
    lh_mb_image_store(&p.image, &p.reads[0], answer, 6, 7000);
    lh_test_check_eq(test, lh_mb_image_get_value_status(&p.image, 0), lh_mb_value_fresh);
    lh_test_check_eq(test, lh_mb_image_get_updated_us(&p.image, 0), 7000U);
    planned_deinit(&p);
}

lh_void
lh_mb_image_a_refusal_marks_the_wants_refused(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);

    lh_mb_image_fail(&p.image, &p.reads[1], lh_mb_value_refused);
    lh_test_check_eq(test, lh_mb_image_get_value_status(&p.image, 3), lh_mb_value_refused);
    planned_deinit(&p);
}

lh_void
lh_mb_image_an_answer_too_short_for_a_want_does_not_store_it(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);
    const lh_u16_t answer[] = {100, 101, 0, 0, 7, 8};
    const lh_u16_t partial[] = {200, 201, 0, 0, 9};

    lh_mb_image_store(&p.image, &p.reads[0], answer, 6, 5000);
    lh_mb_image_store(&p.image, &p.reads[0], partial, 5, 6000);
    lh_test_check_eq(test, lh_mb_image_get_value(&p.image, 0)[0], 200);
    /* Half a 32-bit value is not a value. */
    lh_test_check_eq(test, lh_mb_image_get_value_status(&p.image, 2), lh_mb_value_stale);
    lh_test_check_eq(test, lh_mb_image_get_value(&p.image, 2)[0], 7);
    lh_test_check_eq(test, lh_mb_image_get_updated_us(&p.image, 2), 5000U);
    planned_deinit(&p);
}

lh_void
lh_mb_image_assigning_again_starts_over(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);
    const lh_mb_want_t one[] = {{3, 1}};
    const lh_u16_t answer[] = {100, 101, 0, 0, 7, 8};

    lh_mb_image_store(&p.image, &p.reads[0], answer, 6, 5000);
    lh_test_require(test, lh_mb_image_try_assign(&p.image, one, 1));
    lh_test_check_eq(test, lh_mb_image_get_count(&p.image), 1);
    lh_test_check_eq(test, lh_mb_image_get_value_status(&p.image, 0), lh_mb_value_unread);
    lh_test_check_eq(test, lh_mb_image_find(&p.image, 3), 0);
    planned_deinit(&p);
}

/* -- What changed --------------------------------------------------------------
   A master tells a screen "this value changed" from what the image says moved: the
   first answer, a register that is different, a value that went stale or came back.
   An answer that brings the same words again changes nothing. */

lh_void
lh_mb_image_the_first_answer_changes_every_want_it_brings(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);
    const lh_u16_t answer[] = {0, 0, 0, 0, 0, 0};

    /* Zeros are a value too: unread to fresh is a change. */
    lh_test_check_eq(test, lh_mb_image_store(&p.image, &p.reads[0], answer, 6, 5000), 3);
    for (lh_u16_t i = 0; i < 3; ++i)
    {
        lh_test_check(test, lh_mb_image_is_value_changed(&p.image, i));
        lh_mb_image_clear_value_changed(&p.image, i);
    }
    /* Not in the read. */
    lh_test_check(test, !lh_mb_image_is_value_changed(&p.image, 3));
    planned_deinit(&p);
}

lh_void
lh_mb_image_the_same_words_again_change_nothing_and_one_new_word_changes_its_want(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);
    const lh_u16_t first[] = {100, 101, 0, 0, 7, 8};
    const lh_u16_t again[] = {100, 101, 0xEEEE, 0xEEEE, 7, 8};
    const lh_u16_t moved[] = {100, 101, 0, 0, 7, 9};

    lh_mb_image_store(&p.image, &p.reads[0], first, 6, 5000);
    for (lh_u16_t i = 0; i < 3; ++i)
    {
        lh_mb_image_clear_value_changed(&p.image, i);
    }
    /* The gap is not a want: its words do not count. */
    lh_test_check_eq(test, lh_mb_image_store(&p.image, &p.reads[0], again, 6, 6000), 0);
    /* Still stamped: it is fresh. */
    lh_test_check_eq(test, lh_mb_image_get_updated_us(&p.image, 0), 6000U);
    lh_test_check_eq(test, lh_mb_image_store(&p.image, &p.reads[0], moved, 6, 7000), 1);
    lh_test_check(test, !lh_mb_image_is_value_changed(&p.image, 0));
    lh_test_check(test, !lh_mb_image_is_value_changed(&p.image, 1));
    /* The high word of the 32-bit value. */
    lh_test_check(test, lh_mb_image_is_value_changed(&p.image, 2));
    planned_deinit(&p);
}

lh_void
lh_mb_image_going_stale_and_coming_back_are_changes(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);
    const lh_u16_t answer[] = {100, 101, 0, 0, 7, 8};

    lh_mb_image_store(&p.image, &p.reads[0], answer, 6, 5000);
    lh_mb_image_clear_value_changed(&p.image, 0);
    lh_test_check_eq(test, lh_mb_image_fail(&p.image, &p.reads[0], lh_mb_value_stale), 3);
    lh_test_check(test, lh_mb_image_is_value_changed(&p.image, 0));
    lh_mb_image_clear_value_changed(&p.image, 0);
    /* Stale again. */
    lh_test_check_eq(test, lh_mb_image_fail(&p.image, &p.reads[0], lh_mb_value_stale), 0);
    /* The same words, but fresh again. */
    lh_test_check_eq(test, lh_mb_image_store(&p.image, &p.reads[0], answer, 6, 6000), 3);
    /* Never read: nothing to go stale. */
    lh_test_check_eq(test, lh_mb_image_fail(&p.image, &p.reads[1], lh_mb_value_stale), 0);
    planned_deinit(&p);
}

/* -- A read for an answer outside the plan ---------------------------------------
   The read-back after a write, the answer to a gateway client: the image takes what
   lies wholly inside, and half a 32-bit value is not a value. */

lh_void
lh_mb_image_an_answer_outside_the_plan_stores_the_wants_wholly_inside_it(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);
    lh_mb_read_t read;

    /* 11..15. */
    lh_test_require(test, lh_mb_image_try_copy_read(&p.image, 11, 5, &read));
    lh_test_check_eq(test, lh_mb_read_get_first(&read), 1);
    lh_test_check_eq(test, lh_mb_read_get_last(&read), 2);
    const lh_u16_t answer[] = {55, 0, 0, 0x1111, 0x2222};
    lh_test_check_eq(test, lh_mb_image_store(&p.image, &read, answer, 5, 9000), 2);
    lh_test_check_eq(test, lh_mb_image_get_value(&p.image, 1)[0], 55);
    lh_test_check_eq(test, lh_mb_image_get_value(&p.image, 2)[1], 0x2222);
    /* 10 is not in it. */
    lh_test_check_eq(test, lh_mb_image_get_value_status(&p.image, 0), lh_mb_value_unread);
    planned_deinit(&p);
}

lh_void
lh_mb_image_half_a_value_or_a_gap_is_no_read(lh_test_t *test)
{
    planned_t p;

    planned_init(test, &p);
    lh_mb_read_t read;

    /* The high word alone. */
    lh_test_check(test, !lh_mb_image_try_copy_read(&p.image, 15, 1, &read));
    /* The low word alone. */
    lh_test_check(test, !lh_mb_image_try_copy_read(&p.image, 14, 1, &read));
    /* The gap. */
    lh_test_check(test, !lh_mb_image_try_copy_read(&p.image, 12, 2, &read));
    /* Nothing there. */
    lh_test_check(test, !lh_mb_image_try_copy_read(&p.image, 100, 10, &read));
    /* The last register. */
    lh_test_require(test, lh_mb_image_try_copy_read(&p.image, 65535, 1, &read));
    lh_test_check_eq(test, lh_mb_read_get_first(&read), 3);
    /* The next want after the gap. */
    lh_test_check_eq(test, lh_mb_image_find_from(&p.image, 12), 2);
    planned_deinit(&p);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_mb_image, starts_with_every_value_unread),
    lh_test_entry_of(lh_mb_image, finds_a_want_by_any_of_its_registers),
    lh_test_entry_of(lh_mb_image, an_answer_lands_in_the_wants_it_covers),
    lh_test_entry_of(lh_mb_image, a_failed_read_keeps_the_values_and_says_they_are_old),
    lh_test_entry_of(lh_mb_image, a_refusal_marks_the_wants_refused),
    lh_test_entry_of(lh_mb_image, an_answer_too_short_for_a_want_does_not_store_it),
    lh_test_entry_of(lh_mb_image, assigning_again_starts_over),
    lh_test_entry_of(lh_mb_image, the_first_answer_changes_every_want_it_brings),
    lh_test_entry_of(lh_mb_image,
                     the_same_words_again_change_nothing_and_one_new_word_changes_its_want),
    lh_test_entry_of(lh_mb_image, going_stale_and_coming_back_are_changes),
    lh_test_entry_of(lh_mb_image, an_answer_outside_the_plan_stores_the_wants_wholly_inside_it),
    lh_test_entry_of(lh_mb_image, half_a_value_or_a_gap_is_no_read),
};

const lh_test_list_t lh_core_net_modbus_image_tests = lh_test_list_initializer(entries);
