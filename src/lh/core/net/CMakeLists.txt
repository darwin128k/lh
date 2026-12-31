# lh_net: addresses, Modbus, HTTP and datagrams as data, over lh_core. Nothing here
# opens a socket: that is lh_os.
set(LH_NET_SOURCES
        ${LH_LIB_SRC_PATH}/core/net/ip.c
        ${LH_LIB_SRC_PATH}/core/net/port.c
        ${LH_LIB_SRC_PATH}/core/net/authority.c
        ${LH_LIB_SRC_PATH}/core/net/cidr.c
        ${LH_LIB_SRC_PATH}/core/net/socket/addr/ip4.c
        ${LH_LIB_SRC_PATH}/core/net/socket/addr.c
        ${LH_LIB_SRC_PATH}/core/net/modbus.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/bus.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/health.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/image.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/batch.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/job.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/job/queue.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/schedule.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/link.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/link/counters.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/server.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/server/counters.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/read.c
        ${LH_LIB_SRC_PATH}/core/net/modbus/want.c

        ${LH_LIB_SRC_PATH}/core/io/dgram/reader.c
        ${LH_LIB_SRC_PATH}/core/io/dgram/writer.c
        ${LH_LIB_SRC_PATH}/core/io/dgram.c

        ${LH_LIB_SRC_PATH}/core/http/char.c
        ${LH_LIB_SRC_PATH}/core/http/header.c
        ${LH_LIB_SRC_PATH}/core/http/format.c
        ${LH_LIB_SRC_PATH}/core/http/framing.c
        ${LH_LIB_SRC_PATH}/core/http/expect.c
        ${LH_LIB_SRC_PATH}/core/http/chunked.c
        ${LH_LIB_SRC_PATH}/core/http/chunked/decoder.c
        ${LH_LIB_SRC_PATH}/core/http/body/reader.c
        ${LH_LIB_SRC_PATH}/core/http/content/encoding.c
        ${LH_LIB_SRC_PATH}/core/http/cursor.c
        ${LH_LIB_SRC_PATH}/core/http/method.c
        ${LH_LIB_SRC_PATH}/core/http/parser.c
        ${LH_LIB_SRC_PATH}/core/http/request.c
        ${LH_LIB_SRC_PATH}/core/http/target.c
        ${LH_LIB_SRC_PATH}/core/http/target/error.c
        ${LH_LIB_SRC_PATH}/core/http/response.c
        ${LH_LIB_SRC_PATH}/core/http/status.c
        ${LH_LIB_SRC_PATH}/core/http/version.c
        ${LH_LIB_SRC_PATH}/core/http/forwarded.c
        ${LH_LIB_SRC_PATH}/core/http/limit/bucket.c
        ${LH_LIB_SRC_PATH}/core/http/limit/peer.c
)

lh_add_library(lh_net ${LH_NET_SOURCES})
target_link_libraries(lh_net PUBLIC lh_core)
