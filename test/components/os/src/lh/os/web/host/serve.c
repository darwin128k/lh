/**
 * @file serve.c
 * @brief The web host as a server: on its own loop thread, many connections at
 *        once, a slow client that holds nobody else, a streamed body in pieces,
 *        and a stop that aborts what is unfinished.
 */

#include <string.h>

#include <lh/config.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

#if LH_LIBRARY_OPTION_OS

#    include <lh/core/atomic/uint.h>
#    include <lh/core/attribute/unused.h>
#    include <lh/os/net.h>
#    include <lh/os/net/socket.h>
#    include <lh/os/system/net/socket.h>
#    include <lh/os/thread.h>
#    include <lh/os/tick.h>
#    include <lh/os/web/host.h>
#    include <lh/os/web/host/gate.h>
#    include <lh/os/web/host/tap.h>
#    include <lh/test/os/net/loopback.h>

/* Everything the peer sends until it closes, or until @p wait_ms pass. */
lh_test_string_t
ui_web_host_serve_read_all(lh_os_net_socket_t *sock, lh_u32_t wait_ms)
{
    lh_test_string_t out = lh_test_string_from("");
    lh_os_net_socket_t *watch[] = {sock};
    const lh_u64_t t0 = lh_os_tick_ms64();

    while (lh_os_tick_ms64() - t0 < wait_ms)
    {
        if (lh_os_net_socket_wait(watch, 1U, lh_null, 0U, 50U) <= 0)
        {
            continue;
        }
        char buf[512];
        const lh_ssize_t got = lh_os_net_socket_recv(sock, buf, sizeof(buf));
        if (got <= 0)
        {
            break;
        }
        lh_test_string_append_bytes(&out, buf, (lh_usize_t)got);
    }
    return out;
}

/* A buffered route answering "pong". */
lh_bool_t
ui_web_host_serve_ping(lh_ptr ctx, const lh_http_request_t *request,
                       const lh_http_header_t *headers, const lh_str_view_t *body,
                       lh_os_net_socket_t *client)
{
    LH_ATTRIBUTE_UNUSED(ctx);
    LH_ATTRIBUTE_UNUSED(headers);
    LH_ATTRIBUTE_UNUSED(body);
    LH_ATTRIBUTE_UNUSED(lh_os_web_host_try_reply_text(client, request, 200U, "pong", 4U));
    return lh_bool_true;
}

/* A streaming route counts its calls and keeps what it read. The body belongs to
   the thread of the host until that has ended. */
struct ui_web_host_serve_staged
{
    lh_test_string_t body;
    lh_atomic_uint_t calls;
    lh_atomic_uint_t commits;
    lh_atomic_uint_t aborts;
};

typedef struct ui_web_host_serve_staged ui_web_host_serve_staged_t;

lh_bool_t
ui_web_host_serve_stage(lh_ptr ctx, const lh_http_request_t *request,
                        const lh_http_header_t *headers, lh_io_reader_t *body)
{
    ui_web_host_serve_staged_t *staged = (ui_web_host_serve_staged_t *)ctx;
    char buf[64];

    LH_ATTRIBUTE_UNUSED(request);
    LH_ATTRIBUTE_UNUSED(headers);
    LH_ATTRIBUTE_UNUSED(lh_atomic_uint_fetch_add_acq_rel(&staged->calls, 1U));
    for (;;)
    {
        const lh_ssize_t got = lh_io_reader_read(body, buf, sizeof(buf));
        if (got == 0 || got == LH_IO_PENDING)
        {
            return lh_bool_true;
        }
        if (got < 0)
        {
            return lh_bool_false;
        }
        lh_test_string_append_bytes(&staged->body, buf, (lh_usize_t)got);
    }
}

lh_void
ui_web_host_serve_commit(lh_ptr ctx, const lh_http_request_t *request,
                         const lh_http_header_t *headers, lh_os_net_socket_t *client)
{
    ui_web_host_serve_staged_t *staged = (ui_web_host_serve_staged_t *)ctx;

    LH_ATTRIBUTE_UNUSED(headers);
    LH_ATTRIBUTE_UNUSED(lh_atomic_uint_fetch_add_acq_rel(&staged->commits, 1U));
    LH_ATTRIBUTE_UNUSED(lh_os_web_host_try_reply_text(client, request, 200U, "stored", 6U));
}

lh_void
ui_web_host_serve_abort(lh_ptr ctx, const lh_http_request_t *request,
                        const lh_http_header_t *headers, lh_os_net_socket_t *client)
{
    ui_web_host_serve_staged_t *staged = (ui_web_host_serve_staged_t *)ctx;

    LH_ATTRIBUTE_UNUSED(request);
    LH_ATTRIBUTE_UNUSED(headers);
    LH_ATTRIBUTE_UNUSED(client);
    LH_ATTRIBUTE_UNUSED(lh_atomic_uint_fetch_add_acq_rel(&staged->aborts, 1U));
}

/* One host with a /ping route and a streaming /data route, on its own thread. */
struct ui_web_host_served
{
    lh_os_web_app_route_t routes[1];
    lh_os_web_app_route_t match;
    lh_os_web_app_stream_route_t stream;
    lh_os_web_app_t app;
    ui_web_host_serve_staged_t state;
    lh_net_port_t port;
    lh_os_web_host_t *host;
};

typedef struct ui_web_host_served ui_web_host_served_t;

lh_bool_t
ui_web_host_served_init(ui_web_host_served_t *self)
{
    memset(self, 0, sizeof(*self));
    self->state.body = lh_test_string_from("");
    lh_os_web_app_route_set_method(&self->routes[0], "GET");
    lh_os_web_app_route_set_method_len(&self->routes[0], 3U);
    lh_os_web_app_route_set_path(&self->routes[0], "/ping");
    lh_os_web_app_route_set_path_len(&self->routes[0], 5U);
    lh_os_web_app_route_set_handler(&self->routes[0], ui_web_host_serve_ping);
    lh_os_web_app_route_set_method(&self->match, "POST");
    lh_os_web_app_route_set_method_len(&self->match, 4U);
    lh_os_web_app_route_set_path(&self->match, "/data");
    lh_os_web_app_route_set_path_len(&self->match, 5U);
    lh_os_web_app_stream_route_init(&self->stream, &self->match, ui_web_host_serve_stage,
                                    ui_web_host_serve_commit, ui_web_host_serve_abort, 1U << 20,
                                    1024U, 10000U);
    lh_os_web_app_init(&self->app, self->routes, 1U);
    lh_os_web_app_set_stream_routes(&self->app, &self->stream);
    lh_os_web_app_set_nstream_routes(&self->app, 1U);
    lh_os_web_app_set_ctx(&self->app, &self->state);
    self->port = lh_test_os_net_loopback_get_free_port();
    self->host = lh_os_web_host_try_create(&self->app, self->port);
    return self->host != lh_null && lh_os_web_host_try_start(self->host);
}

/* Ends the thread of the host too; what it left may be read afterwards. */
lh_void
ui_web_host_served_deinit(ui_web_host_served_t *self)
{
    lh_os_web_host_destroy(self->host);
    self->host = lh_null;
}

lh_bool_t
ui_web_host_serve_send(lh_os_net_socket_t *socket, lh_str_cptr text)
{
    return lh_os_net_socket_send_all(socket, text, strlen(text));
}

static const char ping[] = "GET /ping HTTP/1.1\r\nHost: x\r\n\r\n";

lh_void
ui_web_host_serve_answers_on_its_own_thread_and_stops(lh_test_t *test)
{
    ui_web_host_served_t served;
    lh_os_net_socket_t client;

    lh_test_require(test, lh_os_net_init());
    lh_test_require(test, ui_web_host_served_init(&served));
    lh_test_require(test, lh_test_os_net_loopback_connect(&client, served.port));
    lh_test_require(test, ui_web_host_serve_send(&client, ping));
    const lh_test_string_t reply = ui_web_host_serve_read_all(&client, 3000U);
    lh_os_net_socket_close(&client);
    lh_test_at_text(test, reply.data);
    lh_test_check(test, strncmp(reply.data, "HTTP/1.1 200", 12U) == 0);
    lh_test_check_ne(test, strstr(reply.data, "pong"), lh_null);
    lh_test_check(test, lh_os_web_host_try_stop(served.host, 5000U));
    ui_web_host_served_deinit(&served);
    lh_os_net_deinit();
}

/* One client sends half a head and stalls; another is answered meanwhile. */
lh_void
ui_web_host_serve_a_slow_client_holds_nobody_else(lh_test_t *test)
{
    ui_web_host_served_t served;
    lh_os_net_socket_t slow;
    lh_os_net_socket_t fast;

    lh_test_require(test, lh_os_net_init());
    lh_test_require(test, ui_web_host_served_init(&served));
    lh_test_require(test, lh_test_os_net_loopback_connect(&slow, served.port));
    lh_test_require(test, ui_web_host_serve_send(&slow, "GET /pi"));
    LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(50U));
    lh_test_require(test, lh_test_os_net_loopback_connect(&fast, served.port));
    const lh_u64_t t0 = lh_os_tick_ms64();
    lh_test_require(test, ui_web_host_serve_send(&fast, ping));
    const lh_test_string_t quick = ui_web_host_serve_read_all(&fast, 1500U);
    const lh_u64_t took = lh_os_tick_ms64() - t0;
    lh_os_net_socket_close(&fast);
    lh_test_check_ne(test, strstr(quick.data, "pong"), lh_null);
    /* The old host read one request at a time: it would wait out the slow one. */
    lh_test_check_lt(test, took, 1500U);
    /* The slow one finishes its request afterwards and is answered too. */
    lh_test_require(test, ui_web_host_serve_send(&slow, "ng HTTP/1.1\r\nHost: x\r\n\r\n"));
    const lh_test_string_t late = ui_web_host_serve_read_all(&slow, 1500U);
    lh_test_check_ne(test, strstr(late.data, "pong"), lh_null);
    lh_os_net_socket_close(&slow);
    ui_web_host_served_deinit(&served);
    lh_os_net_deinit();
}

/* A streamed body sent in pieces reaches the handler over several calls,
   and the route commits once, after the end. */
lh_void
ui_web_host_serve_a_streamed_body_arrives_in_pieces(lh_test_t *test)
{
    ui_web_host_served_t served;
    lh_os_net_socket_t client;
    lh_test_string_t expected = lh_test_string_from("");

    lh_test_require(test, lh_os_net_init());
    lh_test_require(test, ui_web_host_served_init(&served));
    lh_test_require(test, lh_test_os_net_loopback_connect(&client, served.port));
    lh_test_require(
        test, ui_web_host_serve_send(
                  &client, "POST /data HTTP/1.1\r\nHost: x\r\nTransfer-Encoding: chunked\r\n\r\n"));
    for (int i = 0; i < 5; ++i)
    {
        const lh_test_string_t piece = lh_test_string_from_char((lh_char_t)('a' + i), 100U);
        lh_test_string_t chunk = lh_test_string_from("64\r\n");
        lh_test_string_append_string(&expected, piece);
        lh_test_string_append_string(&chunk, piece);
        lh_test_string_append(&chunk, "\r\n");
        lh_test_require(test, ui_web_host_serve_send(&client, chunk.data));
        LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(40U));
    }
    lh_test_require(test, ui_web_host_serve_send(&client, "0\r\n\r\n"));
    const lh_test_string_t reply = ui_web_host_serve_read_all(&client, 3000U);
    lh_os_net_socket_close(&client);
    ui_web_host_served_deinit(&served);
    lh_test_check_ne(test, strstr(reply.data, "stored"), lh_null);
    lh_test_check_strings_eq(test, served.state.body, expected);
    lh_test_check_gt(test, lh_atomic_uint_get_acquire(&served.state.calls), 1U);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&served.state.commits), 1U);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&served.state.aborts), 0U);
    lh_os_net_deinit();
}

/* Destroying the host while a body is still arriving aborts that route. */
lh_void
ui_web_host_serve_destroy_aborts_an_unfinished_stream(lh_test_t *test)
{
    ui_web_host_served_t served;
    lh_os_net_socket_t client;

    lh_test_require(test, lh_os_net_init());
    lh_test_require(test, ui_web_host_served_init(&served));
    lh_test_require(test, lh_test_os_net_loopback_connect(&client, served.port));
    lh_test_require(
        test, ui_web_host_serve_send(
                  &client, "POST /data HTTP/1.1\r\nHost: x\r\nContent-Length: 1000\r\n\r\n12345"));
    for (int i = 0; i < 200 && lh_atomic_uint_get_acquire(&served.state.calls) == 0U; ++i)
    {
        LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(5U));
    }
    ui_web_host_served_deinit(&served);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&served.state.aborts), 1U);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&served.state.commits), 0U);
    lh_os_net_socket_close(&client);
    lh_os_net_deinit();
}

lh_void
ui_web_host_serve_refuses_a_null_application(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_web_host_try_create(lh_null, 1U), lh_null);
}

/* The gate lets one receive through per readiness. */
lh_void
ui_web_host_gate_receives_once_per_readiness(lh_test_t *test)
{
    lh_os_system_net_socket_handle_t handles[2];
    lh_os_net_socket_t a;
    lh_os_net_socket_t b;
    lh_os_web_host_gate_t gate;
    lh_io_reader_t reader;
    char buf[8];

    lh_test_require(test, lh_os_net_init());
    lh_test_require(test,
                    lh_os_system_net_socket_pair(handles, LH_OS_SYSTEM_NET_SOCKET_PAIR_TIMEOUT_MS));
    lh_os_net_socket_init(&a);
    lh_os_net_socket_init(&b);
    lh_os_net_socket_set_handle(&a, handles[0]);
    lh_os_net_socket_set_handle(&b, handles[1]);
    lh_test_require(test, lh_os_net_socket_send_all(&b, "abcd", 4U));
    lh_os_web_host_gate_init(&gate, &a);
    lh_os_web_host_gate_get_reader(&gate, &reader);
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, sizeof(buf)), LH_IO_PENDING);
    /* As the host does: the gate opens only once a wait found the socket readable. */
    lh_os_net_socket_t *watch[] = {&a};
    lh_test_require_gt(test, lh_os_net_socket_wait(watch, 1U, lh_null, 0U, 2000U), 0);
    lh_os_web_host_gate_set_ready(&gate, lh_bool_true);
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, 2U), 2);
    lh_test_check(test, !lh_os_web_host_gate_is_ready(&gate));
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, sizeof(buf)), LH_IO_PENDING);
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, 0U), 0);
    lh_test_check_eq(test, lh_os_web_host_gate_get_socket(&gate), &a);
    lh_os_net_socket_close(&a);
    lh_os_net_socket_close(&b);
    lh_os_net_deinit();
}

struct ui_web_host_tap_script
{
    lh_ssize_t results[4];
    int at;
};

typedef struct ui_web_host_tap_script ui_web_host_tap_script_t;

lh_ssize_t
ui_web_host_tap_script_read(lh_self_ptr context, lh_ptr out, lh_usize_t size)
{
    ui_web_host_tap_script_t *script = (ui_web_host_tap_script_t *)context;

    LH_ATTRIBUTE_UNUSED(out);
    LH_ATTRIBUTE_UNUSED(size);
    return script->results[script->at++];
}

/* The tap remembers the last result, so the host knows why a handler stopped. */
lh_void
ui_web_host_tap_remembers_the_last_result(lh_test_t *test)
{
    ui_web_host_tap_script_t script = {{3, LH_IO_PENDING, 0, LH_IO_ERROR}, 0};
    lh_io_reader_t source;
    lh_io_reader_t reader;
    lh_os_web_host_tap_t tap;
    char buf[4];

    lh_io_reader_init(&source, ui_web_host_tap_script_read, &script);
    lh_os_web_host_tap_init(&tap, &source);
    lh_test_check_eq(test, lh_os_web_host_tap_get_last(&tap), LH_OS_WEB_HOST_TAP_NOTHING_YET);
    lh_test_check(test, !lh_os_web_host_tap_is_at_end(&tap));
    lh_os_web_host_tap_get_reader(&tap, &reader);
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, sizeof(buf)), 3);
    lh_test_check(test, !lh_os_web_host_tap_is_pending(&tap));
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, sizeof(buf)), LH_IO_PENDING);
    lh_test_check(test, lh_os_web_host_tap_is_pending(&tap));
    lh_test_check(test, !lh_os_web_host_tap_is_failed(&tap));
    /* Passes nothing, remembers nothing. */
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, 0U), 0);
    lh_test_check(test, lh_os_web_host_tap_is_pending(&tap));
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, sizeof(buf)), 0);
    lh_test_check(test, lh_os_web_host_tap_is_at_end(&tap));
    lh_test_check_eq(test, lh_io_reader_read(&reader, buf, sizeof(buf)), LH_IO_ERROR);
    lh_test_check(test, lh_os_web_host_tap_is_failed(&tap));
}

#endif /* LH_LIBRARY_OPTION_OS */

static const lh_test_entry_t entries[] = {
#if LH_LIBRARY_OPTION_OS
    lh_test_entry_of(ui_web_host_serve, answers_on_its_own_thread_and_stops),
    lh_test_entry_of(ui_web_host_serve, a_slow_client_holds_nobody_else),
    lh_test_entry_of(ui_web_host_serve, a_streamed_body_arrives_in_pieces),
    lh_test_entry_of(ui_web_host_serve, destroy_aborts_an_unfinished_stream),
    lh_test_entry_of(ui_web_host_serve, refuses_a_null_application),
    lh_test_entry_of(ui_web_host_gate, receives_once_per_readiness),
    lh_test_entry_of(ui_web_host_tap, remembers_the_last_result),
#endif /* LH_LIBRARY_OPTION_OS */
};

const lh_test_list_t lh_os_web_host_serve_tests = lh_test_list_initializer(entries);
