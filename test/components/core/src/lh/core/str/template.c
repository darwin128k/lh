#include <string.h>

#include <lh/core/str/template.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

#include <string.h>

struct value
{
    const char *name;
    const char *text;
};

typedef struct value value_t;

struct values
{
    const value_t *items;
    lh_usize_t count;
};

typedef struct values values_t;

lh_bool_t
lookup(lh_ptr user, const lh_str_view_t *name, lh_str_view_t *value_t)
{
    const values_t *known = (const values_t *)user;

    for (lh_usize_t i = 0; i < known->count; ++i)
    {
        if (strlen(known->items[i].name) == lh_str_view_get_size(name) &&
            memcmp(known->items[i].name, lh_str_view_get_data(name), lh_str_view_get_size(name)) ==
                0)
        {
            lh_str_view_init(value_t, known->items[i].text);
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

/* The expansion of `pattern` is `expected`, or fails when that is null. */
lh_void
check_expand(lh_test_t *test, const char *pattern, const value_t *items, lh_usize_t count,
             const char *expected)
{
    values_t known = {items, count};
    lh_str_view_t view;
    lh_str_t out;

    lh_str_view_init(&view, pattern);
    lh_str_init(&out);
    lh_test_check_eq(test, lh_str_template_try_expand(&view, lookup, &known, &out),
                     expected != lh_null);
    if (expected != lh_null)
    {
        lh_test_check_text_eq(test, lh_str_get_data(&out), expected);
    }
    else
    {
        lh_test_check_eq(test, lh_str_get_size(&out), 0U);
    }
    lh_str_deinit(&out);
}

lh_bool_t
is_name(const char *text)
{
    lh_str_view_t view;

    lh_str_view_init(&view, text);
    return lh_str_template_is_name(&view) != lh_bool_false;
}

lh_void
lh_str_template_replaces_every_token(lh_test_t *test)
{
    const value_t known[] = {{"game", "/srv/hl"}, {"mod", "cstrike"}, {"empty", ""}};

    check_expand(test, "{game}/{mod}/maps", known, sizeof(known) / sizeof(known[0]),
                 "/srv/hl/cstrike/maps");
    check_expand(test, "{game}{mod}", known, sizeof(known) / sizeof(known[0]), "/srv/hlcstrike");
    check_expand(test, "a{empty}b", known, sizeof(known) / sizeof(known[0]), "ab");
    check_expand(test, "plain", known, sizeof(known) / sizeof(known[0]), "plain");
    check_expand(test, "", known, sizeof(known) / sizeof(known[0]), "");
}

lh_void
lh_str_template_fails_on_stray_braces_and_unknown_names(lh_test_t *test)
{
    const value_t known[] = {{"game", "/srv/hl"}};

    check_expand(test, "{nope}/x", known, sizeof(known) / sizeof(known[0]), lh_null);
    check_expand(test, "{game", known, sizeof(known) / sizeof(known[0]), lh_null);
    check_expand(test, "game}", known, sizeof(known) / sizeof(known[0]), lh_null);
    check_expand(test, "{game}}", known, sizeof(known) / sizeof(known[0]), lh_null);
    check_expand(test, "{}", known, sizeof(known) / sizeof(known[0]), lh_null);
}

lh_void
lh_str_template_names_are_word_characters(lh_test_t *test)
{
    lh_test_check(test, is_name("game"));
    lh_test_check(test, is_name("Map_2"));
    lh_test_check(test, !is_name(""));
    lh_test_check(test, !is_name("a-b"));
    lh_test_check(test, !is_name("a b"));
    lh_test_check(test, !is_name("{a}"));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_str_template, replaces_every_token),
    lh_test_entry_of(lh_str_template, fails_on_stray_braces_and_unknown_names),
    lh_test_entry_of(lh_str_template, names_are_word_characters),
};

const lh_test_list_t lh_core_str_template_tests = lh_test_list_initializer(entries);
