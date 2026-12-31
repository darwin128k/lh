# Parent scope still has the core project name (e.g. lh); this file's project() overwrites PROJECT_NAME.
set(LH_CORE_TARGET ${PROJECT_NAME})
project(${LH_CORE_TARGET}_test)

# Paths for bundled test dependencies and test sources.
set(LH_TEST_LIB_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lib")
set(LH_TEST_SRC_PATH "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(LH_TEST_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/include")

# Test builds require the dependency already pinned by LH's submodule.
if (NOT EXISTS "${LH_TEST_LIB_PATH}/googletest/CMakeLists.txt")
    message(FATAL_ERROR
            "GoogleTest is required with LH_BUILD_TESTS=ON. "
            "Run git submodule update --init --recursive test/lib/googletest in the LH tree.")
endif ()

# Keep GoogleTest CRT consistent with this project on MSVC (/MD vs /MT).
if (MSVC)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
endif ()

# Add GoogleTest from the local submodule.
add_subdirectory(${LH_TEST_LIB_PATH}/googletest)

# One executable per core, not one for everything.
#
# The list used to be a single block naming every test file the library has, and
# that is how test/src/lh/core/math/rescale.cpp came to be in the tree with two tests
# in it and in no build at all: a file nobody ran, and nothing said so. The cores
# below are named the way the library is cut, and the guard at the end of this
# file turns "a test file nobody runs" from a silent hole into a configure error.
set(LH_TEST_RUNNER ${LH_TEST_SRC_PATH}/main.cpp)

# Test files that this configuration does not build, because the option that
# carries them is off. The guard below allows exactly these and nothing else.
set(LH_TEST_OPTION_OFF_SOURCES)

# The core library is built with IPO (LH_IPO_SUPPORTED, root CMakeLists.txt): its
# archive holds IR, so every test executable must be linked with IPO as well.
set(LH_TEST_IPO FALSE)
if (LH_IPO_SUPPORTED)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT LH_TEST_IPO_SUPPORTED LANGUAGES CXX)
    set(LH_TEST_IPO ${LH_TEST_IPO_SUPPORTED})
endif ()

# lh_add_test_core(<name> [LIBRARY <target>] <sources...>): one executable, linked like the one it
# replaces, and registered with CTest under the bare core name. It also records
# what it was given, which is what the guard at the end of this file reads.
function(lh_add_test_core name)
    cmake_parse_arguments(LH_TEST "" "LIBRARY" "" ${ARGN})
    if (LH_TEST_LIBRARY)
        set(LH_TEST_LIBRARY_TARGET ${LH_TEST_LIBRARY})
    else ()
        set(LH_TEST_LIBRARY_TARGET ${LH_CORE_TARGET})
    endif ()
    add_executable(${name} ${LH_TEST_RUNNER} ${LH_TEST_UNPARSED_ARGUMENTS})
    target_compile_features(${name} PRIVATE cxx_std_17)
    if (LH_TEST_IPO)
        set_property(TARGET ${name} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    endif ()
    target_include_directories(${name} PRIVATE "${LH_TEST_INCLUDE_PATH}")
    target_link_libraries(${name} PRIVATE ${LH_TEST_LIBRARY_TARGET} gtest)
    if (LH_LIBRARY_OPTION_OS AND LH_TEST_LIBRARY_TARGET STREQUAL LH_CORE_TARGET)
        target_compile_definitions(${name} PRIVATE LH_TEST_HAS_OS=1)
    endif ()
    # The bare target name (not $<TARGET_FILE:...>): CMake then runs the test through
    # CMAKE_CROSSCOMPILING_EMULATOR when there is one (cmake/toolchain/m68k-linux.cmake).
    add_test(NAME ${name} COMMAND ${name})
    set(LH_TEST_LISTED_SOURCES ${LH_TEST_LISTED_SOURCES} ${LH_TEST_UNPARSED_ARGUMENTS} PARENT_SCOPE)
endfunction()

# The path decides the core: a file under util/str belongs to util even though it
# is about strings, and one under wchar belongs to str. Anything else makes the
# guard at the end unhappy, which is the point of the guard.
#
# LIBRARY <part> links a core against that part and what it stands on: a part that came
# to need something above itself fails here, at the link.
set(LH_TEST_LISTED_SOURCES)

lh_add_test_core(lh_test_http_parser LIBRARY lh_net ${LH_TEST_SRC_PATH}/lh/core/http/parser.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/header/name.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/format.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/framing.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/expect.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/body/reader.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/content/encoding.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/chunked.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/chunked/decoder.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/cursor.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/method.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/status.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/request.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/target.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/char.cpp ${LH_TEST_SRC_PATH}/lh/core/http/version.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/forwarded.cpp
        ${LH_TEST_SRC_PATH}/lh/core/http/limit.cpp)

# The event bus modules talk through: registry, subscribers, deferred removal.
if (LH_LIBRARY_OPTION_OS)
    lh_add_test_core(lh_test_events ${LH_TEST_SRC_PATH}/lh/os/module/event/bus.cpp
                     ${LH_TEST_SRC_PATH}/lh/os/module/hook.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/module/event/bus.cpp
         ${LH_TEST_SRC_PATH}/lh/os/module/hook.cpp)
endif ()

# rail: tasks, the queue that carries them between threads, the owner's
# mailbox, the executor interface, the inline executor, the thread context, the
# base a platform gives rail and its slot, and (on the OS base) the thread
# executor and the loop.
set(LH_TEST_RAIL_SOURCES
        ${LH_TEST_SRC_PATH}/lh/rail/bare.cpp
        ${LH_TEST_SRC_PATH}/lh/rail/base.cpp
        ${LH_TEST_SRC_PATH}/lh/rail/runtime/base.cpp
        ${LH_TEST_SRC_PATH}/lh/rail/task.cpp
        ${LH_TEST_SRC_PATH}/lh/rail/queue.cpp
        ${LH_TEST_SRC_PATH}/lh/rail/mailbox.cpp
        ${LH_TEST_SRC_PATH}/lh/rail/executor.cpp
        ${LH_TEST_SRC_PATH}/lh/rail/inline.cpp
        ${LH_TEST_SRC_PATH}/lh/rail/context.cpp)
if (LH_LIBRARY_OPTION_OS)
    list(APPEND LH_TEST_RAIL_SOURCES ${LH_TEST_SRC_PATH}/lh/rail/thread.cpp
            ${LH_TEST_SRC_PATH}/lh/rail/loop.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/rail/thread.cpp
            ${LH_TEST_SRC_PATH}/lh/rail/loop.cpp)
endif ()
lh_add_test_core(lh_test_rail ${LH_TEST_RAIL_SOURCES})

# Types, errors and the few pieces every core leans on.
lh_add_test_core(lh_test_console LIBRARY lh_core ${LH_TEST_SRC_PATH}/lh/core/console/console.cpp)

lh_add_test_core(lh_test_core
        ${LH_TEST_SRC_PATH}/lh/core/atomic/bool.cpp
        ${LH_TEST_SRC_PATH}/lh/core/atomic/ptr.cpp
        ${LH_TEST_SRC_PATH}/lh/core/atomic/uint.cpp
        ${LH_TEST_SRC_PATH}/lh/core/spsc.cpp
        ${LH_TEST_SRC_PATH}/lh/core/array.cpp
        ${LH_TEST_SRC_PATH}/lh/core/error.cpp
        ${LH_TEST_SRC_PATH}/lh/core/exception.cpp
        ${LH_TEST_SRC_PATH}/lh/core/exception/origin.cpp
        ${LH_TEST_SRC_PATH}/lh/core/foreach.cpp
        ${LH_TEST_SRC_PATH}/lh/core/list.cpp
        ${LH_TEST_SRC_PATH}/lh/core/lanes.cpp
        ${LH_TEST_SRC_PATH}/lh/core/logger.cpp
        ${LH_TEST_SRC_PATH}/lh/core/value.cpp
        ${LH_TEST_SRC_PATH}/lh/core/real.cpp
        ${LH_TEST_SRC_PATH}/lh/core/pair.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/js/name.cpp
        ${LH_TEST_SRC_PATH}/lh/core/ini/entry.cpp
        ${LH_TEST_SRC_PATH}/lh/core/ini/parser.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/json/escape.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/json/node.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/json/minify.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/json/reader.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/json/writer.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/ws.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/xml/attr.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/xml/char.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/xml/comment.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/xml/entity.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/xml/escape.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/xml/name.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/xml/node/entity.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/xml/node.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/xml/reader.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/xml/writer.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/html/rawtext.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/html/reader.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/html/void.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/js/op.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/js/node.cpp
        ${LH_TEST_SRC_PATH}/lh/core/web/js/writer.cpp
        ${LH_TEST_SRC_PATH}/lh/core/sql/address.cpp
        ${LH_TEST_SRC_PATH}/lh/core/sql/db.cpp
        ${LH_TEST_SRC_PATH}/lh/core/sql/mysql/query.cpp
        ${LH_TEST_SRC_PATH}/lh/core/version.cpp
        ${LH_TEST_SRC_PATH}/lh/core/werror.cpp
)

lh_add_test_core(lh_test_runtime LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/runtime/allocator.cpp
        ${LH_TEST_SRC_PATH}/lh/core/runtime/critical.cpp
        ${LH_TEST_SRC_PATH}/lh/core/critical.cpp
        ${LH_TEST_SRC_PATH}/lh/core/runtime/check.cpp
        ${LH_TEST_SRC_PATH}/lh/core/runtime/check/handler.cpp
        ${LH_TEST_SRC_PATH}/lh/core/runtime/error.cpp
        ${LH_TEST_SRC_PATH}/lh/core/runtime/terminate.cpp
        ${LH_TEST_SRC_PATH}/lh/core/runtime/terminate/handler.cpp
        ${LH_TEST_SRC_PATH}/lh/core/runtime/logger.cpp
        ${LH_TEST_SRC_PATH}/lh/core/runtime/reader.cpp
        ${LH_TEST_SRC_PATH}/lh/core/runtime/writer.cpp
)

lh_add_test_core(lh_test_bit LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/bit/bswap.cpp
        ${LH_TEST_SRC_PATH}/lh/core/bit/endian.cpp
        ${LH_TEST_SRC_PATH}/lh/core/bit/half.cpp
        ${LH_TEST_SRC_PATH}/lh/core/bit/lanes.cpp
        ${LH_TEST_SRC_PATH}/lh/core/bit/packed.cpp
        ${LH_TEST_SRC_PATH}/lh/core/bit/reverse.cpp
        ${LH_TEST_SRC_PATH}/lh/core/bit/rotate.cpp
        ${LH_TEST_SRC_PATH}/lh/core/bit/scan.cpp
)

lh_add_test_core(lh_test_char LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/char/digit.cpp
        ${LH_TEST_SRC_PATH}/lh/core/char/dot.cpp
        ${LH_TEST_SRC_PATH}/lh/core/char/word.cpp
        ${LH_TEST_SRC_PATH}/lh/core/char/ascii.cpp
        ${LH_TEST_SRC_PATH}/lh/core/char/letter.cpp
        ${LH_TEST_SRC_PATH}/lh/core/char/slash.cpp
        ${LH_TEST_SRC_PATH}/lh/core/char/xdigit.cpp
)

lh_add_test_core(lh_test_cpu LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/cpu/cache.cpp
        ${LH_TEST_SRC_PATH}/lh/core/cpu/id.cpp
        ${LH_TEST_SRC_PATH}/lh/core/cpu/simd.cpp
        ${LH_TEST_SRC_PATH}/lh/core/cpu/vendor.cpp
)

lh_add_test_core(lh_test_crypto LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/crypto/curve25519/field.cpp
        ${LH_TEST_SRC_PATH}/lh/core/crypto/ed25519.cpp
        ${LH_TEST_SRC_PATH}/lh/core/crypto/ed25519/point.cpp
        ${LH_TEST_SRC_PATH}/lh/core/crypto/ed25519/scalar.cpp
        ${LH_TEST_SRC_PATH}/lh/core/crypto/is_equal.cpp
        ${LH_TEST_SRC_PATH}/lh/core/crypto/rijndael.cpp
        ${LH_TEST_SRC_PATH}/lh/core/crypto/sha.cpp
)

lh_add_test_core(lh_test_hash LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/hash/fnv.cpp
        ${LH_TEST_SRC_PATH}/lh/core/hash/crc.cpp
        ${LH_TEST_SRC_PATH}/lh/core/hash/adler.cpp
)

# The deflate / gzip codec exists only with LH_LIBRARY_OPTION_COMPRESS.
set(LH_TEST_COMPRESS_SOURCES
        ${LH_TEST_SRC_PATH}/lh/core/compress/deflate.cpp
        ${LH_TEST_SRC_PATH}/lh/core/compress/deflate/encoder.cpp
        ${LH_TEST_SRC_PATH}/lh/core/compress/deflate/matcher.cpp
        ${LH_TEST_SRC_PATH}/lh/core/compress/deflate/tokens.cpp
        ${LH_TEST_SRC_PATH}/lh/core/compress/gzip.cpp
        ${LH_TEST_SRC_PATH}/lh/core/compress/brotli.cpp
)
if (LH_LIBRARY_OPTION_COMPRESS)
    lh_add_test_core(lh_test_compress LIBRARY lh_core ${LH_TEST_COMPRESS_SOURCES})
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_COMPRESS_SOURCES})
endif ()

lh_add_test_core(lh_test_fs
        ${LH_TEST_SRC_PATH}/lh/core/fs/path.cpp
        ${LH_TEST_SRC_PATH}/lh/core/fs/path/style.cpp
)

lh_add_test_core(lh_test_io LIBRARY lh_net
        ${LH_TEST_SRC_PATH}/lh/core/io/dgram.cpp
        ${LH_TEST_SRC_PATH}/lh/core/io/reader.cpp
        ${LH_TEST_SRC_PATH}/lh/core/io/stream.cpp
        ${LH_TEST_SRC_PATH}/lh/core/io/writer.cpp
)

set(LH_TEST_MATH_FLOAT_SOURCES
        ${LH_TEST_SRC_PATH}/lh/core/math/float/bits.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/float/exp.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/float/expm1.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/float/log.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/float/pow.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/float/sqrt.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/float/sin_cos.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/float/round.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/float/finite.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/float/tan.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/float/tanh.cpp
)
set(LH_TEST_MATH_FPU_SOURCES
        ${LH_TEST_SRC_PATH}/lh/core/math/fpoint.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/fsize.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/frect.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/vec2.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/vec3.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/vec4.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/quat.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/mat4.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/convert.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/slice.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/view.cpp
)
set(LH_TEST_MATH_SOURCES
        ${LH_TEST_SRC_PATH}/lh/core/math.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/point.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/size.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/rect.cpp
        ${LH_TEST_SRC_PATH}/lh/core/math/pow2.cpp
)
list(APPEND LH_TEST_MATH_SOURCES ${LH_TEST_MATH_FLOAT_SOURCES} ${LH_TEST_MATH_FPU_SOURCES})
lh_add_test_core(lh_test_math LIBRARY lh_core ${LH_TEST_MATH_SOURCES})

# MSVC x86 reports C1001 in overlapping_backward_copy while generating this
# test under /LTCG for XP (seen on 14.44.35207 and 14.51.36231). Not tied to
# one version: the next toolset on the runners would bring the error back.
# Keep all tests and library LTO, but compile this test translation unit
# without /GL to avoid that codegen path.
if (MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4
        AND LH_OS_WINDOWS_VERSION STREQUAL "0x0501" AND LH_TEST_IPO)
    set_source_files_properties(${LH_TEST_SRC_PATH}/lh/core/memory/std.cpp
            PROPERTIES COMPILE_OPTIONS "/GL-")
endif ()

# The arena is also tested under a display list, so this one stands on lh_draw.
lh_add_test_core(lh_test_memory LIBRARY lh_draw
        ${LH_TEST_SRC_PATH}/lh/core/memory/allocator.cpp
        ${LH_TEST_SRC_PATH}/lh/core/memory/arena.cpp
        ${LH_TEST_SRC_PATH}/lh/core/memory/bounds.cpp
        ${LH_TEST_SRC_PATH}/lh/core/memory/bounds/allocated.cpp
        ${LH_TEST_SRC_PATH}/lh/core/memory/heap.cpp
        ${LH_TEST_SRC_PATH}/lh/core/memory/memory.cpp
        ${LH_TEST_SRC_PATH}/lh/core/memory/scan_page.cpp
        ${LH_TEST_SRC_PATH}/lh/core/memory/sized/allocator.cpp
        ${LH_TEST_SRC_PATH}/lh/core/memory/std.cpp
        ${LH_TEST_SRC_PATH}/lh/core/memory/tree.cpp
        ${LH_TEST_SRC_PATH}/lh/core/memory/typed.cpp
        ${LH_TEST_SRC_PATH}/lh/core/memory/view.cpp
)

lh_add_test_core(lh_test_net LIBRARY lh_net
        ${LH_TEST_SRC_PATH}/lh/core/net/ip.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/modbus.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/modbus/bus.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/modbus/health.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/modbus/image.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/modbus/batch.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/modbus/job.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/modbus/job/queue.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/modbus/link.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/modbus/schedule.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/modbus/server.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/port.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/authority.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/cidr.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/socket/addr.cpp
        ${LH_TEST_SRC_PATH}/lh/core/net/socket/addr/ip4.cpp
)

lh_add_test_core(lh_test_numeric LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/numeric/big.cpp
        ${LH_TEST_SRC_PATH}/lh/core/numeric/float.cpp
        ${LH_TEST_SRC_PATH}/lh/core/numeric/mul.cpp
        ${LH_TEST_SRC_PATH}/lh/core/numeric/parse/bytes.cpp
)

set(LH_TEST_OS_SOURCES
        ${LH_TEST_SRC_PATH}/lh/os.cpp
        ${LH_TEST_SRC_PATH}/lh/os/fs/dir.cpp
        ${LH_TEST_SRC_PATH}/lh/os/fs/file.cpp
        ${LH_TEST_SRC_PATH}/lh/os/fs/path.cpp
        ${LH_TEST_SRC_PATH}/lh/os/input.cpp
        ${LH_TEST_SRC_PATH}/lh/os/memory.cpp
        ${LH_TEST_SRC_PATH}/lh/os/net/interface.cpp
        ${LH_TEST_SRC_PATH}/lh/os/net/modbus_emu.cpp
        ${LH_TEST_SRC_PATH}/lh/os/net/modbus_tcp.cpp
        ${LH_TEST_SRC_PATH}/lh/os/net/socket.cpp
        ${LH_TEST_SRC_PATH}/lh/os/audio.cpp
        ${LH_TEST_SRC_PATH}/lh/os/serial.cpp
        ${LH_TEST_SRC_PATH}/lh/os/shared.cpp
        ${LH_TEST_SRC_PATH}/lh/os/tick.cpp
        ${LH_TEST_SRC_PATH}/lh/os/timestamp.cpp
        ${LH_TEST_SRC_PATH}/lh/os/debug.cpp
        ${LH_TEST_SRC_PATH}/lh/os/thread/group.cpp
        ${LH_TEST_SRC_PATH}/lh/os/logger/queue.cpp
        ${LH_TEST_SRC_PATH}/lh/os/logger/daily.cpp
        ${LH_TEST_SRC_PATH}/lh/os/logger/capture.cpp
        ${LH_TEST_SRC_PATH}/lh/os/loader/image.cpp
        ${LH_TEST_SRC_PATH}/lh/os/loader/scan.cpp
        ${LH_TEST_SRC_PATH}/lh/os/loader/list.cpp
        ${LH_TEST_SRC_PATH}/lh/os/system/name.cpp
        ${LH_TEST_SRC_PATH}/lh/os/fs/stat.cpp
        ${LH_TEST_SRC_PATH}/lh/os/sql/mysql.cpp
        ${LH_TEST_SRC_PATH}/lh/os/window.cpp
        ${LH_TEST_SRC_PATH}/lh/os/window/backend.cpp
        ${LH_TEST_SRC_PATH}/lh/os/window/present.cpp
        ${LH_TEST_SRC_PATH}/lh/os/app.cpp
        ${LH_TEST_SRC_PATH}/lh/os/app/backend.cpp
        ${LH_TEST_SRC_PATH}/lh/os/clipboard.cpp
        ${LH_TEST_SRC_PATH}/lh/os/dialog.cpp
        ${LH_TEST_SRC_PATH}/lh/os/font.cpp
        ${LH_TEST_SRC_PATH}/lh/os/fs.cpp
        ${LH_TEST_SRC_PATH}/lh/os/menu.cpp
        ${LH_TEST_SRC_PATH}/lh/os/system/posix/input.cpp
        ${LH_TEST_SRC_PATH}/lh/os/system/posix/key.cpp
        ${LH_TEST_SRC_PATH}/lh/os/system/posix/shape.cpp
        ${LH_TEST_SRC_PATH}/lh/os/system/unix/input.cpp
        ${LH_TEST_SRC_PATH}/lh/os/system/win/input.cpp
        ${LH_TEST_SRC_PATH}/lh/os/system/win/layer.cpp
)
# The web host's tests (LH_LIBRARY_OPTION_WEB, over the OS's sockets).
set(LH_TEST_WEB_OS_SOURCES
        ${LH_TEST_SRC_PATH}/lh/os/web/app.cpp
        ${LH_TEST_SRC_PATH}/lh/os/web/app/route.cpp
        ${LH_TEST_SRC_PATH}/lh/os/web/host.cpp
        ${LH_TEST_SRC_PATH}/lh/os/web/host/serve.cpp
)
if (LH_LIBRARY_OPTION_WEB)
    list(APPEND LH_TEST_OS_SOURCES ${LH_TEST_WEB_OS_SOURCES})
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_WEB_OS_SOURCES})
endif ()
set(LH_TEST_OS_PRIMITIVE_SOURCES
        ${LH_TEST_SRC_PATH}/lh/os/concurrency.cpp
        ${LH_TEST_SRC_PATH}/lh/os/rail/base.cpp
        ${LH_TEST_SRC_PATH}/lh/os/net/nonblocking.cpp
        ${LH_TEST_SRC_PATH}/lh/os/poll_file.cpp
)
if (LH_LIBRARY_OPTION_OS)
    list(APPEND LH_TEST_OS_SOURCES ${LH_TEST_OS_PRIMITIVE_SOURCES})
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_OS_PRIMITIVE_SOURCES})
endif ()
if (NOT LH_LIBRARY_OPTION_OS)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/fs/path.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/fs/path.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/fs/file.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/fs/file.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/fs/dir.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/fs/dir.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/fs/stat.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/fs/stat.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/loader/scan.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/loader/scan.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/loader/image.cpp
         ${LH_TEST_SRC_PATH}/lh/os/loader/list.cpp
         ${LH_TEST_SRC_PATH}/lh/os/system/name.cpp
         ${LH_TEST_SRC_PATH}/lh/os.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/loader/image.cpp
         ${LH_TEST_SRC_PATH}/lh/os/loader/list.cpp
         ${LH_TEST_SRC_PATH}/lh/os/system/name.cpp
         ${LH_TEST_SRC_PATH}/lh/os.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/memory.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/memory.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/net/interface.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/net/interface.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/input.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/input.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/tick.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/tick.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/net/modbus_emu.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/net/modbus_emu.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/net/modbus_tcp.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/net/modbus_tcp.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/net/socket.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/net/socket.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/audio.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/audio.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/serial.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/serial.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/shared.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/shared.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/sql/mysql.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/sql/mysql.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/timestamp.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/timestamp.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/debug.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/debug.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/thread/group.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/thread/group.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/logger/queue.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/logger/queue.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/logger/daily.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/logger/daily.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/logger/capture.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/logger/capture.cpp)
endif ()
# lh/os/input.c is built where a kernel is: on Windows only with the window backend.
if (WIN32 AND LH_LIBRARY_OPTION_OS AND NOT LH_LIBRARY_OPTION_OS_WINDOW)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/input.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/input.cpp)
endif ()
if (WIN32 OR NOT LH_LIBRARY_OPTION_OS)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/unix/input.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/unix/input.cpp)
endif ()
# These tests exercise X11, not the native AppKit or Win32 backend.
if (WIN32 OR APPLE OR NOT (LH_LIBRARY_OPTION_OS AND LH_LIBRARY_OPTION_OS_WINDOW))
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/posix/key.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/posix/key.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/posix/input.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/posix/input.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/posix/shape.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/posix/shape.cpp)
endif ()
if (NOT (WIN32 AND LH_LIBRARY_OPTION_OS AND LH_LIBRARY_OPTION_OS_WINDOW))
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/win/input.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/win/input.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/win/layer.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES ${LH_TEST_SRC_PATH}/lh/os/system/win/layer.cpp)
endif ()
if (LH_TEST_OS_SOURCES)
    # os is being rebuilt from scratch, one piece at a time.
    lh_add_test_core(lh_test_os ${LH_TEST_OS_SOURCES})
    target_include_directories(lh_test_os PRIVATE "${LH_LIB_SRC_PATH}/..")
    set_tests_properties(lh_test_os PROPERTIES TIMEOUT 120)
endif ()

set(LH_TEST_STR_SOURCES
        ${LH_TEST_SRC_PATH}/lh/core/str.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/format/bytes.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/format/base64.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/format/hex.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/template.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/wrap.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/template/registry.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/format/sint.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/format/sllong.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/format/text.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/format/uint.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/format/ullong.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/list.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/list/span.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/parse/hex.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/parse/radix.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/parse/text.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/parse/uint.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/parse/ullong.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/parse/sllong.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/scanf/next.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/scanf/spec.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/split/next.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/split/line.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/split/once.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/utf8.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/line/reader.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/view.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/cursor.cpp
        ${LH_TEST_SRC_PATH}/lh/core/wchar/case/map.cpp
        ${LH_TEST_SRC_PATH}/lh/core/wstr.cpp
        ${LH_TEST_SRC_PATH}/lh/core/wstr/list.cpp
        ${LH_TEST_SRC_PATH}/lh/core/wstr/view.cpp
        ${LH_TEST_SRC_PATH}/lh/core/str/format/float.cpp
)
lh_add_test_core(lh_test_str LIBRARY lh_core ${LH_TEST_STR_SOURCES})

lh_add_test_core(lh_test_time LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/date.cpp
        ${LH_TEST_SRC_PATH}/lh/core/datetime.cpp
        ${LH_TEST_SRC_PATH}/lh/core/time.cpp
        ${LH_TEST_SRC_PATH}/lh/core/time/hour.cpp
        ${LH_TEST_SRC_PATH}/lh/core/time/minute.cpp
        ${LH_TEST_SRC_PATH}/lh/core/time/second.cpp
        ${LH_TEST_SRC_PATH}/lh/core/timestamp.cpp
)

# lh/os/input: the event, the queue, the recognizer and the wheel step's conversion
# need no OS, so they are tested in every build.
lh_add_test_core(lh_test_os_input LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/input/contacts.cpp
        ${LH_TEST_SRC_PATH}/lh/core/input/sample.cpp
        ${LH_TEST_SRC_PATH}/lh/core/input/touch.cpp
        ${LH_TEST_SRC_PATH}/lh/core/input/pad.cpp
        ${LH_TEST_SRC_PATH}/lh/core/input/keys.cpp
        ${LH_TEST_SRC_PATH}/lh/core/input/event.cpp
        ${LH_TEST_SRC_PATH}/lh/core/input/queue.cpp
        ${LH_TEST_SRC_PATH}/lh/core/input/recognizer.cpp
        ${LH_TEST_SRC_PATH}/lh/core/input/wheel.cpp
)

# lh/core/draw: the display list format, the canvas that records it, the reader, the machine.
lh_add_test_core(lh_test_vm LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/vm/vm.cpp)

# PNG and the detection of a picture's format need the codec of lh/core/compress.
set(LH_TEST_DRAW_SOURCES
        ${LH_TEST_SRC_PATH}/lh/core/draw/scalar.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/point.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/rect.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/command.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/blit.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/chunk/header.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/canvas.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/state.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/reader.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/backend.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/machine.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/color.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/span.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/target.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/image_scale.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/target/backend.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/palette.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/converter.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/converter/backend.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/fill.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/fill/backend.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/bmp.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/jpeg.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/pieces.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/occlusion.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/damage.cpp
        ${LH_TEST_SRC_PATH}/lh/core/draw/raster.cpp
)
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_TEST_DRAW_SOURCES
            ${LH_TEST_SRC_PATH}/lh/core/draw/image_decode.cpp
            ${LH_TEST_SRC_PATH}/lh/core/draw/png.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES
            ${LH_TEST_SRC_PATH}/lh/core/draw/image_decode.cpp
            ${LH_TEST_SRC_PATH}/lh/core/draw/png.cpp)
endif ()
lh_add_test_core(lh_test_draw LIBRARY lh_draw ${LH_TEST_DRAW_SOURCES})

lh_add_test_core(lh_test_draw_blit LIBRARY lh_draw
        ${LH_TEST_SRC_PATH}/lh/core/draw/blit.cpp)

lh_add_test_core(lh_test_draw_blit_mask LIBRARY lh_draw
        ${LH_TEST_SRC_PATH}/lh/core/draw/blit_mask.cpp)

lh_add_test_core(lh_test_draw_fill_round LIBRARY lh_draw
        ${LH_TEST_SRC_PATH}/lh/core/draw/fill_round.cpp)

lh_add_test_core(lh_test_draw_border LIBRARY lh_draw
        ${LH_TEST_SRC_PATH}/lh/core/draw/border.cpp)

lh_add_test_core(lh_test_font LIBRARY lh_draw
        ${LH_TEST_SRC_PATH}/lh/core/font.cpp)

lh_add_test_core(lh_test_font_ttf LIBRARY lh_draw
        ${LH_TEST_SRC_PATH}/lh/core/font/ttf.cpp)

# lh/ui: the first host slice harness. It is not an engine and adds no core API:
# one screen from rects, alpha, clip and translate, played by the core machine
# into a memory target. Its job is to prove the core can compose a screen and
# replay it deterministically before components/layout/font work starts.
lh_add_test_core(lh_test_ui_slice LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/slice.cpp
)

lh_add_test_core(lh_test_ui_button LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/button.cpp
)

lh_add_test_core(lh_test_ui_checkbox LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/checkbox.cpp
)

lh_add_test_core(lh_test_ui_dropdown LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/dropdown.cpp
)

lh_add_test_core(lh_test_ui_frame LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/frame.cpp
)

lh_add_test_core(lh_test_ui_grid LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/grid.cpp
)

lh_add_test_core(lh_test_ui_label LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/label.cpp
)

lh_add_test_core(lh_test_ui_layout LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/layout.cpp
)

lh_add_test_core(lh_test_ui_list LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/list.cpp
)

lh_add_test_core(lh_test_ui_panel LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/panel.cpp
)

lh_add_test_core(lh_test_ui_progress LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/progress.cpp
)

lh_add_test_core(lh_test_ui_radio LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/radio.cpp
)

lh_add_test_core(lh_test_ui_scene LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/scene.cpp
)

lh_add_test_core(lh_test_ui_scroll LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/scroll.cpp
)

lh_add_test_core(lh_test_ui_slider LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/slider.cpp
)

lh_add_test_core(lh_test_ui_spinbox LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/spinbox.cpp
)

lh_add_test_core(lh_test_ui_tabs LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/tabs.cpp
)

lh_add_test_core(lh_test_ui_textarea LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/textarea.cpp
)

lh_add_test_core(lh_test_ui_textbox LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/textbox.cpp
)

lh_add_test_core(lh_test_ui_toggle LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/toggle.cpp
)

lh_add_test_core(lh_test_ui_widget LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/widget.cpp
)

lh_add_test_core(lh_test_ui_wrap LIBRARY lh_ui
        ${LH_TEST_SRC_PATH}/lh/ui/wrap.cpp
)

lh_add_test_core(lh_test_random LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/random.cpp
)

lh_add_test_core(lh_test_timer LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/timer.cpp
        ${LH_TEST_SRC_PATH}/lh/core/timer/tick.cpp
)

lh_add_test_core(lh_test_util LIBRARY lh_core
        ${LH_TEST_SRC_PATH}/lh/core/util/interval.cpp
        ${LH_TEST_SRC_PATH}/lh/core/util/memory.cpp
        ${LH_TEST_SRC_PATH}/lh/core/util/null.cpp
        ${LH_TEST_SRC_PATH}/lh/core/util/char/case/map.cpp
        ${LH_TEST_SRC_PATH}/lh/core/util/str/case/map.cpp
        ${LH_TEST_SRC_PATH}/lh/core/util/str/ptr.cpp
        ${LH_TEST_SRC_PATH}/lh/core/util/str/ptr/dot.cpp
        ${LH_TEST_SRC_PATH}/lh/core/util/swap.cpp
        ${LH_TEST_SRC_PATH}/lh/core/util/wstr/ptr.cpp
)

# The SQLite backend exists only with LH_LIBRARY_OPTION_SQL_SQLITE.
if (LH_LIBRARY_OPTION_SQL_SQLITE)
    lh_add_test_core(lh_test_sql ${LH_TEST_SRC_PATH}/lh/os/sql/sqlite.cpp
            ${LH_TEST_SRC_PATH}/lh/os/sql/worker.cpp
            ${LH_TEST_SRC_PATH}/lh/os/sql/keep.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_SRC_PATH}/lh/os/sql/sqlite.cpp
            ${LH_TEST_SRC_PATH}/lh/os/sql/worker.cpp
            ${LH_TEST_SRC_PATH}/lh/os/sql/keep.cpp)
endif ()

# The JavaScript engine of lh/core/web/js: the lexer needs no OS, but the option that
# carries it decides whether it is built here.
if (LH_LIBRARY_OPTION_JS)
    lh_add_test_core(lh_test_js LIBRARY lh_data
            ${LH_TEST_SRC_PATH}/lh/core/web/js/lexer.cpp
            ${LH_TEST_SRC_PATH}/lh/core/web/js/parser.cpp
            ${LH_TEST_SRC_PATH}/lh/core/web/js/value.cpp
            ${LH_TEST_SRC_PATH}/lh/core/web/js/vm.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES
            ${LH_TEST_SRC_PATH}/lh/core/web/js/lexer.cpp
            ${LH_TEST_SRC_PATH}/lh/core/web/js/parser.cpp
            ${LH_TEST_SRC_PATH}/lh/core/web/js/value.cpp
            ${LH_TEST_SRC_PATH}/lh/core/web/js/vm.cpp)
endif ()

# lh/core/csv: the pull parser, the records it yields and their fields.
lh_add_test_core(lh_test_csv LIBRARY lh_data
        ${LH_TEST_SRC_PATH}/lh/core/csv/error.cpp
        ${LH_TEST_SRC_PATH}/lh/core/csv/field.cpp
        ${LH_TEST_SRC_PATH}/lh/core/csv/reader.cpp
        ${LH_TEST_SRC_PATH}/lh/core/csv/record.cpp
        ${LH_TEST_SRC_PATH}/lh/core/csv/parser.cpp
)

lh_add_test_core(lh_test_md LIBRARY lh_data
        ${LH_TEST_SRC_PATH}/lh/core/md.cpp
)

# lh/core/xpt: a SAS XPORT v5 dataset read out of memory, and the IBM float in a cell.
lh_add_test_core(lh_test_xpt LIBRARY lh_data
        ${LH_TEST_SRC_PATH}/lh/core/xpt.cpp
        ${LH_TEST_SRC_PATH}/lh/core/xpt/ibm.cpp
        ${LH_TEST_SRC_PATH}/lh/core/xpt/text.cpp
        ${LH_TEST_SRC_PATH}/lh/core/xpt/header.cpp
        ${LH_TEST_SRC_PATH}/lh/core/xpt/namestr.cpp
        ${LH_TEST_SRC_PATH}/lh/core/xpt/variable.cpp
)

# lh/core/xlsx: the XML parts of an Excel workbook — shared strings, rows, cells.
lh_add_test_core(lh_test_xlsx LIBRARY lh_data
        ${LH_TEST_SRC_PATH}/lh/core/xlsx/node.cpp
        ${LH_TEST_SRC_PATH}/lh/core/xlsx/item.cpp
        ${LH_TEST_SRC_PATH}/lh/core/xlsx/ref.cpp
        ${LH_TEST_SRC_PATH}/lh/core/xlsx/cell.cpp
        ${LH_TEST_SRC_PATH}/lh/core/xlsx/strings.cpp
        ${LH_TEST_SRC_PATH}/lh/core/xlsx/row.cpp
        ${LH_TEST_SRC_PATH}/lh/core/xlsx/sheet.cpp
)

# lh/core/zip: the container and its records. Unpacking a member needs the deflate
# codec, so that one test comes with LH_LIBRARY_OPTION_COMPRESS.
set(LH_TEST_ZIP_SOURCES
        ${LH_TEST_SRC_PATH}/lh/core/zip.cpp
        ${LH_TEST_SRC_PATH}/lh/core/zip/central.cpp
        ${LH_TEST_SRC_PATH}/lh/core/zip/eocd.cpp
        ${LH_TEST_SRC_PATH}/lh/core/zip/descriptor.cpp
        ${LH_TEST_SRC_PATH}/lh/core/zip/entry.cpp
        ${LH_TEST_SRC_PATH}/lh/core/zip/extra.cpp
        ${LH_TEST_SRC_PATH}/lh/core/zip/local.cpp
)
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_TEST_ZIP_SOURCES
            ${LH_TEST_SRC_PATH}/lh/core/zip/inflate.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES
            ${LH_TEST_SRC_PATH}/lh/core/zip/inflate.cpp)
endif ()
lh_add_test_core(lh_test_zip LIBRARY lh_data ${LH_TEST_ZIP_SOURCES})

# Every test file belongs to a core, or the build says so.
#
# The check runs over the same lists the targets above were built from, so a file
# dropped from them — the way math/rescale.cpp was — cannot slip through again. A
# file whose option is off is the one allowed exception: it is not built here and
# is not run here, and it says so above.
file(GLOB_RECURSE LH_TEST_ALL_SOURCES CONFIGURE_DEPENDS "${LH_TEST_SRC_PATH}/lh/*.cpp")
set(LH_TEST_UNLISTED)
foreach (LH_TEST_SOURCE IN LISTS LH_TEST_ALL_SOURCES)
    if (NOT (LH_TEST_SOURCE IN_LIST LH_TEST_LISTED_SOURCES
                  OR LH_TEST_SOURCE IN_LIST LH_TEST_OPTION_OFF_SOURCES))
        list(APPEND LH_TEST_UNLISTED "${LH_TEST_SOURCE}")
    endif ()
endforeach ()
if (LH_TEST_UNLISTED)
    string(REPLACE ";" "\n  " LH_TEST_UNLISTED_TEXT "${LH_TEST_UNLISTED}")
    message(FATAL_ERROR
            "test files that no lh_test_* core builds — add them to a core above:\n  ${LH_TEST_UNLISTED_TEXT}")
endif ()
