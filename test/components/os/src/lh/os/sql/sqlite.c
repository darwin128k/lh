#include <string.h>

#include <lh/os/sql/sqlite.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
sql_sqlite_error_of(const lh_sql_db_t *db)
{
    return lh_test_string_from_view(lh_sql_db_get_error(db));
}

struct sql_sqlite_memory
{
    lh_sql_db_t db;
};

typedef struct sql_sqlite_memory sql_sqlite_memory_t;

lh_void
sql_sqlite_memory_init(lh_test_t *test, sql_sqlite_memory_t *self)
{
    const sql_sqlite_memory_t zero = {0};

    *self = zero;

    lh_sql_db_init(&self->db);
    lh_test_check(test, lh_os_sql_sqlite_open(&self->db, lh_str_view_lit(":memory:")));
}

lh_void
sql_sqlite_memory_deinit(sql_sqlite_memory_t *self)
{
    lh_sql_db_deinit(&self->db);
}

lh_void
sql_sqlite_opens_an_in_memory_database(lh_test_t *test)
{
    sql_sqlite_memory_t m;

    sql_sqlite_memory_init(test, &m);
    lh_test_check(test, lh_sql_db_is_open(&m.db));
    lh_test_check_string_eq(
        test, lh_test_string_from(lh_sql_driver_get_name(lh_sql_db_get_driver(&m.db))), "sqlite");
    sql_sqlite_memory_deinit(&m);
}

lh_void
sql_sqlite_exec_runs_a_whole_script(lh_test_t *test)
{
    sql_sqlite_memory_t m;

    sql_sqlite_memory_init(test, &m);
    lh_test_require(
        test,
        lh_sql_db_exec(&m.db, lh_str_view_lit("CREATE TABLE t(id INTEGER PRIMARY KEY, name TEXT);"
                                              "INSERT INTO t(name) VALUES ('a');"
                                              "INSERT INTO t(name) VALUES ('b'); -- done\n")));
    lh_test_check_eq(test, lh_sql_db_get_last_insert_id(&m.db), 2);
    sql_sqlite_memory_deinit(&m);
}

lh_void
sql_sqlite_exec_reports_the_failing_statement(lh_test_t *test)
{
    sql_sqlite_memory_t m;

    sql_sqlite_memory_init(test, &m);
    lh_test_check(test, !lh_sql_db_exec(&m.db, lh_str_view_lit("SELECT * FROM nowhere")));
    const lh_test_string_t error = sql_sqlite_error_of(&m.db);
    lh_test_check_ne(test, strstr(error.data, "no such table"), lh_null);
    sql_sqlite_memory_deinit(&m);
}

lh_void
sql_sqlite_exec_does_not_need_a_nul_after_the_text(lh_test_t *test)
{
    /* Only the first 23 characters are SQL; the rest is garbage after the view. */
    const char *const script = "CREATE TABLE ok(x INT);THIS IS NOT SQL";
    lh_str_view_t first;
    lh_str_view_init_by_size(&first, script, 23U);
    sql_sqlite_memory_t m;

    sql_sqlite_memory_init(test, &m);
    lh_test_check(test, lh_sql_db_exec(&m.db, first));
    sql_sqlite_memory_deinit(&m);
}

lh_void
sql_sqlite_binds_and_reads_every_kind(lh_test_t *test)
{
    sql_sqlite_memory_t m;

    sql_sqlite_memory_init(test, &m);
    lh_test_require(
        test, lh_sql_db_exec(&m.db, lh_str_view_lit("CREATE TABLE t(n INTEGER, s TEXT, z TEXT)")));

    lh_sql_stmt_t insert;
    lh_test_require(
        test, lh_sql_db_prepare(&m.db, &insert, lh_str_view_lit("INSERT INTO t VALUES (?, ?, ?)")));
    lh_test_check(test, lh_sql_stmt_bind_sint(&insert, 1, -9223372036854775807LL - 1));
    lh_test_check(test, lh_sql_stmt_bind_str(&insert, 2, lh_str_view_lit("a\0b")));
    lh_test_check(test, lh_sql_stmt_bind_null(&insert, 3));
    lh_test_check_eq(test, lh_sql_stmt_step(&insert), lh_sql_step_done);

    /* The same statement again, with an empty string and a big number. */
    lh_test_check(test, lh_sql_stmt_reset(&insert));
    lh_test_check(test, lh_sql_stmt_bind_sint(&insert, 1, 76561198000000000LL));
    lh_test_check(test, lh_sql_stmt_bind_str(&insert, 2, lh_str_view_lit("")));
    lh_test_check(test, lh_sql_stmt_bind_str(&insert, 3, lh_str_view_lit("\xD0\x9A")));
    lh_test_check_eq(test, lh_sql_stmt_step(&insert), lh_sql_step_done);
    lh_sql_stmt_finalize(&insert);

    lh_sql_stmt_t select;
    lh_test_require(
        test,
        lh_sql_db_prepare(&m.db, &select, lh_str_view_lit("SELECT n, s, z FROM t ORDER BY rowid")));
    lh_test_check_eq(test, lh_sql_stmt_get_column_count(&select), 3U);

    lh_test_require_eq(test, lh_sql_stmt_step(&select), lh_sql_step_row);
    lh_test_check_eq(test, lh_sql_stmt_get_column_sint(&select, 0), -9223372036854775807LL - 1);
    lh_test_check_strings_eq(test, lh_test_string_from_view(lh_sql_stmt_get_column_str(&select, 1)),
                             lh_test_string_from_bytes("a\0b", 3));
    lh_test_check(test, lh_sql_stmt_is_column_null(&select, 2));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_sql_stmt_get_column_str(&select, 2)),
                            "");

    lh_test_require_eq(test, lh_sql_stmt_step(&select), lh_sql_step_row);
    lh_test_check_eq(test, lh_sql_stmt_get_column_sint(&select, 0), 76561198000000000LL);
    lh_test_check(test, !lh_sql_stmt_is_column_null(&select, 1));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_sql_stmt_get_column_str(&select, 1)),
                            "");
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_sql_stmt_get_column_str(&select, 2)),
                            "\xD0\x9A");

    lh_test_check_eq(test, lh_sql_stmt_step(&select), lh_sql_step_done);
    lh_sql_stmt_finalize(&select);
    sql_sqlite_memory_deinit(&m);
}

lh_void
sql_sqlite_a_failing_step_sets_the_error(lh_test_t *test)
{
    sql_sqlite_memory_t m;

    sql_sqlite_memory_init(test, &m);
    lh_test_require(test,
                    lh_sql_db_exec(&m.db, lh_str_view_lit("CREATE TABLE u(x INTEGER UNIQUE)")));
    lh_test_require(test, lh_sql_db_exec(&m.db, lh_str_view_lit("INSERT INTO u VALUES (1)")));

    lh_sql_stmt_t stmt;
    lh_test_require(test,
                    lh_sql_db_prepare(&m.db, &stmt, lh_str_view_lit("INSERT INTO u VALUES (1)")));
    lh_test_check_eq(test, lh_sql_stmt_step(&stmt), lh_sql_step_error);
    const lh_test_string_t error = sql_sqlite_error_of(&m.db);
    lh_test_check_ne(test, strstr(error.data, "UNIQUE"), lh_null);
    lh_sql_stmt_finalize(&stmt);
    sql_sqlite_memory_deinit(&m);
}

lh_void
sql_sqlite_prepare_rejects_bad_and_empty_sql(lh_test_t *test)
{
    sql_sqlite_memory_t m;

    sql_sqlite_memory_init(test, &m);
    lh_sql_stmt_t stmt;

    lh_test_check(test, !lh_sql_db_prepare(&m.db, &stmt, lh_str_view_lit("SELEKT 1")));
    lh_test_check(test, sql_sqlite_error_of(&m.db).size != 0U);
    lh_sql_stmt_finalize(&stmt);

    lh_test_check(test, !lh_sql_db_prepare(&m.db, &stmt, lh_str_view_lit("  -- nothing\n")));
    lh_test_check_string_eq(test, sql_sqlite_error_of(&m.db), "no statement in the SQL text");
    lh_sql_stmt_finalize(&stmt);
    sql_sqlite_memory_deinit(&m);
}

lh_void
sql_sqlite_a_file_that_cannot_be_opened_fails_cleanly(lh_test_t *test)
{
    lh_sql_db_t db;
    lh_sql_db_init(&db);
    lh_test_check(test, !lh_os_sql_sqlite_open(&db, lh_str_view_lit("")));
    lh_test_check_string_eq(test, sql_sqlite_error_of(&db), "empty database path");
    lh_test_check(test, !lh_os_sql_sqlite_open(&db, lh_str_view_lit("/no/such/dir/at/all/x.db")));
    lh_test_check(test, !lh_sql_db_is_open(&db));
    lh_test_check(test, sql_sqlite_error_of(&db).size != 0U);
    lh_sql_db_deinit(&db);
}

lh_void
sql_sqlite_reopening_closes_the_old_database(lh_test_t *test)
{
    sql_sqlite_memory_t m;

    sql_sqlite_memory_init(test, &m);
    lh_test_require(test, lh_sql_db_exec(&m.db, lh_str_view_lit("CREATE TABLE gone(x)")));
    lh_test_require(test, lh_os_sql_sqlite_open(&m.db, lh_str_view_lit(":memory:")));
    /* A fresh in-memory database: the table is not there any more. */
    lh_test_check(test, !lh_sql_db_exec(&m.db, lh_str_view_lit("SELECT * FROM gone")));
    sql_sqlite_memory_deinit(&m);
}

lh_void
sql_sqlite_failures_say_their_kind_and_sqlite_code(lh_test_t *test)
{
    sql_sqlite_memory_t m;

    sql_sqlite_memory_init(test, &m);
    lh_test_check(test, !lh_sql_db_exec(&m.db, lh_str_view_lit("SELECT * FROM missing")));
    lh_test_check_eq(test, lh_sql_db_get_error_kind(&m.db), lh_sql_error_kind_statement);
    lh_test_check_eq(test, lh_sql_db_get_error_code(&m.db), 1); /* SQLITE_ERROR */

    lh_sql_db_t db;
    lh_sql_db_init(&db);
    lh_test_check(test, !lh_os_sql_sqlite_open(&db, lh_str_view_lit("")));
    lh_test_check_eq(test, lh_sql_db_get_error_kind(&db), lh_sql_error_kind_usage);
    lh_test_check(test,
                  !lh_os_sql_sqlite_open(&db, lh_str_view_lit("lh_test_no_such_dir/deeper/x.db")));
    lh_test_check_eq(test, lh_sql_db_get_error_kind(&db), lh_sql_error_kind_not_found);
    lh_test_check_eq(test, lh_sql_db_get_error_code(&db) & 0xFF, 14); /* SQLITE_CANTOPEN */
    lh_sql_db_deinit(&db);
    sql_sqlite_memory_deinit(&m);
}

lh_void
sql_sqlite_get_error_kind_reads_the_primary_code_of_an_extended_one(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_sql_sqlite_get_error_kind(0), lh_sql_error_kind_other);
    lh_test_check_eq(test, lh_os_sql_sqlite_get_error_kind(19), lh_sql_error_kind_statement);
    lh_test_check_eq(test, lh_os_sql_sqlite_get_error_kind(19 | (8 << 8)),
                     lh_sql_error_kind_statement);
    lh_test_check_eq(test, lh_os_sql_sqlite_get_error_kind(8), lh_sql_error_kind_denied);
    lh_test_check_eq(test, lh_os_sql_sqlite_get_error_kind(26), lh_sql_error_kind_not_found);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(sql_sqlite, opens_an_in_memory_database),
    lh_test_entry_of(sql_sqlite, exec_runs_a_whole_script),
    lh_test_entry_of(sql_sqlite, exec_reports_the_failing_statement),
    lh_test_entry_of(sql_sqlite, exec_does_not_need_a_nul_after_the_text),
    lh_test_entry_of(sql_sqlite, binds_and_reads_every_kind),
    lh_test_entry_of(sql_sqlite, a_failing_step_sets_the_error),
    lh_test_entry_of(sql_sqlite, prepare_rejects_bad_and_empty_sql),
    lh_test_entry_of(sql_sqlite, a_file_that_cannot_be_opened_fails_cleanly),
    lh_test_entry_of(sql_sqlite, reopening_closes_the_old_database),
    lh_test_entry_of(sql_sqlite, failures_say_their_kind_and_sqlite_code),
    lh_test_entry_of(sql_sqlite, get_error_kind_reads_the_primary_code_of_an_extended_one),
};

const lh_test_list_t lh_os_sql_sqlite_tests = lh_test_list_initializer(entries);
