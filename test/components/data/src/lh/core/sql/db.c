#include <lh/core/sql.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* A backend that records what it was asked and answers from a script. */
struct fake
{
    lh_test_string_t calls; /* each on a line of its own */
    lh_bool_t fail_exec;
    int rows;
};

typedef struct fake fake_t;

static struct fake *g_fake = lh_null;
static int g_handle = 0;

/* One call of the backend: its name and what it was given. */
lh_void
note(const char *name, lh_test_string_t what)
{
    lh_test_string_append(&g_fake->calls, name);
    lh_test_string_append_string(&g_fake->calls, what);
    lh_test_string_append_char(&g_fake->calls, '\n');
}

/* One value bound: the place it is for and the value. */
lh_void
note_bind(const char *name, lh_usize_t index, lh_test_string_t value)
{
    lh_test_string_t what = {0};

    lh_test_string_append_number(&what, (lh_sllong_t)index);
    lh_test_string_append_string(&what, value);
    note(name, what);
}

lh_void
fake_close(lh_sql_db_t *db)
{
    note("close", lh_test_string_from(""));
    lh_sql_db_set_handle(db, lh_null);
}

lh_bool_t
fake_exec(lh_sql_db_t *db, lh_str_view_t sql)
{
    note("exec ", lh_test_string_from_view(sql));
    return g_fake->fail_exec ? lh_sql_db_fail(db, lh_str_view_lit("no such table")) : lh_bool_true;
}

lh_sllong_t
fake_last_insert_id(lh_sql_db_t *unused)
{
    (lh_void) unused;
    return 42;
}

lh_bool_t
fake_prepare(lh_sql_db_t *unused, lh_sql_stmt_t *stmt, lh_str_view_t sql)
{
    (lh_void) unused;
    note("prepare ", lh_test_string_from_view(sql));
    lh_sql_stmt_set_handle(stmt, &g_handle);
    return lh_bool_true;
}

lh_void
fake_finalize(lh_sql_stmt_t *unused)
{
    (lh_void) unused;
    note("finalize", lh_test_string_from(""));
}

lh_bool_t
fake_bind_null(lh_sql_stmt_t *unused, lh_usize_t index)
{
    (lh_void) unused;
    note_bind("null ", index, lh_test_string_from(""));
    return lh_bool_true;
}

lh_bool_t
fake_bind_sint(lh_sql_stmt_t *unused, lh_usize_t index, lh_sllong_t value)
{
    (lh_void) unused;
    lh_test_string_t what = lh_test_string_from("=");

    lh_test_string_append_number(&what, value);
    note_bind("sint ", index, what);
    return lh_bool_true;
}

lh_bool_t
fake_bind_str(lh_sql_stmt_t *unused, lh_usize_t index, lh_str_view_t value)
{
    (lh_void) unused;
    lh_test_string_t what = lh_test_string_from("=");

    lh_test_string_append_string(&what, lh_test_string_from_view(value));
    note_bind("str ", index, what);
    return lh_bool_true;
}

lh_sql_step_t
fake_step(lh_sql_stmt_t *unused)
{
    (lh_void) unused;
    return g_fake->rows-- > 0 ? lh_sql_step_row : lh_sql_step_done;
}

lh_bool_t
fake_reset(lh_sql_stmt_t *unused)
{
    (lh_void) unused;
    note("reset", lh_test_string_from(""));
    return lh_bool_true;
}

lh_usize_t
fake_column_count(const lh_sql_stmt_t *unused)
{
    (lh_void) unused;
    return 2U;
}

lh_bool_t
fake_column_is_null(const lh_sql_stmt_t *unused, lh_usize_t index)
{
    (lh_void) unused;
    return index == 1U ? lh_bool_true : lh_bool_false;
}

lh_sllong_t
fake_column_sint(const lh_sql_stmt_t *unused, lh_usize_t index)
{
    (lh_void) unused;
    return (lh_sllong_t)index + 100;
}

lh_str_view_t
fake_column_str(const lh_sql_stmt_t *unused, lh_usize_t unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
    return lh_str_view_lit("cell");
}

static const lh_sql_driver_t k_fake_driver = {
    "fake",        fake_close,        fake_exec,           fake_last_insert_id, fake_prepare,
    fake_finalize, fake_bind_null,    fake_bind_sint,      fake_bind_str,       fake_step,
    fake_reset,    fake_column_count, fake_column_is_null, fake_column_sint,    fake_column_str,
};

struct open_db
{
    struct fake backend;
    lh_sql_db_t db;
};

typedef struct open_db open_db_t;

lh_void
open_db_init(struct open_db *self)
{
    *self = (struct open_db){0};
    g_fake = &self->backend;
    lh_sql_db_init(&self->db);
    lh_sql_db_set_handle(&self->db, &g_handle);
    lh_sql_db_set_driver(&self->db, &k_fake_driver);
}

lh_void
open_db_deinit(struct open_db *self)
{
    lh_sql_db_deinit(&self->db);
    g_fake = lh_null;
}

lh_void
sql_db_a_closed_database_refuses_and_says_why(lh_test_t *test)
{
    lh_sql_db_t db;

    lh_sql_db_init(&db);
    lh_test_check(test, !lh_sql_db_is_open(&db));
    lh_test_check(test, !lh_sql_db_exec(&db, lh_str_view_lit("SELECT 1")));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_sql_db_get_error(&db)),
                            "database is not open");
    lh_test_check_eq(test, lh_sql_db_get_last_insert_id(&db), 0);

    lh_sql_stmt_t stmt;
    lh_test_check(test, !lh_sql_db_prepare(&db, &stmt, lh_str_view_lit("SELECT 1")));
    lh_test_check(test, !lh_sql_stmt_is_prepared(&stmt));
    lh_test_check_eq(test, lh_sql_stmt_step(&stmt), lh_sql_step_error);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_sql_db_get_error(&db)),
                            "statement is not prepared");
    lh_test_check(test, !lh_sql_stmt_bind_sint(&stmt, 1, 1));
    lh_test_check_eq(test, lh_sql_stmt_get_column_count(&stmt), 0U);
    lh_test_check(test, lh_sql_stmt_is_column_null(&stmt, 0));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_sql_stmt_get_column_str(&stmt, 0)),
                            "");
    lh_sql_stmt_finalize(&stmt);
    lh_sql_db_deinit(&db);
}

lh_void
sql_db_operations_go_through_the_driver(lh_test_t *test)
{
    struct open_db o;

    open_db_init(&o);
    lh_test_check_text_eq(test, lh_sql_driver_get_name(lh_sql_db_get_driver(&o.db)), "fake");
    lh_test_check(test, lh_sql_db_exec(&o.db, lh_str_view_lit("CREATE TABLE t(x)")));
    lh_test_check_eq(test, lh_sql_db_get_last_insert_id(&o.db), 42);

    o.backend.fail_exec = lh_bool_true;
    lh_test_check(test, !lh_sql_db_exec(&o.db, lh_str_view_lit("DROP TABLE nope")));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_sql_db_get_error(&o.db)),
                            "no such table");
    /* The next success forgets the old error. */
    o.backend.fail_exec = lh_bool_false;
    lh_test_check(test, lh_sql_db_exec(&o.db, lh_str_view_lit("SELECT 1")));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_sql_db_get_error(&o.db)), "");

    lh_test_check_string_eq(test, o.backend.calls,
                            "exec CREATE TABLE t(x)\n"
                            "exec DROP TABLE nope\n"
                            "exec SELECT 1\n");
    open_db_deinit(&o);
}

lh_void
sql_db_a_statement_binds_steps_and_reads_through_the_driver(lh_test_t *test)
{
    struct open_db o;
    lh_sql_stmt_t stmt;

    open_db_init(&o);
    lh_test_require(test, lh_sql_db_prepare(&o.db, &stmt, lh_str_view_lit("SELECT ?, ?, ?")));
    lh_test_check(test, lh_sql_stmt_is_prepared(&stmt));
    lh_test_check(test, lh_sql_stmt_bind_sint(&stmt, 1, -7));
    lh_test_check(test, lh_sql_stmt_bind_str(&stmt, 2, lh_str_view_lit("a b")));
    lh_test_check(test, lh_sql_stmt_bind_null(&stmt, 3));

    o.backend.rows = 2;
    int seen = 0;
    while (lh_sql_stmt_step(&stmt) == lh_sql_step_row)
    {
        ++seen;
        lh_test_check_eq(test, lh_sql_stmt_get_column_count(&stmt), 2U);
        lh_test_check_eq(test, lh_sql_stmt_get_column_sint(&stmt, 0), 100);
        lh_test_check(test, !lh_sql_stmt_is_column_null(&stmt, 0));
        lh_test_check(test, lh_sql_stmt_is_column_null(&stmt, 1));
        lh_test_check_string_eq(
            test, lh_test_string_from_view(lh_sql_stmt_get_column_str(&stmt, 0)), "cell");
    }
    lh_test_check_eq(test, seen, 2);
    lh_test_check(test, lh_sql_stmt_reset(&stmt));
    lh_sql_stmt_finalize(&stmt);
    lh_test_check(test, !lh_sql_stmt_is_prepared(&stmt));
    lh_sql_stmt_finalize(&stmt); /* a second finalize does nothing */

    lh_test_check_string_eq(test, o.backend.calls,
                            "prepare SELECT ?, ?, ?\n"
                            "sint 1=-7\n"
                            "str 2=a b\n"
                            "null 3\n"
                            "reset\n"
                            "finalize\n");
    open_db_deinit(&o);
}

lh_void
sql_db_close_calls_the_driver_once_and_leaves_it_closed(lh_test_t *test)
{
    struct open_db o;

    open_db_init(&o);
    lh_sql_db_close(&o.db);
    lh_test_check(test, !lh_sql_db_is_open(&o.db));
    lh_test_check_eq(test, lh_sql_db_get_driver(&o.db), lh_null);
    lh_sql_db_close(&o.db);
    lh_test_check_string_eq(test, o.backend.calls, "close\n");
    open_db_deinit(&o);
}

lh_void
sql_db_error_carries_a_kind_and_a_code_until_cleared(lh_test_t *test)
{
    lh_sql_db_t db;
    lh_sql_db_init(&db);
    lh_test_check_eq(test, lh_sql_db_get_error_kind(&db), lh_sql_error_kind_none);
    lh_test_check_eq(test, lh_sql_db_get_error_code(&db), 0);

    lh_test_check(test,
                  !lh_sql_db_fail_as(&db, lh_sql_error_kind_denied, 1045, lh_str_view_lit("no")));
    lh_test_check_eq(test, lh_sql_db_get_error_kind(&db), lh_sql_error_kind_denied);
    lh_test_check_eq(test, lh_sql_db_get_error_code(&db), 1045);

    lh_test_check(test, !lh_sql_db_fail(&db, lh_str_view_lit("plain")));
    lh_test_check_eq(test, lh_sql_db_get_error_kind(&db), lh_sql_error_kind_other);
    lh_test_check_eq(test, lh_sql_db_get_error_code(&db), 0);

    lh_sql_db_clear_error(&db);
    lh_test_check_eq(test, lh_sql_db_get_error_kind(&db), lh_sql_error_kind_none);
    lh_test_check(test, !lh_sql_db_exec(&db, lh_str_view_lit("SELECT 1")));
    lh_test_check_eq(test, lh_sql_db_get_error_kind(&db), lh_sql_error_kind_usage);
    lh_sql_db_deinit(&db);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(sql_db, a_closed_database_refuses_and_says_why),
    lh_test_entry_of(sql_db, operations_go_through_the_driver),
    lh_test_entry_of(sql_db, a_statement_binds_steps_and_reads_through_the_driver),
    lh_test_entry_of(sql_db, close_calls_the_driver_once_and_leaves_it_closed),
    lh_test_entry_of(sql_db_error, carries_a_kind_and_a_code_until_cleared),
};

const lh_test_list_t lh_core_sql_db_tests = lh_test_list_initializer(entries);
