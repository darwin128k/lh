#include <string.h>

#include <lh/core/http/char.h>
#include <lh/core/http/target.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* The copy of `target` into `capacity` bytes; the error comes back, the path in `out`. */
lh_http_target_error_t
copy_into(lh_test_t *test, const char *target, lh_usize_t capacity, lh_char_t *out)
{
    lh_str_view_t view;
    lh_str_view_init(&view, target);
    lh_http_target_error_t error = 99;
    memset(out, 'x', capacity);
    const lh_usize_t n = lh_http_target_try_copy_path(&view, out, capacity, &error);
    lh_test_check_eq(test, out[n], '\0');
    return error;
}

lh_void
check_path(lh_test_t *test, const char *target, lh_usize_t capacity, const char *path)
{
    lh_char_t out[64];
    lh_test_check_eq(test, copy_into(test, target, capacity, out), lh_http_target_error_none);
    lh_test_check_text_eq(test, out, path);
}

lh_void
check_error(lh_test_t *test, const char *target, lh_usize_t capacity, lh_http_target_error_t error)
{
    lh_char_t out[64];
    lh_test_check_eq(test, copy_into(test, target, capacity, out), error);
}

lh_http_target_error_t
path_error(const char *path)
{
    lh_str_view_t view;
    lh_str_view_init(&view, path);
    return lh_http_target_get_path_error(&view);
}

lh_void
http_target_try_copy_path_decodes_once_and_drops_query_and_fragment(lh_test_t *test)
{
    check_path(test, "/maps/de_dust2.bsp", 64U, "maps/de_dust2.bsp");
    check_path(test, "/maps/a%20b.bsp?x=1", 64U, "maps/a b.bsp");
    check_path(test, "/sound/x.wav#top", 64U, "sound/x.wav");
    check_path(test, "/a%2541", 64U, "a%41");
    check_error(test, "/maps/x.bsp", 64U, lh_http_target_error_none);
}

lh_void
http_target_try_copy_path_refuses_what_the_decode_refuses(lh_test_t *test)
{
    check_error(test, "", 64U, lh_http_target_error_bad_target);
    check_error(test, "/", 64U, lh_http_target_error_bad_target);
    check_error(test, "maps/x.bsp", 64U, lh_http_target_error_bad_target);
    check_error(test, "/maps/x.bsp%", 64U, lh_http_target_error_bad_encoding);
    check_error(test, "/maps/x%zz", 64U, lh_http_target_error_bad_encoding);
    check_error(test, "/maps%2fx.bsp", 64U, lh_http_target_error_encoded_separator);
    check_error(test, "/maps%00x", 64U, lh_http_target_error_encoded_separator);
    check_error(test, "/maps/a%5cb.bsp", 64U, lh_http_target_error_bad_char);
    check_error(test, "/maps/a%3ab", 64U, lh_http_target_error_bad_char);
    check_error(test, "/maps/a%7fb", 64U, lh_http_target_error_bad_char);
    check_error(test, "/abcdef", 6U, lh_http_target_error_too_long);
    check_path(test, "/abcde", 6U, "abcde");
}

lh_void
http_target_try_copy_path_refuses_unsafe_components(lh_test_t *test)
{
    check_error(test, "/maps//x.bsp", 64U, lh_http_target_error_empty_component);
    check_error(test, "/maps/", 64U, lh_http_target_error_empty_component);
    check_error(test, "/maps/.x.bsp", 64U, lh_http_target_error_hidden_or_dot);
    check_error(test, "/maps/../x", 64U, lh_http_target_error_hidden_or_dot);
    check_error(test, "/maps./x", 64U, lh_http_target_error_trailing_dot_or_space);
    check_error(test, "/maps%20/x", 64U, lh_http_target_error_trailing_dot_or_space);
    check_error(test, "/MAPS~1/x", 64U, lh_http_target_error_short_name);
    check_error(test, "/maps~x/y", 64U, lh_http_target_error_none);
}

lh_void
http_target_get_path_error_checks_each_component(lh_test_t *test)
{
    lh_test_check_eq(test, path_error("a/b/c.txt"), lh_http_target_error_none);
    lh_test_check_eq(test, path_error(""), lh_http_target_error_empty_component);
    lh_test_check_eq(test, path_error("a/.b"), lh_http_target_error_hidden_or_dot);
    lh_test_check_eq(test, path_error("a /b"), lh_http_target_error_trailing_dot_or_space);
    lh_test_check_eq(test, path_error("a/b~9"), lh_http_target_error_short_name);
}

lh_void
http_target_error_get_name_names_every_error(lh_test_t *test)
{
    lh_test_check_text_eq(test, lh_http_target_error_get_name(lh_http_target_error_none), "none");
    lh_test_check_text_eq(test, lh_http_target_error_get_name(lh_http_target_error_bad_encoding),
                          "bad_encoding");
    lh_test_check_text_eq(test, lh_http_target_error_get_name(lh_http_target_error_too_long),
                          "uri_too_long");
    lh_test_check_text_eq(test,
                          lh_http_target_error_get_name(lh_http_target_error_trailing_dot_or_space),
                          "trailing_dot_or_space");
    lh_test_check_text_eq(test, lh_http_target_error_get_name(200), "unknown");
}

lh_void
http_is_name_char_refuses_controls_del_and_windows_reserved(lh_test_t *test)
{
    lh_test_check(test, lh_http_is_name_char('a'));
    lh_test_check(test, lh_http_is_name_char(' '));
    lh_test_check(test, lh_http_is_name_char((lh_char_t)0xE9));
    lh_test_check(test, !lh_http_is_name_char('\0'));
    lh_test_check(test, !lh_http_is_name_char('\x1f'));
    lh_test_check(test, !lh_http_is_name_char('\x7f'));
    for (const char *c = "\\:*?\"<>|"; *c != '\0'; ++c)
    {
        lh_test_at(test, *c);
        lh_test_check(test, !lh_http_is_name_char(*c));
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_target_try_copy_path, decodes_once_and_drops_query_and_fragment),
    lh_test_entry_of(http_target_try_copy_path, refuses_what_the_decode_refuses),
    lh_test_entry_of(http_target_try_copy_path, refuses_unsafe_components),
    lh_test_entry_of(http_target_get_path_error, checks_each_component),
    lh_test_entry_of(http_target_error_get_name, names_every_error),
    lh_test_entry_of(http_is_name_char, refuses_controls_del_and_windows_reserved),
};

const lh_test_list_t lh_core_http_target_tests = lh_test_list_initializer(entries);
