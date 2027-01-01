/**
 * @file death.c
 * @brief Statements that end the process, seen from outside it.
 */

#include <stdio.h>
#include <stdlib.h>

#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
test_death_say_and_exit(lh_void)
{
    fputs("number 42\nlast", stderr);
    fflush(stderr);
    _Exit(1);
}

lh_void
test_death_any_end_but_zero_is_one(lh_test_t *test)
{
    lh_test_check_death(test, abort());
    lh_test_check_death(test, _Exit(3));
}

lh_void
test_death_the_text_is_looked_for_in_stderr(lh_test_t *test)
{
    lh_test_check_death_with(test, test_death_say_and_exit(), "number 42");
    lh_test_check_death_with(test, test_death_say_and_exit(), "last");
}

lh_void
test_death_the_child_changes_nothing_here(lh_test_t *test)
{
    int number = 1;

    lh_test_check_death(test, (number = 2, _Exit(1)));
    lh_test_check_eq(test, number, 1);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_death, any_end_but_zero_is_one),
    lh_test_entry_of(test_death, the_text_is_looked_for_in_stderr),
    lh_test_entry_of(test_death, the_child_changes_nothing_here),
};

const lh_test_list_t lh_test_death_tests = lh_test_list_initializer(entries);
