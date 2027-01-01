#include <lh/core/spsc.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
spsc_rejects_invalid_capacity_and_rejects_newest_when_full(lh_test_t *test)
{
    lh_uint_t storage[8];
    const lh_uint_t newest = 8u;

    lh_test_check_eq(test, lh_spsc_create(storage, 3, sizeof(storage[0])), lh_null);

    lh_spsc_t *queue = lh_spsc_create(storage, 8, sizeof(storage[0]));

    lh_test_require_ne(test, queue, lh_null);
    lh_test_check_eq(test, lh_spsc_peek(queue), lh_null);
    for (lh_uint_t i = 0u; i < 8u; ++i)
    {
        lh_test_require(test, lh_spsc_push(queue, &i));
    }
    lh_test_check(test, !lh_spsc_push(queue, &newest));
    for (lh_uint_t i = 0u; i < 8u; ++i)
    {
        const lh_uint_t *item = lh_spsc_peek(queue);

        lh_test_require_ne(test, item, lh_null);
        lh_test_check_eq(test, *item, i);
        lh_spsc_release(queue);
    }
    lh_test_check_eq(test, lh_spsc_peek(queue), lh_null);
    lh_spsc_destroy(queue);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(spsc, rejects_invalid_capacity_and_rejects_newest_when_full),
};

const lh_test_list_t lh_core_spsc_tests = lh_test_list_initializer(entries);
