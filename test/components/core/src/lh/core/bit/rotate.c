#include <lh/core/bit/rotate.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
util_bit_rotate_left_u32_by_one(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_rotate_left_u32(0x80000001u, 1U), 0x00000003u);
}

lh_void
util_bit_rotate_right_u32_inverts_left(lh_test_t *test)
{
    const lh_u32_t x = 0x12345678u;
    lh_test_check_eq(test, lh_bit_rotate_right_u32(lh_bit_rotate_left_u32(x, 7U), 7U), x);
}

lh_void
util_bit_rotate_u32_by_zero_and_width_are_noop(lh_test_t *test)
{
    const lh_u32_t x = 0xA5A5A5A5u;
    lh_test_check_eq(test, lh_bit_rotate_left_u32(x, 0U), x);
    lh_test_check_eq(test, lh_bit_rotate_left_u32(x, 32U), x);
    lh_test_check_eq(test, lh_bit_rotate_right_u32(x, 0U), x);
    lh_test_check_eq(test, lh_bit_rotate_right_u32(x, 32U), x);
}

lh_void
util_bit_rotate_left_u64_by_one(lh_test_t *test)
{
    lh_test_check_eq(test, lh_bit_rotate_left_u64(0x8000000000000001ULL, 1U),
                     0x0000000000000003ULL);
}

lh_void
util_bit_rotate_right_u64_inverts_left(lh_test_t *test)
{
    const lh_u64_t x = 0x0123456789ABCDEFULL;
    lh_test_check_eq(test, lh_bit_rotate_right_u64(lh_bit_rotate_left_u64(x, 13U), 13U), x);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(util_bit_rotate, left_u32_by_one),
    lh_test_entry_of(util_bit_rotate, right_u32_inverts_left),
    lh_test_entry_of(util_bit_rotate, u32_by_zero_and_width_are_noop),
    lh_test_entry_of(util_bit_rotate, left_u64_by_one),
    lh_test_entry_of(util_bit_rotate, right_u64_inverts_left),
};

const lh_test_list_t lh_core_bit_rotate_tests = lh_test_list_initializer(entries);
