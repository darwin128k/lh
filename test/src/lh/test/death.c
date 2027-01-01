#include <lh/test/death.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <lh/test/death/child.h>

/** The test whose checks are counted, and the number of its next one. */
static const lh_test_entry_t *the_entry = lh_null;
static lh_uint_t the_index = 0u;

/** A program started as a child runs one check only. */
static lh_bool_t the_program_is_child = lh_bool_false;
static lh_uint_t the_child_index = 0u;

lh_void
lh_test_death_set_child(lh_uint_t index)
{
    the_program_is_child = lh_bool_true;
    the_child_index = index;
}

lh_void
lh_test_death_survive(lh_void)
{
    fflush(stderr);
    _Exit(0);
}

lh_void
lh_test_death_child_append(lh_test_death_child_t *self, const lh_char_t *bytes, lh_usize_t size)
{
    const lh_usize_t room = LH_TEST_DEATH_CHILD_OUTPUT_MAX - self->size;
    const lh_usize_t kept = size < room ? size : room;

    memcpy(self->output + self->size, bytes, kept);
    self->size += kept;
    self->output[self->size] = '\0';
}

lh_bool_t
lh_test_death_begin(lh_test_t *test, lh_str_cptr text, lh_str_cptr file, lh_uint_t line,
                    lh_str_cptr expression)
{
    static lh_test_death_child_t child;
    static lh_char_t note[LH_TEST_DEATH_CHILD_OUTPUT_MAX + 256U];
    lh_test_failure_t failure;

    if (lh_test_get_entry(test) != the_entry)
    {
        the_entry = lh_test_get_entry(test);
        the_index = 0u;
    }

    const lh_uint_t index = the_index++;

    if (the_program_is_child)
    {
        return index == the_child_index;
    }
    child.started = lh_bool_false;
    child.survived = lh_bool_false;
    child.size = 0u;
    child.output[0] = '\0';
    if (lh_test_death_child_start(&child, the_entry, index))
    {
        return lh_bool_true;
    }
    if (!child.started)
    {
        snprintf(note, sizeof(note), "no child process");
    }
    else if (child.survived)
    {
        snprintf(note, sizeof(note), "did not die; stderr: %s", child.output);
    }
    else if (strstr(child.output, text) == NULL)
    {
        snprintf(note, sizeof(note), "died without the text %.100s; stderr: %s", text,
                 child.output);
    }
    else
    {
        return lh_bool_false;
    }
    lh_test_failure_init(&failure, file, line, expression, lh_null, lh_null);
    lh_test_failure_set_note(&failure, note);
    lh_test_fail(test, &failure);
    return lh_bool_false;
}
