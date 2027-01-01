#include <string.h>

#include <lh/core/ini.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_str_view_t
ini_parser_view_of(const char *ini)
{
    lh_str_view_t view;

    lh_str_view_init_by_size(&view, ini, strlen(ini));
    return view;
}

/* Each entry as "[section]" or "section.key=value", on a line of its own. */
struct parsed
{
    lh_test_string_t entries;
    lh_ini_error_t error;
    lh_usize_t line;
};

typedef struct parsed parsed_t;

struct parsed
parser_parse(const char *ini)
{
    lh_ini_parser_t parser;
    lh_ini_parser_init(&parser, ini_parser_view_of(ini));

    struct parsed out;
    lh_test_string_clear(&out.entries);
    lh_ini_entry_t entry;
    while (lh_ini_parser_next(&parser, &entry))
    {
        if (lh_ini_entry_has_kind(&entry, lh_ini_entry_kind_section))
        {
            lh_test_string_append(&out.entries, "[");
            lh_test_string_append_string(
                &out.entries, lh_test_string_from_view(lh_ini_entry_get_section(&entry)));
            lh_test_string_append(&out.entries, "]");
        }
        else
        {
            lh_test_string_append_string(
                &out.entries, lh_test_string_from_view(lh_ini_entry_get_section(&entry)));
            lh_test_string_append(&out.entries, ".");
            lh_test_string_append_string(&out.entries,
                                         lh_test_string_from_view(lh_ini_entry_get_key(&entry)));
            lh_test_string_append(&out.entries, "=");
            lh_test_string_append_string(&out.entries,
                                         lh_test_string_from_view(lh_ini_entry_get_value(&entry)));
        }
        lh_test_string_append(&out.entries, "\n");
    }
    out.error = lh_ini_parser_get_error(&parser);
    out.line = lh_ini_parser_get_line(&parser);
    return out;
}

lh_void
ini_parser_reads_sections_and_pairs(lh_test_t *test)
{
    const struct parsed p = parser_parse("[server]\n"
                                         "host = 127.0.0.1\n"
                                         "port = 27015\n"
                                         "[log]\n"
                                         "level = debug\n");

    lh_test_check_string_eq(test, p.entries,
                            "[server]\n"
                            "server.host=127.0.0.1\n"
                            "server.port=27015\n"
                            "[log]\n"
                            "log.level=debug\n");
    lh_test_check_eq(test, p.error, lh_ini_error_none);
}

lh_void
ini_parser_trims_names_keys_and_values(lh_test_t *test)
{
    const struct parsed p = parser_parse("  [  server  ]  \n\t key\t=\t value with spaces \t\n");

    lh_test_check_string_eq(test, p.entries,
                            "[server]\n"
                            "server.key=value with spaces\n");
}

lh_void
ini_parser_reads_any_line_end(lh_test_t *test)
{
    const struct parsed p = parser_parse("[a]\r\nx=1\ry=2\nz=3");

    lh_test_check_string_eq(test, p.entries,
                            "[a]\n"
                            "a.x=1\n"
                            "a.y=2\n"
                            "a.z=3\n");
}

lh_void
ini_parser_skips_blank_lines_and_comments(lh_test_t *test)
{
    const struct parsed p = parser_parse("; top comment\n"
                                         "\n"
                                         "[a]\n"
                                         "   # indented comment\n"
                                         "   \t  \n"
                                         "k = v\n");

    lh_test_check_string_eq(test, p.entries,
                            "[a]\n"
                            "a.k=v\n");
}

lh_void
ini_parser_keeps_inline_semicolon_and_hash_in_value(lh_test_t *test)
{
    const struct parsed p = parser_parse("[a]\nk = x ; y # z\n");

    lh_test_check_string_eq(test, p.entries,
                            "[a]\n"
                            "a.k=x ; y # z\n");
}

lh_void
ini_parser_splits_at_first_equals(lh_test_t *test)
{
    const struct parsed p = parser_parse("[a]\nk = b = c\n");

    lh_test_check_string_eq(test, p.entries,
                            "[a]\n"
                            "a.k=b = c\n");
}

lh_void
ini_parser_allows_empty_value(lh_test_t *test)
{
    const struct parsed p = parser_parse("[a]\nk =\nj=   \n");

    lh_test_check_string_eq(test, p.entries,
                            "[a]\n"
                            "a.k=\n"
                            "a.j=\n");
}

lh_void
ini_parser_skips_utf8_bom(lh_test_t *test)
{
    const struct parsed p = parser_parse("\xEF\xBB\xBF[a]\nk=v\n");

    lh_test_check_string_eq(test, p.entries,
                            "[a]\n"
                            "a.k=v\n");
}

lh_void
ini_parser_empty_text_has_no_entries(lh_test_t *test)
{
    const struct parsed p = parser_parse("");

    lh_test_check_string_eq(test, p.entries, "");
    lh_test_check_eq(test, p.error, lh_ini_error_none);
    lh_test_check_eq(test, p.line, 0U);
}

lh_void
ini_parser_reads_pairs_before_first_header_in_global_section(lh_test_t *test)
{
    const struct parsed p = parser_parse("; comment\nk = v\n[a]\nx=y\n");

    lh_test_check_string_eq(test, p.entries,
                            ".k=v\n"
                            "[a]\n"
                            "a.x=y\n");
    lh_test_check_eq(test, p.error, lh_ini_error_none);
}

lh_void
ini_parser_reads_text_without_headers(lh_test_t *test)
{
    const struct parsed p = parser_parse("k = v\nother=1\n");

    lh_test_check_string_eq(test, p.entries,
                            ".k=v\n"
                            ".other=1\n");
    lh_test_check_eq(test, p.error, lh_ini_error_none);
}

lh_void
ini_parser_reports_unclosed_section(lh_test_t *test)
{
    const struct parsed p = parser_parse("[a]\nk=v\n[b\n");

    lh_test_check_string_eq(test, p.entries,
                            "[a]\n"
                            "a.k=v\n");
    lh_test_check_eq(test, p.error, lh_ini_error_bad_section);
    lh_test_check_eq(test, p.line, 3U);
}

lh_void
ini_parser_reports_text_after_section(lh_test_t *test)
{
    lh_test_check_eq(test, parser_parse("[a] ; comment\n").error, lh_ini_error_bad_section);
    lh_test_check_eq(test, parser_parse("[a]b]\n").error, lh_ini_error_bad_section);
    lh_test_check_eq(test, parser_parse("[\n").error, lh_ini_error_bad_section);
}

lh_void
ini_parser_reports_empty_section(lh_test_t *test)
{
    lh_test_check_eq(test, parser_parse("[]\n").error, lh_ini_error_empty_section);
    lh_test_check_eq(test, parser_parse("[   ]\n").error, lh_ini_error_empty_section);
}

lh_void
ini_parser_reports_missing_equals(lh_test_t *test)
{
    const struct parsed p = parser_parse("[a]\njust text\n");

    lh_test_check_eq(test, p.error, lh_ini_error_missing_equals);
    lh_test_check_eq(test, p.line, 2U);
}

lh_void
ini_parser_reports_empty_key(lh_test_t *test)
{
    lh_test_check_eq(test, parser_parse("[a]\n= v\n").error, lh_ini_error_empty_key);
    lh_test_check_eq(test, parser_parse("[a]\n  =\n").error, lh_ini_error_empty_key);
}

lh_void
ini_parser_stays_stopped_after_error(lh_test_t *test)
{
    const lh_str_view_t view = ini_parser_view_of("[a]\nbad\nk=v\n");
    lh_ini_parser_t parser;
    lh_ini_parser_init(&parser, view);
    lh_ini_entry_t entry;

    lh_test_require(test, lh_ini_parser_next(&parser, &entry));
    lh_test_check(test, !lh_ini_parser_next(&parser, &entry));
    lh_test_check(test, lh_ini_parser_has_error(&parser));
    lh_test_check(test, !lh_ini_parser_next(&parser, &entry));
    lh_test_check_eq(test, lh_ini_parser_get_line(&parser), 2U);
}

lh_void
ini_parser_names_section_of_error(lh_test_t *test)
{
    const lh_str_view_t view = ini_parser_view_of("[a]\nk=v\n[server]\nbad\n");
    lh_ini_parser_t parser;
    lh_ini_parser_init(&parser, view);

    lh_str_view_t section = lh_ini_parser_get_section(&parser);
    lh_test_check(test, lh_str_view_is_empty(&section));
    lh_ini_entry_t entry;
    while (lh_ini_parser_next(&parser, &entry))
    {
    }
    lh_test_require(test, lh_ini_parser_has_error(&parser));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_ini_parser_get_section(&parser)),
                            "server");
    lh_test_check_eq(test, lh_ini_parser_get_line(&parser), 4U);
}

lh_void
ini_parser_counts_lines_and_tags_entries_with_section(lh_test_t *test)
{
    const lh_str_view_t view = ini_parser_view_of("[a]\nk=v\n");
    lh_ini_parser_t parser;
    lh_ini_parser_init(&parser, view);

    lh_test_check_eq(test, lh_ini_parser_get_line(&parser), 0U);
    lh_ini_entry_t entry;
    lh_test_require(test, lh_ini_parser_next(&parser, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_ini_entry_get_section(&entry)), "a");
    lh_test_check_eq(test, lh_ini_parser_get_line(&parser), 1U);
    lh_test_require(test, lh_ini_parser_next(&parser, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_ini_entry_get_section(&entry)), "a");
    lh_test_check_eq(test, lh_ini_parser_get_line(&parser), 2U);
}

lh_void
ini_parser_line_at_end_counts_trailing_comments(lh_test_t *test)
{
    const struct parsed p = parser_parse("[a]\nk=v\n; tail\n\n");

    lh_test_check_eq(test, p.error, lh_ini_error_none);
    lh_test_check_eq(test, p.line, 4U);
}

lh_void
ini_parser_reports_bad_lines_in_global_section(lh_test_t *test)
{
    lh_test_check_eq(test, parser_parse("k=v\njust text\n").error, lh_ini_error_missing_equals);
    lh_test_check_eq(test, parser_parse("= v\n").error, lh_ini_error_empty_key);
}

lh_void
ini_entry_has_section_is_false_only_in_global_section(lh_test_t *test)
{
    const lh_str_view_t view = ini_parser_view_of("k=v\n[a]\nx=y\n");
    lh_ini_parser_t parser;
    lh_ini_parser_init(&parser, view);
    lh_ini_entry_t entry;

    lh_test_require(test, lh_ini_parser_next(&parser, &entry));
    lh_test_check(test, !lh_ini_entry_has_section(&entry));
    lh_test_require(test, lh_ini_parser_next(&parser, &entry));
    lh_test_check(test, lh_ini_entry_has_section(&entry));
    lh_test_require(test, lh_ini_parser_next(&parser, &entry));
    lh_test_check(test, lh_ini_entry_has_section(&entry));
}

lh_void
ini_parser_resumes_on_next_line_after_error_is_cleared(lh_test_t *test)
{
    const lh_str_view_t view = ini_parser_view_of("k=v\nbad\nx=y\n");
    lh_ini_parser_t parser;
    lh_ini_parser_init(&parser, view);
    lh_ini_entry_t entry;

    lh_test_require(test, lh_ini_parser_next(&parser, &entry));
    lh_test_require(test, !lh_ini_parser_next(&parser, &entry));
    lh_test_check_eq(test, lh_ini_parser_get_error(&parser), lh_ini_error_missing_equals);
    lh_ini_parser_set_error(&parser, lh_ini_error_none);
    lh_test_require(test, lh_ini_parser_next(&parser, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_ini_entry_get_key(&entry)), "x");
    lh_test_check_eq(test, lh_ini_parser_get_line(&parser), 3U);
    lh_test_check(test, !lh_ini_parser_next(&parser, &entry));
    lh_test_check(test, !lh_ini_parser_has_error(&parser));
}

lh_void
ini_error_get_message_describes_every_error(lh_test_t *test)
{
    lh_test_check_text_eq(test, lh_ini_error_get_message(lh_ini_error_none), "no error");
    lh_test_check_text_eq(test, lh_ini_error_get_message(lh_ini_error_empty_key),
                          "pair has no key");
    lh_test_check_text_eq(test, lh_ini_error_get_message(200U), "unknown error");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ini_parser, reads_sections_and_pairs),
    lh_test_entry_of(ini_parser, trims_names_keys_and_values),
    lh_test_entry_of(ini_parser, reads_any_line_end),
    lh_test_entry_of(ini_parser, skips_blank_lines_and_comments),
    lh_test_entry_of(ini_parser, keeps_inline_semicolon_and_hash_in_value),
    lh_test_entry_of(ini_parser, splits_at_first_equals),
    lh_test_entry_of(ini_parser, allows_empty_value),
    lh_test_entry_of(ini_parser, skips_utf8_bom),
    lh_test_entry_of(ini_parser, empty_text_has_no_entries),
    lh_test_entry_of(ini_parser, reads_pairs_before_first_header_in_global_section),
    lh_test_entry_of(ini_parser, reads_text_without_headers),
    lh_test_entry_of(ini_parser, reports_unclosed_section),
    lh_test_entry_of(ini_parser, reports_text_after_section),
    lh_test_entry_of(ini_parser, reports_empty_section),
    lh_test_entry_of(ini_parser, reports_missing_equals),
    lh_test_entry_of(ini_parser, reports_empty_key),
    lh_test_entry_of(ini_parser, stays_stopped_after_error),
    lh_test_entry_of(ini_parser, names_section_of_error),
    lh_test_entry_of(ini_parser, counts_lines_and_tags_entries_with_section),
    lh_test_entry_of(ini_parser, line_at_end_counts_trailing_comments),
    lh_test_entry_of(ini_parser, reports_bad_lines_in_global_section),
    lh_test_entry_of(ini_entry, has_section_is_false_only_in_global_section),
    lh_test_entry_of(ini_parser, resumes_on_next_line_after_error_is_cleared),
    lh_test_entry_of(ini_error_get_message, describes_every_error),
};

const lh_test_list_t lh_core_ini_parser_tests = lh_test_list_initializer(entries);
