cmake_minimum_required(VERSION 3.13)
project(lh_net LANGUAGES C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/component.cmake")
lh_require(core)

# lh_net: addresses, Modbus, HTTP and datagrams as data, over lh_core. Nothing here
# opens a socket: that is lh_os.
set(LH_NET_SOURCES
        src/lh/core/net/ip.c
        src/lh/core/net/port.c
        src/lh/core/net/authority.c
        src/lh/core/net/cidr.c
        src/lh/core/net/socket/addr/ip4.c
        src/lh/core/net/socket/addr.c
        src/lh/core/net/modbus.c
        src/lh/core/net/modbus/bus.c
        src/lh/core/net/modbus/health.c
        src/lh/core/net/modbus/image.c
        src/lh/core/net/modbus/batch.c
        src/lh/core/net/modbus/job.c
        src/lh/core/net/modbus/job/queue.c
        src/lh/core/net/modbus/schedule.c
        src/lh/core/net/modbus/link.c
        src/lh/core/net/modbus/link/counters.c
        src/lh/core/net/modbus/server.c
        src/lh/core/net/modbus/server/counters.c
        src/lh/core/net/modbus/read.c
        src/lh/core/net/modbus/want.c

        src/lh/core/io/dgram/reader.c
        src/lh/core/io/dgram/writer.c
        src/lh/core/io/dgram.c

        src/lh/core/http/char.c
        src/lh/core/http/header.c
        src/lh/core/http/format.c
        src/lh/core/http/framing.c
        src/lh/core/http/expect.c
        src/lh/core/http/chunked.c
        src/lh/core/http/chunked/decoder.c
        src/lh/core/http/body/reader.c
        src/lh/core/http/content/encoding.c
        src/lh/core/http/cursor.c
        src/lh/core/http/method.c
        src/lh/core/http/parser.c
        src/lh/core/http/request.c
        src/lh/core/http/target.c
        src/lh/core/http/target/error.c
        src/lh/core/http/response.c
        src/lh/core/http/status.c
        src/lh/core/http/version.c
        src/lh/core/http/forwarded.c
        src/lh/core/http/limit/bucket.c
        src/lh/core/http/limit/peer.c
)

lh_add_library(lh_net ${LH_NET_SOURCES})
target_link_libraries(lh_net PUBLIC lh_core)

lh_component_tests(net)
