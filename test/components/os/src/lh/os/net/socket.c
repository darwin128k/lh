/**
 * @file socket.c
 * @brief Waiting on sockets: what a server loop calls instead of sleeping.
 */

#include <stdio.h>
#include <string.h>

#include <lh/os/fs/file.h>
#include <lh/os/net.h>
#include <lh/os/net/socket.h>
#include <lh/os/system/net/socket/handle.h>
#include <lh/os/tick.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/fs/file.h>

struct pair
{
    lh_os_net_socket_t listener;
    lh_os_net_socket_t client;
    lh_os_net_socket_t server;
};

typedef struct pair pair_t;

lh_void
pair_init(lh_test_t *test, pair_t *self)
{
    const pair_t zero = {0};

    *self = zero;

    lh_test_check(test, lh_os_net_init());
    lh_net_ip4_t ip;
    lh_net_ip4_init(&ip, 127, 0, 0, 1);
    lh_net_ip4_socket_addr_t addr;
    lh_net_ip4_socket_addr_init(&addr, &ip, 0);
    lh_os_net_socket_init(&self->listener);
    lh_os_net_socket_init(&self->client);
    lh_os_net_socket_init(&self->server);
    lh_test_check(test, lh_os_net_socket_open(&self->listener, lh_net_socket_type_tcp));
    lh_test_check(test, lh_os_net_socket_bind(&self->listener, &addr));
    lh_test_check(test, lh_os_net_socket_listen(&self->listener, 4));
    lh_test_check(test, lh_os_net_socket_get_local_addr(&self->listener, &addr));
    lh_test_check(test, lh_os_net_socket_open(&self->client, lh_net_socket_type_tcp));
    lh_test_check(test, lh_os_net_socket_connect(&self->client, &addr));
    lh_net_ip4_socket_addr_t peer;
    lh_test_check(test, lh_os_net_socket_accept(&self->listener, &self->server, &peer));
}

lh_void
pair_deinit(pair_t *self)
{
    lh_os_net_socket_close(&self->server);
    lh_os_net_socket_close(&self->client);
    lh_os_net_socket_close(&self->listener);
}

lh_void
os_net_socket_wait_with_nothing_to_watch_answers_at_once(lh_test_t *test)
{
    const lh_u64_t t0 = lh_os_tick_ms();

    lh_test_check_eq(test, lh_os_net_socket_wait(lh_null, 0u, lh_null, 0u, 500u),
                     LH_OS_RESULT_PENDING);
    lh_test_check_lt(test, lh_os_tick_ms() - t0, 400u);
}

lh_void
os_net_socket_wait_times_out_on_a_quiet_socket_and_wakes_on_data(lh_test_t *test)
{
    pair_t p;

    pair_init(test, &p);
    lh_os_net_socket_t *const read[1] = {&p.server};
    const char byte = 'x';

    lh_test_check_eq(test, lh_os_net_socket_wait(read, 1u, lh_null, 0u, 20u), LH_OS_RESULT_PENDING);
    lh_test_require_eq(test, lh_os_net_socket_send(&p.client, (lh_ptr)&byte, 1u), 1);
    lh_test_check_eq(test, lh_os_net_socket_wait(read, 1u, lh_null, 0u, 2000u), 1);
    pair_deinit(&p);
}

lh_void
os_net_socket_a_listener_is_readable_when_a_connection_waits(lh_test_t *test)
{
    pair_t p;

    pair_init(test, &p);
    lh_os_net_socket_t *const read[1] = {&p.listener};

    lh_test_check_eq(test, lh_os_net_socket_wait(read, 1u, lh_null, 0u, 0u), LH_OS_RESULT_PENDING);
    lh_net_ip4_socket_addr_t addr;
    lh_test_require(test, lh_os_net_socket_get_local_addr(&p.listener, &addr));
    lh_os_net_socket_t late;
    lh_os_net_socket_init(&late);
    lh_test_require(test, lh_os_net_socket_open(&late, lh_net_socket_type_tcp));
    lh_test_require(test, lh_os_net_socket_connect(&late, &addr));
    lh_test_check_eq(test, lh_os_net_socket_wait(read, 1u, lh_null, 0u, 2000u), 1);
    lh_os_net_socket_close(&late);
    pair_deinit(&p);
}

lh_void
os_net_socket_a_connected_socket_is_writable_and_takes_no_delay(lh_test_t *test)
{
    pair_t p;

    pair_init(test, &p);
    lh_os_net_socket_t *const write[1] = {&p.server};

    lh_test_check(test, lh_os_net_socket_set_no_delay(&p.server, lh_bool_true));
    lh_test_check(test, lh_os_net_socket_set_no_delay(&p.server, lh_bool_false));
    lh_test_check_eq(test, lh_os_net_socket_wait(lh_null, 0u, write, 1u, 2000u), 1);
    pair_deinit(&p);
}

lh_void
os_net_socket_get_poll_watches_the_socket_for_the_events(lh_test_t *test)
{
    const char byte = 'x';

    lh_os_net_socket_poll_t entry;
    pair_t p;

    pair_init(test, &p);
    lh_os_net_socket_get_poll(&p.server, lh_os_net_socket_poll_read, &entry);
    lh_test_check_eq(test, lh_os_net_socket_poll_get_handle(&entry),
                     lh_os_net_socket_get_handle(&p.server));
    lh_test_check_eq(test, lh_os_net_socket_poll_get_events(&entry), lh_os_net_socket_poll_read);
    lh_test_check_eq(test, lh_os_net_socket_poll_get_ready(&entry), 0u);
    lh_test_check_eq(test, lh_os_net_socket_poll(&entry, 1u, 0u), LH_OS_RESULT_PENDING);
    lh_test_require_eq(test, lh_os_net_socket_send(&p.client, (lh_ptr)&byte, 1u), 1);
    lh_test_check_eq(test, lh_os_net_socket_poll(&entry, 1u, 2000u), 1);
    lh_test_check(test, lh_os_net_socket_poll_is_readable(&entry));
    pair_deinit(&p);
}

lh_void
os_net_socket_an_empty_poll_entry_is_skipped(lh_test_t *test)
{
    const char byte = 'x';

    lh_os_net_socket_poll_t entries[2];
    lh_os_net_socket_poll_init_empty(&entries[0]);
    lh_test_check_eq(test, lh_os_net_socket_poll_get_handle(&entries[0]),
                     LH_OS_SYSTEM_NET_SOCKET_HANDLE_INVALID);
    lh_test_check_eq(test, lh_os_net_socket_poll_get_events(&entries[0]), 0u);
    lh_test_check_eq(test, lh_os_net_socket_poll_get_ready(&entries[0]), 0u);
    pair_t p;

    pair_init(test, &p);
    lh_os_net_socket_get_poll(&p.server, lh_os_net_socket_poll_read, &entries[1]);
    lh_test_require_eq(test, lh_os_net_socket_send(&p.client, (lh_ptr)&byte, 1u), 1);
    lh_test_check_eq(test, lh_os_net_socket_poll(entries, 2u, 2000u), 1);
    lh_test_check_eq(test, lh_os_net_socket_poll_get_ready(&entries[0]), 0u);
    lh_test_check(test, lh_os_net_socket_poll_is_readable(&entries[1]));
    pair_deinit(&p);
}

lh_void
os_net_socket_send_file_sends_from_the_offset_and_advances_it(lh_test_t *test)
{
    const char *name = "lh-test-socket-send-file.tmp";

    lh_test_require(test, lh_test_os_fs_file_write(name, "0123456789"));
    lh_os_fs_file_t source;
    lh_os_fs_file_init(&source);
    lh_test_require(test, lh_os_fs_file_open_cstr(&source, name, lh_fs_file_mode_read));
    lh_u64_t offset = 4;
    char got[8] = {0};
    lh_usize_t received = 0;

    pair_t p;

    pair_init(test, &p);
    while (offset < 10)
    {
        const lh_u64_t before = offset;
        const lh_ssize_t sent = lh_os_net_socket_send_file(&p.server, &source, &offset, 64u);
        lh_test_require_gt(test, sent, 0);
        lh_test_require_eq(test, offset, before + (lh_u64_t)sent);
    }
    lh_test_check_eq(test, lh_os_net_socket_send_file(&p.server, &source, &offset, 64u), 0);
    lh_test_check_eq(test, offset, 10u);
    while (received < 6u)
    {
        const lh_ssize_t n = lh_os_net_socket_recv(&p.client, got + received, 6u - received);
        lh_test_require_gt(test, n, 0);
        received += (lh_usize_t)n;
    }
    lh_test_check_eq(test, memcmp(got, "456789", 6), 0);
    lh_os_fs_file_deinit(&source);
    lh_test_check_eq(test, remove(name), 0);
    pair_deinit(&p);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_net_socket, wait_with_nothing_to_watch_answers_at_once),
    lh_test_entry_of(os_net_socket, wait_times_out_on_a_quiet_socket_and_wakes_on_data),
    lh_test_entry_of(os_net_socket, a_listener_is_readable_when_a_connection_waits),
    lh_test_entry_of(os_net_socket, a_connected_socket_is_writable_and_takes_no_delay),
    lh_test_entry_of(os_net_socket, get_poll_watches_the_socket_for_the_events),
    lh_test_entry_of(os_net_socket, an_empty_poll_entry_is_skipped),
    lh_test_entry_of(os_net_socket, send_file_sends_from_the_offset_and_advances_it),
};

const lh_test_list_t lh_os_net_socket_tests = lh_test_list_initializer(entries);
