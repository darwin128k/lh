#include <string.h>

#include <lh/core/sql/mysql/query.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_str_view_t
view(const char *text)
{
    lh_str_view_t v;

    lh_str_view_init_by_size(&v, text, strlen(text));
    return v;
}

/* @p sql with its placeholders replaced by the @p count @p literals, or "<fail>". */
lh_test_string_t
substitute(const char *sql, const char *const *literals, lh_usize_t count)
{
    lh_str_t strs[4];
    lh_str_t out;
    lh_test_string_t text = lh_test_string_from("<fail>");

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_str_init(&strs[i]);
        lh_str_append_view(&strs[i], view(literals[i]));
    }
    lh_str_init(&out);
    if (lh_sql_mysql_query_substitute(view(sql), strs, count, &out))
    {
        text = lh_test_string_from_bytes(lh_str_get_data(&out), lh_str_get_size(&out));
    }
    lh_str_deinit(&out);
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_str_deinit(&strs[i]);
    }
    return text;
}

/* The literals in the order they are bound. */
#define substitute_with(sql, ...)                                                                  \
    substitute((sql), (const char *const[]){__VA_ARGS__},                                          \
               sizeof((const char *const[]){__VA_ARGS__}) / sizeof(const char *))

lh_usize_t
count_params(const char *sql)
{
    return lh_sql_mysql_query_count_params(view(sql));
}

lh_void
sql_mysql_query_replaces_placeholders_in_order(lh_test_t *test)
{
    lh_test_check_string_eq(test,
                            substitute_with("SELECT * FROM t WHERE a = ? AND b = ?", "1", "'x'"),
                            "SELECT * FROM t WHERE a = 1 AND b = 'x'");
    lh_test_check_string_eq(test,
                            substitute_with("INSERT INTO t VALUES (?,?,?)", "NULL", "-5", "''"),
                            "INSERT INTO t VALUES (NULL,-5,'')");
    lh_test_check_string_eq(test, substitute("SELECT 1", lh_null, 0U), "SELECT 1");
    lh_test_check_string_eq(test, substitute_with("?", "42"), "42");
}

lh_void
sql_mysql_query_leaves_question_marks_mysql_would_not_read_as_placeholders(lh_test_t *test)
{
    lh_test_check_eq(test, count_params("SELECT 'a?b', \"c?\", `d?` FROM t WHERE x = ?"), 1U);
    lh_test_check_eq(test, count_params("SELECT 'it''s?', 'esc\\'?' , ?"), 1U);
    lh_test_check_eq(test, count_params("SELECT ? -- what?\n, ?"), 2U);
    lh_test_check_eq(test, count_params("SELECT ? # why?\n"), 1U);
    lh_test_check_eq(test, count_params("SELECT /* is this ? */ ?"), 1U);
    /* "--" without a space after it is not a comment in MySQL: 1--? is 1 - (-?). */
    lh_test_check_eq(test, count_params("SELECT 1--?"), 1U);
    lh_test_check_string_eq(test, substitute_with("SELECT 'a?', ? /* ? */", "7"),
                            "SELECT 'a?', 7 /* ? */");
}

lh_void
sql_mysql_query_an_unbound_placeholder_fails(lh_test_t *test)
{
    lh_test_check_string_eq(test, substitute_with("SELECT ?, ?", "1"), "<fail>");
    lh_test_check_string_eq(test, substitute_with("SELECT ?, ?", "", "2"), "<fail>");
}

lh_void
sql_mysql_query_unterminated_quotes_and_comments_run_to_the_end(lh_test_t *test)
{
    lh_test_check_eq(test, count_params("SELECT 'open ?"), 0U);
    lh_test_check_eq(test, count_params("SELECT /* open ?"), 0U);
    lh_test_check_eq(test, count_params("SELECT `open ?"), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(sql_mysql_query, replaces_placeholders_in_order),
    lh_test_entry_of(sql_mysql_query, leaves_question_marks_mysql_would_not_read_as_placeholders),
    lh_test_entry_of(sql_mysql_query, an_unbound_placeholder_fails),
    lh_test_entry_of(sql_mysql_query, unterminated_quotes_and_comments_run_to_the_end),
};

const lh_test_list_t lh_core_sql_mysql_query_tests = lh_test_list_initializer(entries);
