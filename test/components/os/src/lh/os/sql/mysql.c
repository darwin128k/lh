#include <string.h>

#include <lh/os/sql/mysql.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

enum
{
    rows_max = 2,
    columns_max = 3
};

/* A value in an answer: bytes, NUL among them or not; without data it is NULL. */
struct cell
{
    const char *data;
    lh_usize_t size;
};

/* The cell of the characters of a literal. */
#define cell_of(literal) {literal, sizeof(literal) - 1U}

/* What a MySQL server would do, as far as the backend can tell. */
struct server
{
    /* Every query, each with a bar after it. */
    lh_test_string_t queries;
    lh_usize_t queries_count;
    /* Every character set asked for, each with a bar after it. */
    lh_test_string_t charsets;
    lh_test_string_t connect;
    const char *error;
    lh_uint_t error_code;
    lh_bool_t refuse_connect;
    lh_bool_t reject_utf8mb4;
    lh_bool_t reject_charsets;
    lh_bool_t fail_query;
    /* The client's code for the next statement, once: the connection is gone. */
    lh_uint_t drop;
    lh_bool_t is_pending;
    int connects;
    int closes;
    int frees;
    lh_ullong_t insert_id;
    /* The answer to a SELECT. */
    struct cell rows[rows_max][columns_max];
    lh_usize_t rows_count;
    lh_uint_t columns;
    /* The result handed out, one at a time. */
    lh_usize_t next;
    lh_char_t *pointers[columns_max];
    lh_ulong_t lengths[columns_max];
};

/* The client library knows no context, so the server of a test stands here. */
static struct server server;

lh_void
server_answer(const struct cell (*rows)[columns_max], lh_usize_t count, lh_uint_t columns)
{
    memcpy(server.rows, rows, count * sizeof(rows[0]));
    server.rows_count = count;
    server.columns = columns;
}

/* Write `text` into `log`, with a bar after it. */
lh_void
mysql_note(lh_test_string_t *log, const char *text, lh_usize_t size)
{
    lh_test_string_append_bytes(log, text, size);
    lh_test_string_append_char(log, '|');
}

lh_ptr
fake_init(lh_ptr mysql)
{
    (lh_void) mysql;
    return &server;
}

lh_ptr
fake_real_connect(lh_ptr mysql, const lh_char_t *host, const lh_char_t *user,
                  const lh_char_t *password, const lh_char_t *db, lh_uint_t port,
                  const lh_char_t *socket, lh_ulong_t flags)
{
    const lh_char_t *const parts[] = {host, user, password, db};

    (lh_void) socket;
    (lh_void) flags;
    lh_test_string_clear(&server.connect);
    for (lh_usize_t i = 0; i < sizeof(parts) / sizeof(parts[0]); ++i)
    {
        lh_test_string_append(&server.connect, parts[i]);
        lh_test_string_append_char(&server.connect, ' ');
    }
    lh_test_string_append_number(&server.connect, port);
    ++server.connects;
    if (server.refuse_connect)
    {
        server.error = "Access denied for user";
        server.error_code = 1045;
        return lh_null;
    }
    return mysql;
}

lh_void
mysql_fake_close(lh_ptr mysql)
{
    (lh_void) mysql;
    ++server.closes;
}

const lh_char_t *
fake_error(lh_ptr mysql)
{
    (lh_void) mysql;
    return server.error;
}

lh_uint_t
fake_error_code(lh_ptr mysql)
{
    (lh_void) mysql;
    return server.error_code;
}

lh_sint_t
fake_real_query(lh_ptr mysql, const lh_char_t *query, lh_ulong_t length)
{
    (lh_void) mysql;
    mysql_note(&server.queries, query, length);
    ++server.queries_count;
    if (server.drop != 0U)
    {
        server.error_code = server.drop;
        server.error = "MySQL server has gone away";
        server.drop = 0U;
        return 1;
    }
    if (server.fail_query)
    {
        server.error = "You have an error in your SQL syntax";
        server.error_code = 1064;
        return 1;
    }
    server.error = "";
    server.error_code = 0;
    server.is_pending = length >= 6U && memcmp(query, "SELECT", 6U) == 0;
    return 0;
}

lh_ptr
fake_store_result(lh_ptr mysql)
{
    (lh_void) mysql;
    if (!server.is_pending)
    {
        return lh_null;
    }
    server.is_pending = lh_bool_false;
    server.next = 0;
    return server.rows;
}

lh_void
fake_free_result(lh_ptr result)
{
    (lh_void) result;
    ++server.frees;
}

lh_char_t **
fake_fetch_row(lh_ptr result)
{
    (lh_void) result;
    if (server.next >= server.rows_count)
    {
        return lh_null;
    }
    for (lh_usize_t i = 0; i < server.columns; ++i)
    {
        const struct cell *cell = &server.rows[server.next][i];

        server.pointers[i] = (lh_char_t *)cell->data;
        server.lengths[i] = (lh_ulong_t)cell->size;
    }
    ++server.next;
    return server.pointers;
}

lh_ulong_t *
fake_fetch_lengths(lh_ptr result)
{
    (lh_void) result;
    return server.lengths;
}

lh_uint_t
fake_num_fields(lh_ptr result)
{
    (lh_void) result;
    return server.columns;
}

lh_uint_t
fake_field_count(lh_ptr mysql)
{
    (lh_void) mysql;
    return server.is_pending ? server.columns : 0U;
}

lh_ullong_t
fake_insert_id(lh_ptr mysql)
{
    (lh_void) mysql;
    return server.insert_id;
}

/* What mysql_real_escape_string does to the characters that matter here. */
lh_ulong_t
fake_real_escape_string(lh_ptr mysql, lh_char_t *to, const lh_char_t *from, lh_ulong_t length)
{
    lh_ulong_t n = 0;

    (lh_void) mysql;
    for (lh_ulong_t i = 0; i < length; ++i)
    {
        const lh_char_t c = from[i];

        if (c == '\'' || c == '\\' || c == '\0')
        {
            to[n++] = '\\';
        }
        to[n++] = c == '\0' ? '0' : c;
    }
    to[n] = '\0';
    return n;
}

lh_sint_t
fake_set_character_set(lh_ptr mysql, const lh_char_t *name)
{
    (lh_void) mysql;
    mysql_note(&server.charsets, name, strlen(name));
    if (server.reject_charsets || (server.reject_utf8mb4 && strcmp(name, "utf8mb4") == 0))
    {
        server.error = "Unknown character set";
        return 1;
    }
    return 0;
}

lh_void
fake_api_init(lh_os_sql_mysql_api_t *api)
{
    lh_os_sql_mysql_api_init(api);
    api->init = fake_init;
    api->real_connect = fake_real_connect;
    api->close = mysql_fake_close;
    api->error = fake_error;
    api->error_code = fake_error_code;
    api->real_query = fake_real_query;
    api->store_result = fake_store_result;
    api->free_result = fake_free_result;
    api->fetch_row = fake_fetch_row;
    api->fetch_lengths = fake_fetch_lengths;
    api->num_fields = fake_num_fields;
    api->field_count = fake_field_count;
    api->insert_id = fake_insert_id;
    api->real_escape_string = fake_real_escape_string;
    api->set_character_set = fake_set_character_set;
}

/* A database of this client, and the server behind it anew. */
struct scene
{
    lh_os_sql_mysql_api_t api;
    lh_sql_db_t db;
};

lh_void
mysql_scene_init(struct scene *self)
{
    server = (struct server){0};
    server.error = "";
    fake_api_init(&self->api);
    lh_sql_db_init(&self->db);
}

lh_void
mysql_scene_deinit(struct scene *self)
{
    lh_sql_db_deinit(&self->db);
}

lh_bool_t
scene_open(struct scene *self, lh_uint_t port)
{
    return lh_os_sql_mysql_open_with(&self->db, &self->api, lh_str_view_lit("db.host"),
                                     lh_str_view_lit("hlds"), lh_str_view_lit(""),
                                     lh_str_view_lit("authum"), port);
}

lh_void
check_error(lh_test_t *test, const lh_sql_db_t *db, const char *text)
{
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_sql_db_get_error(db)), text);
}

lh_void
check_column(lh_test_t *test, const lh_sql_stmt_t *stmt, lh_usize_t index, const char *text)
{
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_sql_stmt_get_column_str(stmt, index)),
                            text);
}

/* ── connecting ──────────────────────────────────────────────────────────── */

lh_void
sql_mysql_opens_with_utf8mb4_on_the_default_port(lh_test_t *test)
{
    struct scene s;

    mysql_scene_init(&s);
    lh_test_check(test, scene_open(&s, 0));
    check_error(test, &s.db, "");
    lh_test_check(test, lh_sql_db_is_open(&s.db));
    lh_test_check_text_eq(test, lh_sql_driver_get_name(lh_sql_db_get_driver(&s.db)), "mysql");
    lh_test_check_string_eq(test, server.connect, "db.host hlds  authum 3306");
    lh_test_check_string_eq(test, server.charsets, "utf8mb4|");
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_falls_back_to_utf8_on_an_old_server(lh_test_t *test)
{
    struct scene s;

    mysql_scene_init(&s);
    server.reject_utf8mb4 = lh_bool_true;
    lh_test_check(test, scene_open(&s, 3307));
    lh_test_check_string_eq(test, server.connect, "db.host hlds  authum 3307");
    lh_test_check_string_eq(test, server.charsets, "utf8mb4|utf8|");
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_without_a_safe_character_set_it_does_not_connect(lh_test_t *test)
{
    struct scene s;

    mysql_scene_init(&s);
    server.reject_charsets = lh_bool_true;
    lh_test_check(test, !scene_open(&s, 0));
    lh_test_check(test, !lh_sql_db_is_open(&s.db));
    check_error(test, &s.db, "Unknown character set");
    lh_test_check_eq(test, server.closes, 1);
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_a_refused_connection_says_why_and_closes_the_handle(lh_test_t *test)
{
    struct scene s;

    mysql_scene_init(&s);
    server.refuse_connect = lh_bool_true;
    lh_test_check(test, !scene_open(&s, 0));
    lh_test_check(test, !lh_sql_db_is_open(&s.db));
    check_error(test, &s.db, "Access denied for user");
    lh_test_check_eq(test, server.closes, 1);
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_a_client_that_is_not_loaded_cannot_connect(lh_test_t *test)
{
    struct scene s;

    mysql_scene_init(&s);
    lh_os_sql_mysql_api_init(&s.api);
    lh_test_check(test, !scene_open(&s, 0));
    check_error(test, &s.db, "MySQL client library not found");
    lh_test_check(test, !lh_os_sql_mysql_open_with(&s.db, lh_null, lh_str_view_lit("h"),
                                                   lh_str_view_lit("u"), lh_str_view_lit("p"),
                                                   lh_str_view_lit("d"), 0));
    mysql_scene_deinit(&s);
}

/* ── statements ──────────────────────────────────────────────────────────── */

lh_void
sql_mysql_exec_sends_the_text_and_drops_rows_nobody_asked_for(lh_test_t *test)
{
    static const struct cell rows[][columns_max] = {{cell_of("1")}};
    struct scene s;

    mysql_scene_init(&s);
    lh_test_require(test, scene_open(&s, 0));
    lh_test_check(test, lh_sql_db_exec(&s.db, lh_str_view_lit("CREATE TABLE t (x INT)")));
    server_answer(rows, 1U, 1U);
    lh_test_check(test, lh_sql_db_exec(&s.db, lh_str_view_lit("SELECT 1")));
    lh_test_check_eq(test, server.frees, 1);

    server.fail_query = lh_bool_true;
    lh_test_check(test, !lh_sql_db_exec(&s.db, lh_str_view_lit("SELEKT")));
    check_error(test, &s.db, "You have an error in your SQL syntax");
    lh_test_check_string_eq(test, server.queries, "CREATE TABLE t (x INT)|SELECT 1|SELEKT|");
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_binds_become_escaped_literals_in_the_text(lh_test_t *test)
{
    static const struct cell rows[][columns_max] = {
        {cell_of("Gordon"), cell_of("76561198000000000"), {lh_null, 0U}},
        {cell_of("a\0b"), cell_of(""), cell_of("-12")}};
    struct scene s;
    lh_sql_stmt_t stmt;

    mysql_scene_init(&s);
    lh_test_require(test, scene_open(&s, 0));
    lh_test_require(
        test, lh_sql_db_prepare(&s.db, &stmt,
                                lh_str_view_lit("SELECT name, steam, note FROM bans WHERE id = ? "
                                                "AND name = ? AND note = ? AND tag = '?'")));
    lh_test_check(test, lh_sql_stmt_bind_sint(&stmt, 1, -9223372036854775807LL - 1));
    lh_test_check(test, lh_sql_stmt_bind_str(&stmt, 2, lh_str_view_lit("O'Br\\ien\0x")));
    lh_test_check(test, lh_sql_stmt_bind_null(&stmt, 3));
    lh_test_check(test, !lh_sql_stmt_bind_null(&stmt, 0)); /* parameters count from 1 */
    server_answer(rows, 2U, 3U);

    lh_test_require_eq(test, lh_sql_stmt_step(&stmt), lh_sql_step_row);
    lh_test_check_string_eq(
        test, server.queries,
        "SELECT name, steam, note FROM bans WHERE id = -9223372036854775808 AND "
        "name = 'O\\'Br\\\\ien\\0x' AND note = NULL AND tag = '?'|");
    lh_test_check_eq(test, lh_sql_stmt_get_column_count(&stmt), 3U);
    check_column(test, &stmt, 0, "Gordon");
    lh_test_check_eq(test, lh_sql_stmt_get_column_sint(&stmt, 1), 76561198000000000LL);
    lh_test_check(test, lh_sql_stmt_is_column_null(&stmt, 2));
    check_column(test, &stmt, 2, "");
    lh_test_check(test, lh_sql_stmt_is_column_null(&stmt, 3)); /* past the last column */

    lh_test_require_eq(test, lh_sql_stmt_step(&stmt), lh_sql_step_row);
    lh_test_check_strings_eq(test, lh_test_string_from_view(lh_sql_stmt_get_column_str(&stmt, 0)),
                             lh_test_string_from_bytes("a\0b", 3U));
    lh_test_check(test, !lh_sql_stmt_is_column_null(&stmt, 1));
    check_column(test, &stmt, 1, "");
    lh_test_check_eq(test, lh_sql_stmt_get_column_sint(&stmt, 1), 0);
    lh_test_check_eq(test, lh_sql_stmt_get_column_sint(&stmt, 2), -12);

    lh_test_check_eq(test, lh_sql_stmt_step(&stmt), lh_sql_step_done);
    lh_sql_stmt_finalize(&stmt);
    lh_test_check_eq(test, server.frees, 1);
    lh_test_check_eq(test, server.queries_count, 1U); /* stepping never resends */
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_an_unbound_parameter_sends_nothing(lh_test_t *test)
{
    struct scene s;
    lh_sql_stmt_t stmt;

    mysql_scene_init(&s);
    lh_test_require(test, scene_open(&s, 0));
    lh_test_require(test, lh_sql_db_prepare(&s.db, &stmt, lh_str_view_lit("SELECT ? , ?")));
    lh_test_check(test, lh_sql_stmt_bind_sint(&stmt, 2, 2));
    lh_test_check_eq(test, lh_sql_stmt_step(&stmt), lh_sql_step_error);
    check_error(test, &s.db, "a parameter is not bound");
    lh_test_check_eq(test, server.queries_count, 0U);
    lh_sql_stmt_finalize(&stmt);
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_reset_or_a_new_bind_runs_the_statement_again(lh_test_t *test)
{
    struct scene s;
    lh_sql_stmt_t stmt;

    mysql_scene_init(&s);
    lh_test_require(test, scene_open(&s, 0));
    server.insert_id = 41;
    lh_test_require(test,
                    lh_sql_db_prepare(&s.db, &stmt, lh_str_view_lit("INSERT INTO t VALUES (?)")));
    lh_test_check(test, lh_sql_stmt_bind_sint(&stmt, 1, 1));
    lh_test_check_eq(test, lh_sql_stmt_step(&stmt), lh_sql_step_done);
    lh_test_check_eq(test, lh_sql_db_get_last_insert_id(&s.db), 41);

    lh_test_check(test, lh_sql_stmt_bind_sint(&stmt, 1, 2));
    lh_test_check_eq(test, lh_sql_stmt_step(&stmt), lh_sql_step_done);
    lh_test_check(test, lh_sql_stmt_reset(&stmt));
    lh_test_check_eq(test, lh_sql_stmt_step(&stmt), lh_sql_step_done);
    lh_test_check_string_eq(
        test, server.queries,
        "INSERT INTO t VALUES (1)|INSERT INTO t VALUES (2)|INSERT INTO t VALUES (2)|");
    lh_sql_stmt_finalize(&stmt);
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_a_failing_statement_reports_the_server_error(lh_test_t *test)
{
    struct scene s;
    lh_sql_stmt_t stmt;

    mysql_scene_init(&s);
    lh_test_require(test, scene_open(&s, 0));
    lh_test_require(test, lh_sql_db_prepare(&s.db, &stmt, lh_str_view_lit("SELECT nope")));
    server.fail_query = lh_bool_true;
    lh_test_check_eq(test, lh_sql_stmt_step(&stmt), lh_sql_step_error);
    check_error(test, &s.db, "You have an error in your SQL syntax");
    lh_sql_stmt_finalize(&stmt);

    lh_test_check(test, !lh_sql_db_prepare(&s.db, &stmt, lh_str_view_lit("")));
    lh_sql_stmt_finalize(&stmt);
    mysql_scene_deinit(&s);
}

/* ── a connection that is gone ───────────────────────────────────────────── */

lh_void
sql_mysql_a_dropped_connection_is_reopened_and_the_statement_sent_again(lh_test_t *test)
{
    struct scene s;
    lh_sql_stmt_t stmt;

    mysql_scene_init(&s);
    lh_test_require(test, scene_open(&s, 3307));
    server.insert_id = 7;
    lh_test_require(test,
                    lh_sql_db_prepare(&s.db, &stmt, lh_str_view_lit("INSERT INTO t VALUES (?)")));
    lh_test_check(test, lh_sql_stmt_bind_str(&stmt, 1, lh_str_view_lit("a")));

    server.drop = LH_OS_SQL_MYSQL_ERROR_SERVER_GONE; /* idle past wait_timeout overnight */
    lh_test_string_clear(&server.connect);
    lh_test_check_eq(test, lh_sql_stmt_step(&stmt), lh_sql_step_done);
    check_error(test, &s.db, "");
    lh_test_check_string_eq(test, server.queries,
                            "INSERT INTO t VALUES ('a')|INSERT INTO t VALUES ('a')|");
    lh_test_check_eq(test, server.connects, 2);
    /* the same address, port kept */
    lh_test_check_string_eq(test, server.connect, "db.host hlds  authum 3307");
    lh_test_check_string_eq(test, server.charsets, "utf8mb4|utf8mb4|");
    lh_test_check_eq(test, server.closes, 1); /* the dead one */
    lh_test_check_eq(test, lh_sql_db_get_last_insert_id(&s.db), 7);
    lh_sql_stmt_finalize(&stmt);
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_exec_and_a_server_idle_timeout_reconnect_too(lh_test_t *test)
{
    struct scene s;

    mysql_scene_init(&s);
    lh_test_require(test, scene_open(&s, 0));
    server.drop = LH_OS_SQL_MYSQL_ERROR_IDLE_TIMEOUT;
    lh_test_check(test, lh_sql_db_exec(&s.db, lh_str_view_lit("DELETE FROM t")));
    check_error(test, &s.db, "");
    lh_test_check_string_eq(test, server.queries, "DELETE FROM t|DELETE FROM t|");
    lh_test_check_eq(test, server.connects, 2);
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_a_connection_lost_mid_statement_is_not_sent_again(lh_test_t *test)
{
    struct scene s;

    mysql_scene_init(&s);
    lh_test_require(test, scene_open(&s, 0));
    server.drop = LH_OS_SQL_MYSQL_ERROR_SERVER_LOST; /* it may have run */
    lh_test_check(test, !lh_sql_db_exec(&s.db, lh_str_view_lit("UPDATE t SET n = n + 1")));
    check_error(test, &s.db, "MySQL server has gone away");
    lh_test_check_eq(test, server.queries_count, 1U);
    lh_test_check_eq(test, server.connects, 1);
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_after_an_ambiguous_failure_the_next_statement_gets_a_new_connection(lh_test_t *test)
{
    struct scene s;

    mysql_scene_init(&s);
    lh_test_require(test, scene_open(&s, 0));
    server.drop = LH_OS_SQL_MYSQL_ERROR_SERVER_LOST;
    lh_test_check(test, !lh_sql_db_exec(&s.db, lh_str_view_lit("UPDATE t SET n = n + 1")));
    lh_test_check_eq(test, server.queries_count, 1U); /* no unsafe replay */
    lh_test_check(test, lh_sql_db_exec(&s.db, lh_str_view_lit("SELECT 1")));
    lh_test_check_eq(test, server.connects, 2);
    lh_test_check_string_eq(test, server.queries, "UPDATE t SET n = n + 1|SELECT 1|");
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_a_failed_reconnect_says_why_and_the_next_statement_tries_again(lh_test_t *test)
{
    struct scene s;

    mysql_scene_init(&s);
    lh_test_require(test, scene_open(&s, 0));
    server.drop = LH_OS_SQL_MYSQL_ERROR_SERVER_GONE;
    server.refuse_connect = lh_bool_true;
    lh_test_check(test, !lh_sql_db_exec(&s.db, lh_str_view_lit("SELECT 1")));
    check_error(test, &s.db, "Access denied for user");
    lh_test_check(test, lh_sql_db_is_open(&s.db));
    lh_test_check_eq(test, server.closes, 1); /* only the refused attempt */

    server.drop = LH_OS_SQL_MYSQL_ERROR_SERVER_GONE; /* still gone */
    server.refuse_connect = lh_bool_false;
    lh_test_check(test, lh_sql_db_exec(&s.db, lh_str_view_lit("SELECT 1")));
    check_error(test, &s.db, "");
    lh_test_check_eq(test, server.connects, 3);
    mysql_scene_deinit(&s);
}

lh_void
sql_mysql_deinit_closes_the_connection_once(lh_test_t *test)
{
    struct scene s;

    mysql_scene_init(&s);
    lh_test_require(test, scene_open(&s, 0));
    lh_sql_db_close(&s.db);
    lh_sql_db_close(&s.db);
    lh_test_check_eq(test, server.closes, 1);
    mysql_scene_deinit(&s);
}

/* ── the client library ──────────────────────────────────────────────────── */

lh_void
sql_mysql_api_a_library_that_is_not_a_client_does_not_load(lh_test_t *test)
{
    lh_os_sql_mysql_api_t api;

    lh_os_sql_mysql_api_init(&api);
    lh_test_check(test,
                  !lh_os_sql_mysql_api_load(&api, lh_str_view_lit("lh_no_such_mysql_client")));
    lh_test_check(test, !lh_os_sql_mysql_api_is_loaded(&api));
    lh_os_sql_mysql_api_deinit(&api);
}

lh_void
sql_mysql_api_the_default_client_connects_or_says_why_not(lh_test_t *test)
{
    /* Whether this machine has a client or not, nothing listens on port 1. */
    lh_sql_db_t db;

    lh_sql_db_init(&db);
    lh_test_check(test,
                  !lh_os_sql_mysql_open(&db, lh_str_view_lit("127.0.0.1"), lh_str_view_lit("u"),
                                        lh_str_view_lit("p"), lh_str_view_lit("d"), 1));
    const lh_str_view_t error = lh_sql_db_get_error(&db);
    lh_test_check_gt(test, lh_str_view_get_size(&error), 0U);
    lh_sql_db_deinit(&db);
}

/* How often a thread said goodbye to the client library. */
static lh_uint_t thread_ends;

lh_void
fake_thread_end(lh_void)
{
    ++thread_ends;
}

lh_void
sql_mysql_api_thread_cleanup_is_optional_and_cleared_on_deinit(lh_test_t *test)
{
    lh_os_sql_mysql_api_t api;

    lh_os_sql_mysql_api_init(&api);
    thread_ends = 0;
    lh_os_sql_mysql_api_thread_end(&api);
    lh_test_check_eq(test, thread_ends, 0U);

    api.thread_end = fake_thread_end;
    lh_os_sql_mysql_api_thread_end(&api);
    lh_test_check_eq(test, thread_ends, 1U);

    lh_os_sql_mysql_api_deinit(&api);
    lh_test_check(test, api.thread_end == lh_null);
    lh_os_sql_mysql_api_thread_end(&api);
    lh_test_check_eq(test, thread_ends, 1U);
}

lh_void
sql_mysql_error_get_error_kind_sorts_the_failure_numbers(lh_test_t *test)
{
    static const struct
    {
        lh_uint_t code;
        lh_sql_error_kind_t kind;
    } cases[] = {
        {1045U, lh_sql_error_kind_denied},      {1044U, lh_sql_error_kind_denied},
        {1049U, lh_sql_error_kind_not_found},   {2003U, lh_sql_error_kind_unreachable},
        {2013U, lh_sql_error_kind_unreachable}, {4031U, lh_sql_error_kind_unreachable},
        {1146U, lh_sql_error_kind_statement},   {2008U, lh_sql_error_kind_other},
        {0U, lh_sql_error_kind_other},
    };

    for (lh_usize_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        lh_test_at(test, cases[i].code);
        lh_test_check_eq(test, lh_os_sql_mysql_get_error_kind(cases[i].code), cases[i].kind);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(sql_mysql, opens_with_utf8mb4_on_the_default_port),
    lh_test_entry_of(sql_mysql, falls_back_to_utf8_on_an_old_server),
    lh_test_entry_of(sql_mysql, without_a_safe_character_set_it_does_not_connect),
    lh_test_entry_of(sql_mysql, a_refused_connection_says_why_and_closes_the_handle),
    lh_test_entry_of(sql_mysql, a_client_that_is_not_loaded_cannot_connect),
    lh_test_entry_of(sql_mysql, exec_sends_the_text_and_drops_rows_nobody_asked_for),
    lh_test_entry_of(sql_mysql, binds_become_escaped_literals_in_the_text),
    lh_test_entry_of(sql_mysql, an_unbound_parameter_sends_nothing),
    lh_test_entry_of(sql_mysql, reset_or_a_new_bind_runs_the_statement_again),
    lh_test_entry_of(sql_mysql, a_failing_statement_reports_the_server_error),
    lh_test_entry_of(sql_mysql, a_dropped_connection_is_reopened_and_the_statement_sent_again),
    lh_test_entry_of(sql_mysql, exec_and_a_server_idle_timeout_reconnect_too),
    lh_test_entry_of(sql_mysql, a_connection_lost_mid_statement_is_not_sent_again),
    lh_test_entry_of(sql_mysql,
                     after_an_ambiguous_failure_the_next_statement_gets_a_new_connection),
    lh_test_entry_of(sql_mysql, a_failed_reconnect_says_why_and_the_next_statement_tries_again),
    lh_test_entry_of(sql_mysql, deinit_closes_the_connection_once),
    lh_test_entry_of(sql_mysql_api, a_library_that_is_not_a_client_does_not_load),
    lh_test_entry_of(sql_mysql_api, the_default_client_connects_or_says_why_not),
    lh_test_entry_of(sql_mysql_api, thread_cleanup_is_optional_and_cleared_on_deinit),
    lh_test_entry_of(sql_mysql_error, get_error_kind_sorts_the_failure_numbers),
};

const lh_test_list_t lh_os_sql_mysql_tests = lh_test_list_initializer(entries);
