#include <lh/test/os/net/head.h>

lh_test_string_t
lh_test_os_net_head_read(lh_os_net_socket_t *socket)
{
    static const lh_char_t end[] = "\r\n\r\n";
    lh_test_string_t head = lh_test_string_from(lh_null);
    lh_usize_t matched = 0U;
    lh_char_t byte;

    while (end[matched] != '\0' && lh_os_net_socket_recv(socket, &byte, 1U) == 1)
    {
        lh_test_string_append_char(&head, byte);
        /* A byte that does not go on with the end may begin it anew. */
        matched = byte == end[matched] ? matched + 1U : (byte == end[0] ? 1U : 0U);
    }
    return head;
}
