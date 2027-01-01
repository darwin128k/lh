#include <string.h>

#include <lh/core/net/modbus/link.h>
#include <lh/os/net.h>
#include <lh/os/net/socket.h>
#include <lh/os/thread.h>
#include <lh/os/tick.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/net/loopback.h>

/* -- A device on this machine ----------------------------------------------
   Everything in lh_mb_link was tested over a pair of arrays. These are the same
   questions over a real socket: a listener on 127.0.0.1 plays the device, with the
   ordinary blocking socket calls, and the link on the other end reads the socket's
   own stream (::lh_os_net_socket_get_stream) without ever waiting for an answer.
   There is no Modbus transport in between any more: a non-blocking socket already
   says "nothing yet" and "closed" the way a link needs them said. */

/* The captured answer to a read of three registers at 10 (see lh/core/net/modbus/link.c);
   its transaction id is overwritten with the one the request carried. */
static const lh_byte_t read_answer[] = {0x00, 0x01, 0x00, 0x00, 0x00, 0x09, 0x01, 0x03,
                                        0x06, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01};

/* A read request over MBAP is twelve bytes. */
enum
{
    request_size = 12
};

lh_u64_t
tick_us(lh_ptr self)
{
    (lh_void) self;
    return lh_os_tick_us();
}

struct device
{
    lh_os_net_socket_t listener;
    lh_u16_t port;
};

typedef struct device device_t;

/* The connection the client made; it is already in the backlog, so this does
   not wait. */

lh_void
device_accept(lh_test_t *test, device_t *self, lh_os_net_socket_t *client)
{
    lh_net_ip4_socket_addr_t peer;

    lh_os_net_socket_init(client);
    lh_test_require(test, lh_os_net_socket_accept(&self->listener, client, &peer));
}

lh_void
device_init(lh_test_t *test, device_t *self)
{
    const device_t zero = {0};

    *self = zero;

    lh_net_ip4_socket_addr_t addr = lh_test_os_net_loopback_get_addr(0);

    lh_os_net_socket_init(&self->listener);
    lh_test_check(test, lh_os_net_socket_open(&self->listener, lh_net_socket_type_tcp));
    lh_test_check(test, lh_os_net_socket_bind(&self->listener, &addr));
    lh_test_check(test, lh_os_net_socket_listen(&self->listener, 16));
    lh_test_check(test, lh_os_net_socket_get_local_addr(&self->listener, &addr));
    self->port = lh_net_ip4_socket_addr_get_port(&addr);
}

lh_void
device_deinit(device_t *self)
{
    lh_os_net_socket_close(&self->listener);
}

/* The client's side: a socket, connected without waiting longer than asked, and
   the stream a link reads. */
struct connection
{
    lh_os_net_socket_t socket;
    lh_io_stream_t stream;
};

typedef struct connection connection_t;

lh_bool_t
connection_open(connection_t *self, const lh_net_ip4_socket_addr_t addr, lh_u32_t timeout_ms)
{
    lh_os_net_socket_close(&self->socket);
    if (!lh_os_net_socket_open(&self->socket, lh_net_socket_type_tcp) ||
        !lh_os_net_socket_connect_within(&self->socket, &addr, timeout_ms))
    {
        lh_os_net_socket_close(&self->socket);
        return lh_bool_false;
    }
    lh_io_stream_t get_stream;

    lh_os_net_socket_get_stream(&self->socket, &get_stream);
    self->stream = get_stream;
    return lh_bool_true;
}

lh_void
connection_init(connection_t *self)
{
    const connection_t zero = {0};

    *self = zero;

    lh_os_net_socket_init(&self->socket);
}

lh_void
connection_deinit(connection_t *self)
{
    lh_os_net_socket_close(&self->socket);
}

/* Read one whole request off a blocking socket. */
lh_bool_t
read_request(lh_os_net_socket_t *client, lh_byte_t *request)
{
    lh_u16_t have = 0;

    while (have < request_size)
    {
        const lh_ssize_t got = lh_os_net_socket_recv(client, request + have, request_size - have);
        if (got <= 0)
        {
            return lh_bool_false;
        }
        have = (lh_u16_t)(have + got);
    }
    return lh_bool_true;
}

/* Answer @p request with the captured frame, under the request's own transaction. */
lh_void
answer(lh_test_t *test, lh_os_net_socket_t *client, const lh_byte_t *request)
{
    lh_byte_t frame[sizeof(read_answer)];

    memcpy(frame, read_answer, sizeof(frame));
    frame[0] = request[0];
    frame[1] = request[1];
    lh_test_require_eq(test, lh_os_net_socket_send(client, frame, sizeof(frame)),
                       (lh_ssize_t)sizeof(frame));
}

/* Poll until the link leaves `waiting`, a millisecond apart, for at most two
   seconds of wall time. */
lh_mb_link_state_t
poll_until_done(lh_mb_link_t *link)
{
    lh_mb_link_state_t state = lh_mb_link_waiting;

    for (int i = 0; i < 2000 && state == lh_mb_link_waiting; ++i)
    {
        state = lh_mb_link_poll(link, 1000000);
        if (state == lh_mb_link_waiting)
        {
            lh_os_thread_sleep(1);
        }
    }
    return state;
}

lh_void
os_net_modbus_tcp_a_question_is_answered_over_a_real_socket(lh_test_t *test)
{
    lh_test_require(test, lh_os_net_init());
    const lh_u16_t *values;
    lh_u16_t count = 0;

    device_t dev;

    device_init(test, &dev);
    connection_t to;

    connection_init(&to);
    lh_test_require(test, connection_open(&to, lh_test_os_net_loopback_get_addr(dev.port), 1000));
    lh_os_net_socket_t client;
    device_accept(test, &dev, &client);
    lh_mb_link_t link;
    lh_mb_link_init(&link, &to.stream, lh_mb_framing_mbap, 1, tick_us, lh_null);

    lh_test_require(test, lh_mb_link_ask(&link, 10, 3));
    lh_byte_t request[request_size];
    lh_test_require(test, read_request(&client, request));
    lh_test_check_eq(test, request[7], LH_MB_FC_READ_HOLDING);
    answer(test, &client, request);

    lh_test_require_eq(test, poll_until_done(&link), lh_mb_link_answered);
    values = lh_mb_link_take(&link, &count);
    lh_test_require_ne(test, values, lh_null);
    lh_test_check_eq(test, count, 3);
    lh_test_check_eq(test, values[0], 1);

    lh_os_net_socket_close(&client);
    device_deinit(&dev);
    connection_deinit(&to);
    lh_os_net_deinit();
}

lh_void
os_net_modbus_tcp_a_poll_with_nothing_on_the_wire_does_not_wait(lh_test_t *test)
{
    lh_test_require(test, lh_os_net_init());
    device_t dev;

    device_init(test, &dev);
    connection_t to;

    connection_init(&to);

    /* The device has the question and has not answered. A blocking read would sit
       here until it did -- and with eight devices in a pass, one quiet device would
       hold up the other seven. */
    lh_test_require(test, connection_open(&to, lh_test_os_net_loopback_get_addr(dev.port), 1000));
    lh_os_net_socket_t client;
    device_accept(test, &dev, &client);
    lh_mb_link_t link;
    lh_mb_link_init(&link, &to.stream, lh_mb_framing_mbap, 1, tick_us, lh_null);
    lh_test_require(test, lh_mb_link_ask(&link, 10, 3));

    const lh_u64_t before = lh_os_tick_us();
    for (int i = 0; i < 100; ++i)
    {
        /* Nothing came, nothing broke. */
        lh_test_require_eq(test, lh_mb_link_poll(&link, 1000000), lh_mb_link_waiting);
    }
    /* A hundred polls of an idle socket take no time. */
    lh_test_check_lt(test, lh_os_tick_us() - before, 500000u);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&link)), 0u);

    lh_os_net_socket_close(&client);
    device_deinit(&dev);
    connection_deinit(&to);
    lh_os_net_deinit();
}

lh_void
os_net_modbus_tcp_a_device_that_hangs_up_is_a_lost_stream_and_a_new_one_brings_it_back(
    lh_test_t *test)
{
    lh_test_require(test, lh_os_net_init());
    device_t dev;

    device_init(test, &dev);
    connection_t to;

    connection_init(&to);

    lh_test_require(test, connection_open(&to, lh_test_os_net_loopback_get_addr(dev.port), 1000));
    lh_os_net_socket_t client;
    device_accept(test, &dev, &client);
    lh_mb_link_t link;
    lh_mb_link_init(&link, &to.stream, lh_mb_framing_mbap, 1, tick_us, lh_null);
    lh_test_require(test, lh_mb_link_ask(&link, 10, 3));
    lh_byte_t request[request_size];
    lh_test_require(test, read_request(&client, request));

    /* The device closes without answering. A read of 0 is the peer hanging up, and
       a link that took it for "nothing yet" would wait out its timeout on every
       question from now on. */
    lh_os_net_socket_close(&client);
    lh_test_check_eq(test, poll_until_done(&link), lh_mb_link_failed);
    /* Said as a lost stream, so the app knows to reconnect. */
    lh_test_check_eq(test, lh_mb_link_get_reason(&link), lh_mb_status_lost);
    lh_test_check_eq(test, lh_mb_link_counters_get_failed(lh_mb_link_get_counters(&link)), 1u);

    /* The device is still there. */
    lh_test_require(test, connection_open(&to, lh_test_os_net_loopback_get_addr(dev.port), 1000));
    device_accept(test, &dev, &client);
    lh_mb_link_set_stream(&link, &to.stream);
    lh_test_require(test, lh_mb_link_ask(&link, 10, 3));
    lh_test_require(test, read_request(&client, request));
    answer(test, &client, request);
    lh_test_check_eq(test, poll_until_done(&link), lh_mb_link_answered);

    lh_os_net_socket_close(&client);
    device_deinit(&dev);
    connection_deinit(&to);
    lh_os_net_deinit();
}

lh_void
os_net_modbus_tcp_a_port_nobody_listens_on_is_not_connected_and_costs_no_more_than_the_timeout(
    lh_test_t *test)
{
    lh_test_require(test, lh_os_net_init());
    lh_u16_t port;

    {
        device_t gone;

        device_init(test, &gone); /* a port that was just in use and is not any more */
        port = gone.port;
        device_deinit(&gone);
    }
    /* Linux refuses it at once. Windows does not: it retries a connect that was
       reset and says "refused" only after about two seconds, even on loopback --
       so on Windows it is the timeout that answers, and the timeout is the bound. */
    const lh_u64_t before = lh_os_tick_us();
    connection_t to;

    connection_init(&to);
    lh_test_check(test, !connection_open(&to, lh_test_os_net_loopback_get_addr(port), 300));
    /* Never much longer than the timeout. */
    lh_test_check_lt(test, lh_os_tick_us() - before, 300000u + 500000u);
    connection_deinit(&to);
    lh_os_net_deinit();
}

lh_void
os_net_modbus_tcp_an_address_that_never_answers_costs_the_timeout_and_no_more(lh_test_t *test)
{
    lh_test_require(test, lh_os_net_init());
    lh_net_ip4_t ip;

    /* 10.255.255.1 is private and routed nowhere: a connect to it is not refused,
       it is simply never answered, which is what a switched-off device looks like.
       Left to the operating system that is tens of seconds; here it is 200 ms. A
       machine with no route at all refuses it at once, which is as good. */
    lh_net_ip4_init(&ip, 10, 255, 255, 1);
    lh_net_ip4_socket_addr_t nowhere;
    lh_net_ip4_socket_addr_init(&nowhere, &ip, 502);
    const lh_u64_t before = lh_os_tick_us();
    connection_t to;

    connection_init(&to);
    lh_test_check(test, !connection_open(&to, nowhere, 200));
    lh_test_check_lt(test, lh_os_tick_us() - before, 1500000u);
    connection_deinit(&to);
    lh_os_net_deinit();
}

lh_void
os_net_modbus_tcp_eight_devices_answer_in_any_order_on_eight_connections(lh_test_t *test)
{
    lh_test_require(test, lh_os_net_init());

    enum
    {
        devices_count = 8
    };

    lh_byte_t request[devices_count][request_size];
    int answered = 0;

    /* Every link has a question out at once, and the devices answer last first.
       Nobody waits for anybody: the first answer to arrive is the first one read. */
    lh_mb_link_t link[devices_count];
    lh_os_net_socket_t client[devices_count];
    device_t dev;

    device_init(test, &dev);
    connection_t to[devices_count];
    for (int i = 0; i < devices_count; ++i)
    {
        connection_init(&to[i]);
        lh_test_require(test,
                        connection_open(&to[i], lh_test_os_net_loopback_get_addr(dev.port), 1000));
        device_accept(test, &dev, &client[i]);
        lh_mb_link_init(&link[i], &to[i].stream, lh_mb_framing_mbap, 1, tick_us, lh_null);
        lh_test_require(test, lh_mb_link_ask(&link[i], 10, 3));
    }
    for (int i = 0; i < devices_count; ++i)
    {
        lh_test_require(test, read_request(&client[i], request[i]));
    }
    for (int i = devices_count - 1; i >= 0; --i)
    {
        answer(test, &client[i], request[i]);
        /* Only device i has answered so far; the others are still waiting, and
           polling them must not hold this one up. */
        for (int j = 0; j < devices_count; ++j)
        {
            if (j != i && lh_mb_link_get_state(&link[j]) == lh_mb_link_waiting)
            {
                lh_test_check_eq(test, lh_mb_link_poll(&link[j], 1000000), lh_mb_link_waiting);
            }
        }
        if (poll_until_done(&link[i]) == lh_mb_link_answered)
        {
            ++answered;
        }
    }
    lh_test_check_eq(test, answered, devices_count);

    for (int i = 0; i < devices_count; ++i)
    {
        lh_os_net_socket_close(&client[i]);
        connection_deinit(&to[i]);
    }
    device_deinit(&dev);
    lh_os_net_deinit();
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_net_modbus_tcp, a_question_is_answered_over_a_real_socket),
    lh_test_entry_of(os_net_modbus_tcp, a_poll_with_nothing_on_the_wire_does_not_wait),
    lh_test_entry_of(os_net_modbus_tcp,
                     a_device_that_hangs_up_is_a_lost_stream_and_a_new_one_brings_it_back),
    lh_test_entry_of(os_net_modbus_tcp,
                     a_port_nobody_listens_on_is_not_connected_and_costs_no_more_than_the_timeout),
    lh_test_entry_of(os_net_modbus_tcp,
                     an_address_that_never_answers_costs_the_timeout_and_no_more),
    lh_test_entry_of(os_net_modbus_tcp, eight_devices_answer_in_any_order_on_eight_connections),
};

const lh_test_list_t lh_os_net_modbus_tcp_tests = lh_test_list_initializer(entries);
