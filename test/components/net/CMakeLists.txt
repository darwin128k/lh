# Tests of lh_net, linked against it and what it stands on (test/CMakeLists.txt).

lh_add_test_core(lh_test_http_parser src/lh/core/http/parser.cpp
        src/lh/core/http/header/name.cpp
        src/lh/core/http/format.cpp
        src/lh/core/http/framing.cpp
        src/lh/core/http/expect.cpp
        src/lh/core/http/body/reader.cpp
        src/lh/core/http/content/encoding.cpp
        src/lh/core/http/chunked.cpp
        src/lh/core/http/chunked/decoder.cpp
        src/lh/core/http/cursor.cpp
        src/lh/core/http/method.cpp
        src/lh/core/http/status.cpp
        src/lh/core/http/request.cpp
        src/lh/core/http/target.cpp
        src/lh/core/http/char.cpp src/lh/core/http/version.cpp
        src/lh/core/http/forwarded.cpp
        src/lh/core/http/limit.cpp)

lh_add_test_core(lh_test_net
        src/lh/core/io/dgram.cpp
        src/lh/core/net/ip.cpp
        src/lh/core/net/modbus.cpp
        src/lh/core/net/modbus/bus.cpp
        src/lh/core/net/modbus/health.cpp
        src/lh/core/net/modbus/image.cpp
        src/lh/core/net/modbus/batch.cpp
        src/lh/core/net/modbus/job.cpp
        src/lh/core/net/modbus/job/queue.cpp
        src/lh/core/net/modbus/link.cpp
        src/lh/core/net/modbus/schedule.cpp
        src/lh/core/net/modbus/server.cpp
        src/lh/core/net/port.cpp
        src/lh/core/net/authority.cpp
        src/lh/core/net/cidr.cpp
        src/lh/core/net/socket/addr.cpp
        src/lh/core/net/socket/addr/ip4.cpp
)

lh_check_test_sources()
