#include <lh/core/str/template.h>
#include <lh/core/str/template/registry.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_str_view_t
registry_view(const char *text)
{
    lh_str_view_t out;

    lh_str_view_init(&out, text);
    return out;
}

lh_bool_t
add(lh_str_template_registry_t *registry, lh_ptr owner, const char *name, const char *value)
{
    const lh_str_view_t name_view = registry_view(name);
    const lh_str_view_t value_view = registry_view(value);

    return lh_str_template_registry_try_add(registry, owner, &name_view, &value_view) !=
           lh_bool_false;
}

lh_bool_t
test_remove(lh_str_template_registry_t *registry, lh_ptr owner, const char *name)
{
    const lh_str_view_t name_view = registry_view(name);

    return lh_str_template_registry_try_remove(registry, owner, &name_view) != lh_bool_false;
}

lh_test_string_t
value_of(const lh_str_template_registry_t *registry, const char *name)
{
    const lh_str_view_t name_view = registry_view(name);
    lh_str_view_t value;

    if (!lh_str_template_registry_try_get_value(registry, &name_view, &value))
    {
        return lh_test_string_from("<none>");
    }
    return lh_test_string_from_bytes(lh_str_view_get_data(&value), lh_str_view_get_size(&value));
}

lh_void
lh_str_template_registry_names_are_unique_and_valid(lh_test_t *test)
{
    int a = 0;
    int b = 0;

    lh_str_template_registry_t registry;
    lh_str_template_registry_init(&registry);
    lh_test_check(test, add(&registry, &a, "maps", "/srv/maps"));
    lh_test_check(test, !add(&registry, &b, "maps", "/elsewhere"));
    lh_test_check(test, !add(&registry, &a, "bad-name", "/x"));
    lh_test_check(test, !add(&registry, &a, "", "/x"));
    lh_test_check_eq(test, lh_str_template_registry_get_count(&registry), 1U);
    lh_test_check_string_eq(test, value_of(&registry, "maps"), "/srv/maps");
    lh_test_check_string_eq(test, value_of(&registry, "Maps"), "<none>");
    lh_str_template_registry_deinit(&registry);
}

lh_void
lh_str_template_registry_only_the_owner_removes_by_name(lh_test_t *test)
{
    int a = 0;
    int b = 0;

    lh_str_template_registry_t registry;
    lh_str_template_registry_init(&registry);
    lh_test_check(test, add(&registry, &a, "maps", "/srv/maps"));
    lh_test_check(test, !test_remove(&registry, &b, "maps"));
    lh_test_check(test, !test_remove(&registry, &a, "sounds"));
    lh_test_check(test, test_remove(&registry, &a, "maps"));
    lh_test_check_string_eq(test, value_of(&registry, "maps"), "<none>");
    lh_str_template_registry_deinit(&registry);
}

lh_void
lh_str_template_registry_remove_owner_takes_all_of_theirs(lh_test_t *test)
{
    int a = 0;
    int b = 0;

    lh_str_template_registry_t registry;
    lh_str_template_registry_init(&registry);
    lh_test_check(test, add(&registry, &a, "one", "1"));
    lh_test_check(test, add(&registry, &b, "two", "2"));
    lh_test_check(test, add(&registry, &a, "three", "3"));
    lh_str_template_registry_remove_owner(&registry, &a);
    lh_test_check_eq(test, lh_str_template_registry_get_count(&registry), 1U);
    lh_test_check_string_eq(test, value_of(&registry, "two"), "2");
    lh_test_check_string_eq(test, value_of(&registry, "one"), "<none>");
    lh_str_template_registry_deinit(&registry);
}

lh_void
lh_str_template_registry_feeds_an_expansion(lh_test_t *test)
{
    int a = 0;
    const lh_str_view_t pattern = registry_view("{root}/{sub}");

    lh_str_template_registry_t registry;
    lh_str_template_registry_init(&registry);
    lh_str_t out;
    lh_str_init(&out);
    lh_test_check(test, add(&registry, &a, "root", "/srv"));
    lh_test_check(test, add(&registry, &a, "sub", "data"));
    lh_test_require(test, lh_str_template_try_expand(&pattern, lh_str_template_registry_lookup,
                                                     &registry, &out));
    lh_test_check_chars_eq(test, lh_str_get_data(&out), lh_str_get_size(&out), "/srv/data");
    lh_str_deinit(&out);
    lh_str_template_registry_deinit(&registry);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_str_template_registry, names_are_unique_and_valid),
    lh_test_entry_of(lh_str_template_registry, only_the_owner_removes_by_name),
    lh_test_entry_of(lh_str_template_registry, remove_owner_takes_all_of_theirs),
    lh_test_entry_of(lh_str_template_registry, feeds_an_expansion),
};

const lh_test_list_t lh_core_str_template_registry_tests = lh_test_list_initializer(entries);
