/**
 * @file block.c
 * @brief Bytes with their own room.
 */

#include <lh/test/block.h>
#include <lh/test/list.h>

lh_void
test_block_is_put_together_and_resized(lh_test_t *test)
{
    lh_test_block_t block = lh_test_block_of(1U, 2U);

    lh_test_block_append(&block, "\x03\x04", 2U);
    lh_test_block_append_byte(&block, 5U);
    lh_test_check_block_eq(test, block, lh_test_block_of(1U, 2U, 3U, 4U, 5U));
    lh_test_block_resize(&block, 2U);
    lh_test_block_resize(&block, 4U);
    lh_test_check_block_eq(test, block, lh_test_block_of(1U, 2U, 0U, 0U));
    lh_test_block_clear(&block);
    lh_test_check_eq(test, block.size, 0U);
    lh_test_check_block_eq(test, lh_test_block_from_byte(7U, 3U), lh_test_block_of(7U, 7U, 7U));
}

lh_void
test_block_shows_its_bytes_as_a_view(lh_test_t *test)
{
    const lh_test_block_t block = lh_test_block_of(1U, 2U, 3U);
    const lh_memory_view_t view = lh_test_block_get_view(&block);

    lh_test_check_eq(test, lh_memory_view_get_size(&view), 3U);
    lh_test_check_eq(test, lh_memory_view_get_data(&view), block.data);
}

lh_void
test_block_says_when_something_did_not_fit(lh_test_t *test)
{
    lh_test_block_t block = lh_test_block_from_byte(1U, LH_TEST_BLOCK_CAPACITY);

    lh_test_check(test, !block.cut);
    lh_test_block_append_byte(&block, 1U);
    lh_test_check(test, block.cut);
    lh_test_check_eq(test, block.size, LH_TEST_BLOCK_CAPACITY);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_block, is_put_together_and_resized),
    lh_test_entry_of(test_block, shows_its_bytes_as_a_view),
    lh_test_entry_of(test_block, says_when_something_did_not_fit),
};

const lh_test_list_t lh_test_block_tests = lh_test_list_initializer(entries);
