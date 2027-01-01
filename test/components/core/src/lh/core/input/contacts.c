#include <lh/core/input/contacts.h>
#include <lh/core/input/contacts/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
input_contacts_the_empty_initializer_is_what_init_leaves(lh_test_t *test)
{
    lh_input_contacts_t initialized = lh_input_contacts_empty_initializer();
    lh_input_pointer_id_t pointer = 9U;

    lh_input_contacts_t contacts;
    lh_input_contacts_init(lh_addr_of(contacts));
    lh_test_check_eq(test, lh_input_contacts_get_count(lh_addr_of(contacts)), 0U);
    lh_test_check_eq(test, lh_input_contacts_get_count(lh_addr_of(initialized)), 0U);
    /* Contact id 0 of an empty table found a pointer. */
    lh_test_check(test, !lh_input_contacts_find(lh_addr_of(initialized), 0U, lh_addr_of(pointer)));
    /* A miss wrote the out. */
    lh_test_check_eq(test, pointer, 9U);
}

/* Win32 pointer ids are large and sparse; the pointer ids are 1, 2, 3 in the order
   the contacts went down, and 0 stays the mouse's. */
lh_void
input_contacts_contacts_take_the_lowest_free_ids_from_one(lh_test_t *test)
{
    lh_input_pointer_id_t pointer = 0U;

    lh_input_contacts_t contacts;
    lh_input_contacts_init(lh_addr_of(contacts));
    lh_test_require(test, lh_input_contacts_take(lh_addr_of(contacts), 1123U,
                                                 lh_input_device_kind_touch, lh_addr_of(pointer)));
    lh_test_check_eq(test, pointer, 1U);
    lh_test_require(test, lh_input_contacts_take(lh_addr_of(contacts), 7U, lh_input_device_kind_pen,
                                                 lh_addr_of(pointer)));
    lh_test_check_eq(test, pointer, 2U);
    lh_test_require(test, lh_input_contacts_find(lh_addr_of(contacts), 1123U, lh_addr_of(pointer)));
    lh_test_check_eq(test, pointer, 1U);
    lh_test_check_eq(test, lh_input_contacts_get_device_kind_v(lh_addr_of(contacts), 2U),
                     lh_input_device_kind_pen);
    lh_test_check_eq(test, lh_input_contacts_get_count(lh_addr_of(contacts)), 2U);
}

lh_void
input_contacts_a_second_down_of_one_contact_keeps_its_id(lh_test_t *test)
{
    lh_input_pointer_id_t pointer = 0U;

    lh_input_contacts_t contacts;
    lh_input_contacts_init(lh_addr_of(contacts));
    lh_test_require(test, lh_input_contacts_take(lh_addr_of(contacts), 40U,
                                                 lh_input_device_kind_touch, lh_addr_of(pointer)));
    lh_test_require(test, lh_input_contacts_take(lh_addr_of(contacts), 40U,
                                                 lh_input_device_kind_touch, lh_addr_of(pointer)));
    lh_test_check_eq(test, pointer, 1U);
    lh_test_check_eq(test, lh_input_contacts_get_count(lh_addr_of(contacts)), 1U);
}

lh_void
input_contacts_a_released_id_goes_to_the_next_contact(lh_test_t *test)
{
    lh_input_pointer_id_t pointer = 0U;

    lh_input_contacts_t contacts;
    lh_input_contacts_init(lh_addr_of(contacts));
    (lh_void) lh_input_contacts_take(lh_addr_of(contacts), 10U, lh_input_device_kind_touch,
                                     lh_addr_of(pointer));
    (lh_void) lh_input_contacts_take(lh_addr_of(contacts), 11U, lh_input_device_kind_touch,
                                     lh_addr_of(pointer));
    lh_input_contacts_release(lh_addr_of(contacts), 1U);
    lh_test_check(test, !lh_input_contacts_find(lh_addr_of(contacts), 10U, lh_addr_of(pointer)));
    lh_test_check_eq(test, lh_input_contacts_get_device_kind_v(lh_addr_of(contacts), 1U),
                     lh_input_device_kind_none);
    lh_test_require(test, lh_input_contacts_take(lh_addr_of(contacts), 12U,
                                                 lh_input_device_kind_touch, lh_addr_of(pointer)));
    lh_test_check_eq(test, pointer, 1U);
    lh_input_contacts_release(lh_addr_of(contacts), 0U);
    lh_input_contacts_release(lh_addr_of(contacts), LH_INPUT_POINTER_MAX);
    /* The mouse's id or one past the table released a contact. */
    lh_test_check_eq(test, lh_input_contacts_get_count(lh_addr_of(contacts)), 2U);
}

lh_void
input_contacts_a_contact_past_the_ids_gets_none(lh_test_t *test)
{
    lh_input_pointer_id_t pointer = 0U;

    lh_input_contacts_t contacts;
    lh_input_contacts_init(lh_addr_of(contacts));
    for (lh_input_contact_id_t contact = 0U; contact + 1U < LH_INPUT_POINTER_MAX; ++contact)
    {
        lh_test_require(test,
                        lh_input_contacts_take(lh_addr_of(contacts), 100U + contact,
                                               lh_input_device_kind_touch, lh_addr_of(pointer)));
    }
    pointer = 0U;
    lh_test_check(test, !lh_input_contacts_take(lh_addr_of(contacts), 999U,
                                                lh_input_device_kind_touch, lh_addr_of(pointer)));
    lh_test_check_eq(test, pointer, 0U);
    lh_test_check(test, !lh_input_contacts_find(lh_addr_of(contacts), 999U, lh_addr_of(pointer)));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(input_contacts, the_empty_initializer_is_what_init_leaves),
    lh_test_entry_of(input_contacts, contacts_take_the_lowest_free_ids_from_one),
    lh_test_entry_of(input_contacts, a_second_down_of_one_contact_keeps_its_id),
    lh_test_entry_of(input_contacts, a_released_id_goes_to_the_next_contact),
    lh_test_entry_of(input_contacts, a_contact_past_the_ids_gets_none),
};

const lh_test_list_t lh_core_input_contacts_tests = lh_test_list_initializer(entries);
