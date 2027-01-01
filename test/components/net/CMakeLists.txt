# Tests of lh_net, linked against it and what it stands on (test/CMakeLists.txt).

lh_add_test_core(lh_test_http_parser src/lh/core/http/parser.c
        src/lh/core/http/header/name.c
        src/lh/core/http/format.c
        src/lh/core/http/framing.c
        src/lh/core/http/expect.c
        src/lh/core/http/body/reader.c
        src/lh/core/http/content/encoding.c
        src/lh/core/http/chunked.c
        src/lh/core/http/chunked/decoder.c
        src/lh/core/http/cursor.c
        src/lh/core/http/method.c
        src/lh/core/http/status.c
        src/lh/core/http/request.c
        src/lh/core/http/target.c
        src/lh/core/http/char.c src/lh/core/http/version.c
        src/lh/core/http/forwarded.c
        src/lh/core/http/limit.c)

lh_add_test_core(lh_test_net
        src/lh/core/io/dgram.c
        src/lh/core/net/ip.c
        src/lh/core/net/modbus.c
        src/lh/core/net/modbus/bus.c
        src/lh/core/net/modbus/health.c
        src/lh/core/net/modbus/image.c
        src/lh/core/net/modbus/batch.c
        src/lh/core/net/modbus/job.c
        src/lh/core/net/modbus/job/queue.c
        src/lh/core/net/modbus/link.c
        src/lh/core/net/modbus/schedule.c
        src/lh/core/net/modbus/server.c
        src/lh/core/net/port.c
        src/lh/core/net/authority.c
        src/lh/core/net/cidr.c
        src/lh/core/net/socket/addr.c
        src/lh/core/net/socket/addr/ip4.c
)

lh_check_test_sources()
