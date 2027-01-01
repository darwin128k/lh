/**
 * @file worker.c
 * @brief The SQL worker: one connection opened once on its thread, used by every
 *        task in order, closed and released on the same thread.
 */

#include <string.h>

#include <lh/core/atomic/bool.h>
#include <lh/core/atomic/uint.h>
#include <lh/os/sql/sqlite.h>
#include <lh/os/sql/worker.h>
#include <lh/rail/mailbox.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/rail/dispatch.h>
#include <lh/test/thread.h>

/* What the connect and release calls saw. */
struct connection
{
    lh_atomic_uint_t connects;
    lh_atomic_uint_t releases;
    lh_atomic_bool_t is_refused;
    lh_ptr connect_on;
    lh_ptr release_on;
};

lh_bool_t
connection_open_in_memory(lh_ptr user, lh_sql_db_t *db)
{
    struct connection *self = user;

    lh_atomic_uint_fetch_add_acq_rel(&self->connects, 1U);
    self->connect_on = lh_test_thread_get_id();
    return !lh_atomic_bool_get_acquire(&self->is_refused) &&
           lh_os_sql_sqlite_open(db, lh_str_view_lit(":memory:"));
}

lh_void
connection_release(lh_ptr user)
{
    struct connection *self = user;

    lh_atomic_uint_fetch_add_acq_rel(&self->releases, 1U);
    self->release_on = lh_test_thread_get_id();
}

/* One query task: a statement run on the worker, its outcome read at dispatch. */
struct query
{
    lh_rail_task_t task;
    const char *sql;
    lh_bool_t is_done;
    lh_bool_t is_open;
    lh_sllong_t value;
    lh_ptr ran_on;
    int completes;
};

lh_void
query_run(lh_ptr user, lh_ptr local)
{
    struct query *self = user;
    lh_os_sql_worker_t *worker = lh_os_sql_worker_from_local(local);
    lh_sql_stmt_t stmt;
    lh_str_view_t text;

    self->ran_on = lh_test_thread_get_id();
    self->is_open = lh_os_sql_worker_try_ensure_open(worker);
    if (!self->is_open)
    {
        return;
    }
    lh_sql_db_t *db = lh_os_sql_worker_get_db_mut(worker);
    lh_str_view_init(&text, self->sql);
    if (strncmp(self->sql, "SELECT", 6) != 0)
    {
        self->is_done = lh_sql_db_exec(db, text);
        return;
    }
    lh_sql_stmt_init(&stmt, db);
    if (lh_sql_db_prepare(db, &stmt, text) && lh_sql_stmt_step(&stmt) == lh_sql_step_row)
    {
        self->value = lh_sql_stmt_get_column_sint(&stmt, 0U);
        self->is_done = lh_bool_true;
    }
    lh_sql_stmt_finalize(&stmt);
}

lh_void
query_complete(lh_ptr user)
{
    ++((struct query *)user)->completes;
}

lh_bool_t
query_submit(struct query *self, const char *sql, lh_os_sql_worker_t *worker,
             lh_rail_mailbox_t *mailbox)
{
    *self = (struct query){0};
    self->sql = sql;
    self->value = -1;
    lh_rail_task_init(&self->task, query_run, query_complete, lh_null, self);
    return lh_rail_executor_try_submit(lh_os_sql_worker_get_executor(worker), &self->task, mailbox);
}

/* The tasks share one connection: a table made by the first is there for the
   next (":memory:" is one database per connection), and it was opened once. */
lh_void
os_sql_worker_tasks_share_one_connection_opened_once(lh_test_t *test)
{
    static const char *const texts[] = {"CREATE TABLE t (v INTEGER)", "INSERT INTO t VALUES (40)",
                                        "INSERT INTO t VALUES (2)", "SELECT SUM(v) FROM t",
                                        "SELECT COUNT(*) FROM t"};

    enum
    {
        count = sizeof(texts) / sizeof(texts[0])
    };

    struct connection connection = {0};
    struct query queries[count];
    lh_os_sql_worker_t worker;
    lh_rail_mailbox_t mailbox;

    lh_test_require(test, lh_os_sql_worker_try_start(&worker, connection_open_in_memory,
                                                     connection_release, &connection));
    lh_rail_mailbox_init(&mailbox, 16U);
    for (int i = 0; i < count; ++i)
    {
        lh_test_check(test, query_submit(&queries[i], texts[i], &worker, &mailbox));
    }
    lh_test_check_eq(test, lh_test_os_rail_dispatch(&mailbox, count), count);
    lh_test_check(test, lh_os_sql_worker_try_stop(&worker, lh_rail_stop_kind_drain, 10000U));
    lh_os_sql_worker_destroy(&worker);
    for (int i = 0; i < count; ++i)
    {
        lh_test_at_text(test, texts[i]);
        lh_test_check(test, queries[i].is_done);
        lh_test_check_eq(test, queries[i].completes, 1);
        lh_test_check_eq(test, queries[i].ran_on, connection.connect_on);
    }
    lh_test_check_eq(test, queries[3].value, 42);
    lh_test_check_eq(test, queries[4].value, 2);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&connection.connects), 1U);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&connection.releases), 1U);
    lh_test_check_ne(test, connection.connect_on, lh_test_thread_get_id());
    lh_test_check_eq(test, connection.release_on, connection.connect_on);
}

/* A connection that failed at the start is opened again by the next task. */
lh_void
os_sql_worker_a_task_reconnects_a_closed_connection(lh_test_t *test)
{
    struct connection connection = {0};
    struct query first;
    struct query second;
    lh_os_sql_worker_t worker;
    lh_rail_mailbox_t mailbox;

    lh_atomic_bool_set_release(&connection.is_refused, lh_bool_true);
    lh_test_require(
        test, lh_os_sql_worker_try_start(&worker, connection_open_in_memory, lh_null, &connection));
    lh_rail_mailbox_init(&mailbox, 4U);
    lh_test_check(test, query_submit(&first, "SELECT 1", &worker, &mailbox));
    lh_test_check_eq(test, lh_test_os_rail_dispatch(&mailbox, 1U), 1U);
    lh_test_check(test, !first.is_open);
    lh_atomic_bool_set_release(&connection.is_refused, lh_bool_false); /* the server is back */
    lh_test_check(test, query_submit(&second, "SELECT 7", &worker, &mailbox));
    lh_test_check_eq(test, lh_test_os_rail_dispatch(&mailbox, 1U), 1U);
    lh_os_sql_worker_destroy(&worker);
    lh_test_check(test, second.is_open);
    lh_test_check(test, second.is_done);
    lh_test_check_eq(test, second.value, 7);
    /* start, first task, second task */
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&connection.connects), 3U);
}

lh_void
os_sql_worker_refuses_a_missing_connect_call(lh_test_t *test)
{
    lh_os_sql_worker_t worker;

    lh_test_check(test, !lh_os_sql_worker_try_start(&worker, lh_null, lh_null, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_sql_worker, tasks_share_one_connection_opened_once),
    lh_test_entry_of(os_sql_worker, a_task_reconnects_a_closed_connection),
    lh_test_entry_of(os_sql_worker, refuses_a_missing_connect_call),
};

const lh_test_list_t lh_os_sql_worker_tests = lh_test_list_initializer(entries);
