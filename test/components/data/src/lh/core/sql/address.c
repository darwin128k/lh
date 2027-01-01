#include <lh/core/sql/address.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* A driver table only to be pointed at: an address compares drivers by address. */
static const lh_sql_driver_t k_driver_a = {0};
static const lh_sql_driver_t k_driver_b = {0};

lh_void
fill(lh_sql_address_t *address)
{
    lh_sql_address_set_driver(address, &k_driver_a);
    lh_str_assign_view(lh_sql_address_get_host_mut(address), lh_str_view_lit("db.local"));
    lh_str_assign_view(lh_sql_address_get_user_mut(address), lh_str_view_lit("game"));
    lh_str_assign_view(lh_sql_address_get_password_mut(address), lh_str_view_lit("secret"));
    lh_str_assign_view(lh_sql_address_get_database_mut(address), lh_str_view_lit("stats"));
    lh_sql_address_set_port(address, 3307U);
}

lh_void
sql_address_init_names_nothing(lh_test_t *test)
{
    lh_sql_address_t address;
    lh_sql_address_init(&address);
    lh_test_check(test, !lh_sql_address_is_set(&address));
    lh_test_check(test, lh_str_is_empty(lh_sql_address_get_host(&address)));
    lh_test_check_eq(test, lh_sql_address_get_port(&address), 0U);
    lh_sql_address_deinit(&address);
}

lh_void
sql_address_assign_copies_and_is_equal_compares_every_field(lh_test_t *test)
{
    lh_sql_address_t a;
    lh_sql_address_init(&a);
    lh_sql_address_t b;
    lh_sql_address_init(&b);
    fill(&a);
    lh_test_check(test, lh_sql_address_is_set(&a));
    lh_test_check(test, !lh_sql_address_is_equal(&a, &b));

    lh_sql_address_assign(&b, &a);
    lh_test_check(test, lh_sql_address_is_equal(&a, &b));
    lh_test_check_text_eq(test, lh_str_get_data(lh_sql_address_get_password(&b)), "secret");

    lh_str_assign_view(lh_sql_address_get_password_mut(&b), lh_str_view_lit("other"));
    lh_test_check(test, !lh_sql_address_is_equal(&a, &b));
    lh_sql_address_assign(&b, &a);
    lh_sql_address_set_port(&b, 0U);
    lh_test_check(test, !lh_sql_address_is_equal(&a, &b));
    lh_sql_address_assign(&b, &a);
    lh_sql_address_set_driver(&b, &k_driver_b);
    lh_test_check(test, !lh_sql_address_is_equal(&a, &b));

    lh_sql_address_deinit(&a);
    lh_sql_address_deinit(&b);
}

lh_void
sql_address_clear_forgets_everything(lh_test_t *test)
{
    lh_sql_address_t address;
    lh_sql_address_init(&address);
    fill(&address);
    lh_sql_address_clear(&address);
    lh_test_check(test, !lh_sql_address_is_set(&address));
    lh_test_check(test, lh_str_is_empty(lh_sql_address_get_password(&address)));
    lh_test_check(test, lh_str_is_empty(lh_sql_address_get_database(&address)));
    lh_test_check_eq(test, lh_sql_address_get_port(&address), 0U);
    lh_sql_address_deinit(&address);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(sql_address, init_names_nothing),
    lh_test_entry_of(sql_address, assign_copies_and_is_equal_compares_every_field),
    lh_test_entry_of(sql_address, clear_forgets_everything),
};

const lh_test_list_t lh_core_sql_address_tests = lh_test_list_initializer(entries);
