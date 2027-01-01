/**
 * @file app.c
 * @brief The application's setters: each stores its one field and leaves the
 *        others alone, and init starts every field from nothing.
 */

#include <lh/config.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

#if LH_LIBRARY_OPTION_OS

#    include <lh/core/str/lit.h>
#    include <lh/os/web/app.h>
#    include <lh/core/http/parser.h>
#    include <lh/core/attribute/unused.h>

/* A handler called back: the test it checks for, and that it was called. */
struct call
{
    lh_test_t *test;
    lh_bool_t came;
};

lh_bool_t
handle(lh_ptr ctx, const lh_http_request_t *request, const lh_http_header_t *headers,
       const lh_str_view_t *body, lh_os_net_socket_t *client)
{
    LH_ATTRIBUTE_UNUSED(client);
    struct call *call = ctx;
    lh_test_t *test = call->test;

    call->came = lh_bool_true;
    const lh_str_view_t method = lh_str_view_initializer_lit("GET");
    const lh_str_view_t name = lh_str_view_initializer_lit("x-test");
    lh_test_check(test, lh_str_view_equals(lh_http_request_get_method(request), lh_addr_of(method),
                                           lh_bool_false));
    lh_test_check_ne(
        test,
        lh_http_header_find(headers, lh_http_request_get_header_count(request), lh_addr_of(name)),
        lh_null);
    lh_test_check_strings_eq(
        test, lh_test_string_from_bytes(lh_str_view_get_data(body), lh_str_view_get_size(body)),
        lh_test_string_from_bytes("a\0b", 3));
    return lh_bool_true;
}

lh_void
ui_web_app_handler_receives_parsed_request_and_headers(lh_test_t *test)
{
    const char text[] = "GET /state HTTP/1.1\r\nX-Test: yes\r\n\r\n";
    lh_http_parser_t parser;
    lh_http_parser_init(lh_addr_of(parser));
    const lh_str_view_t input = lh_str_view_initializer(text, sizeof(text) - 1);
    lh_http_request_t request;
    lh_http_header_t headers[2];
    lh_test_require_eq(
        test, lh_http_parser_request(lh_addr_of(parser), input, lh_addr_of(request), headers, 2),
        lh_http_parse_complete);
    lh_os_web_app_route_t route;
    lh_os_web_app_route_set_method(lh_addr_of(route), "GET");
    lh_os_web_app_route_set_method_len(lh_addr_of(route), 3);
    lh_os_web_app_route_set_path(lh_addr_of(route), "/state");
    lh_os_web_app_route_set_path_len(lh_addr_of(route), 6);
    lh_os_web_app_route_set_handler(lh_addr_of(route), handle);
    lh_os_web_app_t app;
    lh_os_web_app_init(lh_addr_of(app), lh_addr_of(route), 1);
    struct call call = {test, lh_bool_false};
    lh_os_web_app_set_ctx(lh_addr_of(app), lh_addr_of(call));
    const lh_str_view_t body = lh_str_view_initializer("a\0b", 3);
    lh_test_check(test,
                  lh_os_web_app_handle_request_is_handled(lh_addr_of(app), lh_addr_of(request),
                                                          headers, lh_addr_of(body), lh_null));
    lh_test_check(test, call.came);
}

lh_void
ui_web_app_init_starts_with_the_routes_and_nothing_else(lh_test_t *test)
{
    lh_os_web_app_route_t routes[2] = {0};
    lh_os_web_app_t app;

    lh_os_web_app_init(lh_addr_of(app), routes, 2u);

    lh_test_check_eq(test, lh_os_web_app_get_stream_routes(&app), lh_null);
    lh_test_check_eq(test, lh_os_web_app_get_nstream_routes(&app), 0u);
    lh_test_check_eq(test, lh_os_web_app_get_routes(&app), routes);
    lh_test_check_eq(test, lh_os_web_app_get_nroutes(&app), 2u);
    lh_test_check_eq(test, lh_os_web_app_get_ws_path(&app), lh_null);
    lh_test_check_eq(test, lh_os_web_app_get_ws_path_len(&app), 0u);
    lh_test_check(test, lh_os_web_app_get_frame_fn(&app) == lh_null);
    lh_test_check(test, lh_os_web_app_get_message_fn(&app) == lh_null);
    lh_test_check(test, lh_os_web_app_get_tick_fn(&app) == lh_null);
    lh_test_check_eq(test, lh_os_web_app_get_ctx(&app), lh_null);
    lh_test_check_eq(test, lh_os_web_app_get_generation(&app), 0u);
}

lh_void
ui_web_app_set_routes_and_set_nroutes_store_one_field_each(lh_test_t *test)
{
    lh_os_web_app_route_t first[2] = {0};
    lh_os_web_app_route_t second[1] = {0};
    lh_os_web_app_t app;

    lh_os_web_app_init(lh_addr_of(app), first, 2u);
    lh_os_web_app_set_routes(lh_addr_of(app), second);

    lh_test_check_eq(test, lh_os_web_app_get_routes(&app), second);
    lh_test_check_eq(test, lh_os_web_app_get_nroutes(&app), 2u);

    lh_os_web_app_set_nroutes(lh_addr_of(app), 1u);

    lh_test_check_eq(test, lh_os_web_app_get_routes(&app), second);
    lh_test_check_eq(test, lh_os_web_app_get_nroutes(&app), 1u);
}

lh_void
ui_web_app_set_ws_path_and_set_ws_path_len_store_one_field_each(lh_test_t *test)
{
    const lh_str_ptr path = "/ws";
    lh_os_web_app_t app;

    lh_os_web_app_init(lh_addr_of(app), lh_null, 0u);
    lh_os_web_app_set_ws_path(lh_addr_of(app), path);

    lh_test_check_eq(test, lh_os_web_app_get_ws_path(&app), path);
    lh_test_check_eq(test, lh_os_web_app_get_ws_path_len(&app), 0u);

    lh_os_web_app_set_ws_path_len(lh_addr_of(app), lh_str_lit_size("/ws"));

    lh_test_check_eq(test, lh_os_web_app_get_ws_path(&app), path);
    lh_test_check_eq(test, lh_os_web_app_get_ws_path_len(&app), 3u);
}

lh_void
ui_web_app_is_websocket_matches_the_parsed_target_path(lh_test_t *test)
{
    const lh_str_view_t path = lh_str_view_initializer_lit("/ws");
    const lh_str_view_t query = lh_str_view_initializer_lit("/ws?x=1");
    const lh_str_view_t longer = lh_str_view_initializer_lit("/wsx");

    lh_os_web_app_t app;
    lh_os_web_app_init(lh_addr_of(app), lh_null, 0u);
    lh_os_web_app_set_ws_path(lh_addr_of(app), "/ws");
    lh_http_request_t request;
    lh_http_request_set_target(lh_addr_of(request), path);
    lh_test_check(test, !lh_os_web_app_is_websocket(lh_addr_of(app), lh_addr_of(request)));
    lh_os_web_app_set_ws_path_len(lh_addr_of(app), lh_str_lit_size("/ws"));
    lh_test_check(test, lh_os_web_app_is_websocket(lh_addr_of(app), lh_addr_of(request)));
    lh_http_request_set_target(lh_addr_of(request), query);
    lh_test_check(test, lh_os_web_app_is_websocket(lh_addr_of(app), lh_addr_of(request)));
    lh_http_request_set_target(lh_addr_of(request), longer);
    lh_test_check(test, !lh_os_web_app_is_websocket(lh_addr_of(app), lh_addr_of(request)));
}

/* The frame slot of a test: it writes down the restart it was given. */
lh_void
app_remember_restart(lh_ptr ctx, lh_bool_t restart, const lh_str_ptr *bytes, lh_usize_t *len)
{
    LH_ATTRIBUTE_UNUSED(bytes);
    LH_ATTRIBUTE_UNUSED(len);
    *(int *)ctx = restart ? 1 : 0;
}

lh_void
ui_web_app_frame_hands_restart_to_the_slot(lh_test_t *test)
{
    lh_os_web_app_t app;
    int heard = -1;
    const lh_char_t *bytes = lh_null;
    lh_usize_t len = 7u;

    lh_os_web_app_init(lh_addr_of(app), lh_null, 0u);
    lh_os_web_app_frame(lh_addr_of(app), lh_bool_true, &bytes, &len);
    /* No slot: no frame. */
    lh_test_check_eq(test, len, 0u);
    lh_os_web_app_set_ctx(lh_addr_of(app), &heard);
    lh_os_web_app_set_frame_fn(lh_addr_of(app), app_remember_restart);
    lh_os_web_app_frame(lh_addr_of(app), lh_bool_true, &bytes, &len);
    lh_test_check_eq(test, heard, 1);
    lh_os_web_app_frame(lh_addr_of(app), lh_bool_false, &bytes, &len);
    lh_test_check_eq(test, heard, 0);
}

#endif /* LH_LIBRARY_OPTION_OS */

static const lh_test_entry_t entries[] = {
#if LH_LIBRARY_OPTION_OS
    lh_test_entry_of(ui_web_app, handler_receives_parsed_request_and_headers),
    lh_test_entry_of(ui_web_app, init_starts_with_the_routes_and_nothing_else),
    lh_test_entry_of(ui_web_app, set_routes_and_set_nroutes_store_one_field_each),
    lh_test_entry_of(ui_web_app, set_ws_path_and_set_ws_path_len_store_one_field_each),
    lh_test_entry_of(ui_web_app, is_websocket_matches_the_parsed_target_path),
    lh_test_entry_of(ui_web_app, frame_hands_restart_to_the_slot),
#endif /* LH_LIBRARY_OPTION_OS */
};

const lh_test_list_t lh_os_web_app_tests = lh_test_list_initializer(entries);
