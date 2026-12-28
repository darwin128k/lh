cmake_minimum_required(VERSION 3.13)
project(lh
        DESCRIPTION "Light Helper — portable C utility library"
        LANGUAGES C
)

# Project helper modules: version parsing, generated config, and feature options.
include(cmake/version.cmake)
include(cmake/config.cmake)
include(cmake/library_options.cmake)
include(cmake/check_simd.cmake)

# Compile-only SIMD tier probes (see cmake/check_simd.cmake) — sets
# LH_SIMD_HAVE_SSE2 / _SSSE3 / _AVX2 / _AESNI, consumed by lh_generate_config() below.
lh_check_simd()

# ---------------------------------------------------------------------------

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Windows target floor: XP (5.1) by default. Handwritten Win32 decls in
# lh/os/system/win are the real fence; this stops SDK headers that still get
# pulled elsewhere from exposing Vista+ APIs by default. One value for C and
# C++ alike; scripts/build-windows-legacy.bat passes 0x0600 for Vista.
set(LH_OS_WINDOWS_VERSION "0x0501" CACHE STRING "WINVER / _WIN32_WINNT for Windows builds (0x0501 = XP, 0x0600 = Vista)")
set_property(CACHE LH_OS_WINDOWS_VERSION PROPERTY STRINGS 0x0501 0x0600)
# Four hex digits, 0x0501 (XP) or newer: a typo such as 0x500 or 600 would otherwise
# build quietly against the wrong API level.
if (NOT LH_OS_WINDOWS_VERSION MATCHES "^0x0(50[1-9A-Fa-f]|5[1-9A-Fa-f][0-9A-Fa-f]|[6-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f])$")
    message(FATAL_ERROR "LH_OS_WINDOWS_VERSION must be four hex digits, 0x0501 (XP) or newer (got '${LH_OS_WINDOWS_VERSION}')")
endif ()
if (WIN32)
    add_compile_definitions(WINVER=${LH_OS_WINDOWS_VERSION} _WIN32_WINNT=${LH_OS_WINDOWS_VERSION})
else ()
    # 64-bit off_t / ino_t on 32-bit Unix (a no-op on 64-bit). Without it readdir()
    # and stat() fail with EOVERFLOW on file systems that hand out 64-bit inode
    # numbers (XFS inode64, btrfs, NFS, WSL drvfs): lh_os_fs_dir_read() reports an
    # error and the directory looks empty. No public header uses off_t or struct
    # stat, so dependents need not match.
    add_compile_definitions(_FILE_OFFSET_BITS=64)
endif ()

# ---------------------------------------------------------------------------
# Build options
# ---------------------------------------------------------------------------
option(LH_BUILD_DOCS "Build documentation" ON)
option(LH_BUILD_TESTS "Build tests" ON)
option(LH_BUILD_BENCH "Build microbenchmarks (requires the bench/lib/benchmark submodule)" OFF)

# PIC/GOT: ON for desktop (static lib reusable from a shared object). OFF for
# freestanding / bare-metal — there is no dynamic loader to relocate .got, and
# an uncopied GOT leaves runtime globals (writer, terminate, …) as NULL.
option(LH_POSITION_INDEPENDENT_CODE
        "Build lh as position-independent (-fPIC). OFF for bare-metal / freestanding."
        ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ${LH_POSITION_INDEPENDENT_CODE})

# ---------------------------------------------------------------------------
# Release optimization options
# ---------------------------------------------------------------------------
option(LH_ENABLE_RELEASE_MAX_OPT
        "Apply aggressive optimizations for the lh library in Release only (LTO: LH_LIBRARY_OPTION_LTO)"
        ON)

# ---------------------------------------------------------------------------
# Version (read from VERSION file; substituted into include/lh/config.h via .in)
# ---------------------------------------------------------------------------
lh_read_version("${CMAKE_CURRENT_SOURCE_DIR}/VERSION"
        LH_VERSION_MAJOR LH_VERSION_MINOR LH_VERSION_PATCH)

# Generate `include/lh/config.h` from `include/lh/config.h.in`.
lh_generate_config()

# ---------------------------------------------------------------------------

if (LH_BUILD_DOCS)
    add_subdirectory(docs)
endif ()

# ---------------------------------------------------------------------------

# Library source and public include roots.
set(LH_LIB_SRC_PATH "${CMAKE_CURRENT_SOURCE_DIR}/src/${PROJECT_NAME}")
set(LH_LIB_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/include")

# Core library translation units.
set(LH_LIB_SOURCES
        ${LH_LIB_SRC_PATH}/core/runtime/allocator.c
        ${LH_LIB_SRC_PATH}/core/runtime/terminate.c
        ${LH_LIB_SRC_PATH}/core/runtime/logger.c
        ${LH_LIB_SRC_PATH}/core/runtime/writer.c
        ${LH_LIB_SRC_PATH}/core/runtime/reader.c
        ${LH_LIB_SRC_PATH}/core/runtime/stream.c
        ${LH_LIB_SRC_PATH}/core/runtime/check.c
        ${LH_LIB_SRC_PATH}/core/runtime/check/handler.c
        ${LH_LIB_SRC_PATH}/core/runtime/terminate/handler.c
        ${LH_LIB_SRC_PATH}/core/exception.c
        ${LH_LIB_SRC_PATH}/core/exception/origin.c

        ${LH_LIB_SRC_PATH}/core/numeric/fixed/types.c
        ${LH_LIB_SRC_PATH}/core/numeric/fixed/limits.c
        ${LH_LIB_SRC_PATH}/core/numeric/parse/bytes.c
        ${LH_LIB_SRC_PATH}/core/numeric/big.c
        ${LH_LIB_SRC_PATH}/core/numeric/mul.c

        ${LH_LIB_SRC_PATH}/core/cpu/cache.c
        ${LH_LIB_SRC_PATH}/core/cpu/id.c
        ${LH_LIB_SRC_PATH}/core/cpu/simd.c
        ${LH_LIB_SRC_PATH}/core/cpu/vendor.c

        ${LH_LIB_SRC_PATH}/core/memory/allocator.c
        ${LH_LIB_SRC_PATH}/core/memory/arena.c
        ${LH_LIB_SRC_PATH}/core/memory/heap.c
        ${LH_LIB_SRC_PATH}/core/memory/heap/block.c
        ${LH_LIB_SRC_PATH}/core/memory/heap/node.c
        ${LH_LIB_SRC_PATH}/core/memory/sized/allocator.c
        ${LH_LIB_SRC_PATH}/core/memory/tree.c
        ${LH_LIB_SRC_PATH}/core/memory/tree/header.c
        ${LH_LIB_SRC_PATH}/core/memory/bounds/allocated.c
        ${LH_LIB_SRC_PATH}/core/memory/bounds.c
        ${LH_LIB_SRC_PATH}/core/memory/typed.c
        ${LH_LIB_SRC_PATH}/core/memory/typed/allocated.c
        ${LH_LIB_SRC_PATH}/core/memory/view.c
        ${LH_LIB_SRC_PATH}/core/memory/std.c
        ${LH_LIB_SRC_PATH}/core/memory.c
        ${LH_LIB_SRC_PATH}/core/atomic/bool.c
        ${LH_LIB_SRC_PATH}/core/atomic/ptr.c
        ${LH_LIB_SRC_PATH}/core/atomic/uint.c
        ${LH_LIB_SRC_PATH}/core/critical.c
        ${LH_LIB_SRC_PATH}/core/runtime/critical.c
        ${LH_LIB_SRC_PATH}/core/spsc.c
        ${LH_LIB_SRC_PATH}/rail/task.c
        ${LH_LIB_SRC_PATH}/rail/queue.c
        ${LH_LIB_SRC_PATH}/rail/mailbox.c
        ${LH_LIB_SRC_PATH}/rail/executor.c
        ${LH_LIB_SRC_PATH}/rail/inline.c
        ${LH_LIB_SRC_PATH}/rail/context.c
        ${LH_LIB_SRC_PATH}/rail/base.c
        ${LH_LIB_SRC_PATH}/rail/runtime/base.c
        ${LH_LIB_SRC_PATH}/rail/loop.c
        ${LH_LIB_SRC_PATH}/rail/thread.c
        ${LH_LIB_SRC_PATH}/rail/bare.c
        ${LH_LIB_SRC_PATH}/core/array.c
        ${LH_LIB_SRC_PATH}/core/list.c
        ${LH_LIB_SRC_PATH}/core/lanes.c
        ${LH_LIB_SRC_PATH}/core/value.c
        ${LH_LIB_SRC_PATH}/core/real/bits.c
        ${LH_LIB_SRC_PATH}/core/real/cached.c
        ${LH_LIB_SRC_PATH}/core/real/decimal.c
        ${LH_LIB_SRC_PATH}/core/real/diy.c
        ${LH_LIB_SRC_PATH}/core/real/grisu.c
        ${LH_LIB_SRC_PATH}/core/real/lemire.c
        ${LH_LIB_SRC_PATH}/core/real/power5.c
        ${LH_LIB_SRC_PATH}/core/pair.c
        ${LH_LIB_SRC_PATH}/core/web/js/lexer/name.c
        ${LH_LIB_SRC_PATH}/core/ini/entry.c
        ${LH_LIB_SRC_PATH}/core/ini/error.c
        ${LH_LIB_SRC_PATH}/core/ini/parser.c

        # The data formats of lh/core: CSV text, a SAS XPORT dataset, the ZIP
        # container and the XML parts of an Excel workbook. Unpacking a ZIP member
        # (core/zip/inflate.c) needs the deflate codec and is built with it below.
        ${LH_LIB_SRC_PATH}/core/csv/error.c
        ${LH_LIB_SRC_PATH}/core/csv/field.c
        ${LH_LIB_SRC_PATH}/core/csv/reader.c
        ${LH_LIB_SRC_PATH}/core/csv/record.c
        ${LH_LIB_SRC_PATH}/core/csv/parser.c
        ${LH_LIB_SRC_PATH}/core/md/block.c
        ${LH_LIB_SRC_PATH}/core/md/inline.c

        ${LH_LIB_SRC_PATH}/core/xpt/ibm.c
        ${LH_LIB_SRC_PATH}/core/xpt/text.c
        ${LH_LIB_SRC_PATH}/core/xpt/header.c
        ${LH_LIB_SRC_PATH}/core/xpt/namestr.c
        ${LH_LIB_SRC_PATH}/core/xpt/variable.c
        ${LH_LIB_SRC_PATH}/core/xpt.c

        ${LH_LIB_SRC_PATH}/core/zip/eocd.c
        ${LH_LIB_SRC_PATH}/core/zip/entry.c
        ${LH_LIB_SRC_PATH}/core/zip/descriptor.c
        ${LH_LIB_SRC_PATH}/core/zip/extra.c
        ${LH_LIB_SRC_PATH}/core/zip/local.c
        ${LH_LIB_SRC_PATH}/core/zip/central.c
        ${LH_LIB_SRC_PATH}/core/zip.c

        ${LH_LIB_SRC_PATH}/core/xlsx/node.c
        ${LH_LIB_SRC_PATH}/core/xlsx/item.c
        ${LH_LIB_SRC_PATH}/core/xlsx/ref.c
        ${LH_LIB_SRC_PATH}/core/xlsx/cell.c
        ${LH_LIB_SRC_PATH}/core/xlsx/strings.c
        ${LH_LIB_SRC_PATH}/core/xlsx/row.c
        ${LH_LIB_SRC_PATH}/core/xlsx/sheet.c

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
        ${LH_LIB_SRC_PATH}/core/sql/address.c
        ${LH_LIB_SRC_PATH}/core/sql/db.c
        ${LH_LIB_SRC_PATH}/core/sql/driver.c
        ${LH_LIB_SRC_PATH}/core/sql/mysql/query.c
        ${LH_LIB_SRC_PATH}/core/sql/stmt.c
        ${LH_LIB_SRC_PATH}/core/web/json/error.c
        ${LH_LIB_SRC_PATH}/core/web/json/escape.c
        ${LH_LIB_SRC_PATH}/core/web/json/node.c
        ${LH_LIB_SRC_PATH}/core/web/json/minify.c
        ${LH_LIB_SRC_PATH}/core/web/json/reader.c
        ${LH_LIB_SRC_PATH}/core/web/json/writer.c
        ${LH_LIB_SRC_PATH}/core/web/ws.c
        ${LH_LIB_SRC_PATH}/core/web/xml/attr.c
        ${LH_LIB_SRC_PATH}/core/web/xml/char.c
        ${LH_LIB_SRC_PATH}/core/web/xml/comment.c
        ${LH_LIB_SRC_PATH}/core/web/xml/entity.c
        ${LH_LIB_SRC_PATH}/core/web/xml/error.c
        ${LH_LIB_SRC_PATH}/core/web/xml/escape.c
        ${LH_LIB_SRC_PATH}/core/web/xml/name.c
        ${LH_LIB_SRC_PATH}/core/web/xml/node/entity.c
        ${LH_LIB_SRC_PATH}/core/web/xml/node.c
        ${LH_LIB_SRC_PATH}/core/web/xml/reader.c
        ${LH_LIB_SRC_PATH}/core/web/xml/writer.c
        ${LH_LIB_SRC_PATH}/core/web/html/rawtext.c
        ${LH_LIB_SRC_PATH}/core/web/html/reader.c
        ${LH_LIB_SRC_PATH}/core/web/html/void.c
        ${LH_LIB_SRC_PATH}/core/web/js/op.c
        ${LH_LIB_SRC_PATH}/core/web/js/node.c
        ${LH_LIB_SRC_PATH}/core/web/js/writer.c
        ${LH_LIB_SRC_PATH}/core/list/node.c

        ${LH_LIB_SRC_PATH}/core/math/point.c
        ${LH_LIB_SRC_PATH}/core/math/size.c
        ${LH_LIB_SRC_PATH}/core/math/rect.c
        ${LH_LIB_SRC_PATH}/core/math/pow2.c
        ${LH_LIB_SRC_PATH}/core/math/idct8x8.c

        ${LH_LIB_SRC_PATH}/core/vm.c

        ${LH_LIB_SRC_PATH}/core/draw/scalar.c
        ${LH_LIB_SRC_PATH}/core/draw/point.c
        ${LH_LIB_SRC_PATH}/core/draw/rect.c
        ${LH_LIB_SRC_PATH}/core/draw/command.c
        ${LH_LIB_SRC_PATH}/core/draw/image.c
        ${LH_LIB_SRC_PATH}/core/draw/image/scale.c
        ${LH_LIB_SRC_PATH}/core/draw/mask.c
        ${LH_LIB_SRC_PATH}/core/draw/chunk/header.c
        ${LH_LIB_SRC_PATH}/core/draw/canvas.c
        ${LH_LIB_SRC_PATH}/core/draw/state.c
        ${LH_LIB_SRC_PATH}/core/draw/reader.c
        ${LH_LIB_SRC_PATH}/core/draw/backend.c
        ${LH_LIB_SRC_PATH}/core/draw/machine.c
        ${LH_LIB_SRC_PATH}/core/draw/color.c
        ${LH_LIB_SRC_PATH}/core/draw/span.c
        ${LH_LIB_SRC_PATH}/core/draw/target.c
        ${LH_LIB_SRC_PATH}/core/draw/target/backend.c
        ${LH_LIB_SRC_PATH}/core/draw/palette.c
        ${LH_LIB_SRC_PATH}/core/draw/converter.c
        ${LH_LIB_SRC_PATH}/core/draw/converter/backend.c
        ${LH_LIB_SRC_PATH}/core/draw/fill.c
        ${LH_LIB_SRC_PATH}/core/draw/fill/backend.c
        ${LH_LIB_SRC_PATH}/core/draw/bmp.c
        ${LH_LIB_SRC_PATH}/core/draw/jpeg/huffman.c
        ${LH_LIB_SRC_PATH}/core/draw/jpeg/bits.c
        ${LH_LIB_SRC_PATH}/core/draw/jpeg.c
        ${LH_LIB_SRC_PATH}/core/draw/pieces.c
        ${LH_LIB_SRC_PATH}/core/draw/occlusion.c
        ${LH_LIB_SRC_PATH}/core/draw/damage.c
        ${LH_LIB_SRC_PATH}/core/draw/raster.c

        ${LH_LIB_SRC_PATH}/core/font/range.c
        ${LH_LIB_SRC_PATH}/core/font/glyph.c
        ${LH_LIB_SRC_PATH}/core/font/ttf.c
        ${LH_LIB_SRC_PATH}/core/font.c

        ${LH_LIB_SRC_PATH}/ui/button.c
        ${LH_LIB_SRC_PATH}/ui/checkbox.c
        ${LH_LIB_SRC_PATH}/ui/dropdown.c
        ${LH_LIB_SRC_PATH}/ui/frame.c
        ${LH_LIB_SRC_PATH}/ui/grid.c
        ${LH_LIB_SRC_PATH}/ui/group.c
        ${LH_LIB_SRC_PATH}/ui/label.c
        ${LH_LIB_SRC_PATH}/ui/layout.c
        ${LH_LIB_SRC_PATH}/ui/list.c
        ${LH_LIB_SRC_PATH}/ui/panel.c
        ${LH_LIB_SRC_PATH}/ui/progress.c
        ${LH_LIB_SRC_PATH}/ui/radio.c
        ${LH_LIB_SRC_PATH}/ui/scene.c
        ${LH_LIB_SRC_PATH}/ui/scroll.c
        ${LH_LIB_SRC_PATH}/ui/slider.c
        ${LH_LIB_SRC_PATH}/ui/spinbox.c
        ${LH_LIB_SRC_PATH}/ui/tabs.c
        ${LH_LIB_SRC_PATH}/ui/textarea.c
        ${LH_LIB_SRC_PATH}/ui/textbox.c
        ${LH_LIB_SRC_PATH}/ui/toggle.c
        ${LH_LIB_SRC_PATH}/ui/widget.c
        ${LH_LIB_SRC_PATH}/ui/wrap.c
        ${LH_LIB_SRC_PATH}/ui/widget/api.c

        ${LH_LIB_SRC_PATH}/core/version.c
        ${LH_LIB_SRC_PATH}/core/date.c
        ${LH_LIB_SRC_PATH}/core/date/year.c
        ${LH_LIB_SRC_PATH}/core/date/month.c
        ${LH_LIB_SRC_PATH}/core/date/month/index.c
        ${LH_LIB_SRC_PATH}/core/date/day.c
        ${LH_LIB_SRC_PATH}/core/time.c
        ${LH_LIB_SRC_PATH}/core/time/second.c
        ${LH_LIB_SRC_PATH}/core/time/minute.c
        ${LH_LIB_SRC_PATH}/core/time/hour.c
        ${LH_LIB_SRC_PATH}/core/datetime.c
        ${LH_LIB_SRC_PATH}/core/random.c
        ${LH_LIB_SRC_PATH}/core/timestamp.c
        ${LH_LIB_SRC_PATH}/core/timer.c
        ${LH_LIB_SRC_PATH}/core/timer/tick.c
        ${LH_LIB_SRC_PATH}/core/input/contacts.c
        ${LH_LIB_SRC_PATH}/core/input/sample.c
        ${LH_LIB_SRC_PATH}/core/input/touch.c
        ${LH_LIB_SRC_PATH}/core/input/pad.c
        ${LH_LIB_SRC_PATH}/core/input/keys.c
        ${LH_LIB_SRC_PATH}/core/input/event.c
        ${LH_LIB_SRC_PATH}/core/input/queue.c
        ${LH_LIB_SRC_PATH}/core/input/recognizer.c
        ${LH_LIB_SRC_PATH}/core/input/recognizer/config.c
        ${LH_LIB_SRC_PATH}/core/input/recognizer/pointer.c
        ${LH_LIB_SRC_PATH}/core/input/wheel.c
        ${LH_LIB_SRC_PATH}/core/error.c
        ${LH_LIB_SRC_PATH}/core/werror.c
        ${LH_LIB_SRC_PATH}/core/runtime/error.c

        ${LH_LIB_SRC_PATH}/core/util/wchar/case/fold.c
        ${LH_LIB_SRC_PATH}/core/util/wstr/case/map.c
        ${LH_LIB_SRC_PATH}/core/util/wstr/ptr.c
        ${LH_LIB_SRC_PATH}/core/util/char/case/fold.c
        ${LH_LIB_SRC_PATH}/core/util/char/case/map.c
        ${LH_LIB_SRC_PATH}/core/util/str/case/map.c
        ${LH_LIB_SRC_PATH}/core/util/str/ptr.c
        ${LH_LIB_SRC_PATH}/core/util/wchar.c
        ${LH_LIB_SRC_PATH}/core/str/view.c
        ${LH_LIB_SRC_PATH}/core/str/cursor.c
        ${LH_LIB_SRC_PATH}/core/wstr/view.c
        ${LH_LIB_SRC_PATH}/core/str.c
        ${LH_LIB_SRC_PATH}/core/wstr.c
        ${LH_LIB_SRC_PATH}/core/str/format/uint.c
        ${LH_LIB_SRC_PATH}/core/str/format/ullong.c
        ${LH_LIB_SRC_PATH}/core/str/format/put.c
        ${LH_LIB_SRC_PATH}/core/str/format/float.c
        ${LH_LIB_SRC_PATH}/core/str/format/sint.c
        ${LH_LIB_SRC_PATH}/core/str/format/sllong.c
        ${LH_LIB_SRC_PATH}/core/str/format/real.c
        ${LH_LIB_SRC_PATH}/core/str/format/hex.c
        ${LH_LIB_SRC_PATH}/core/str/format/text.c
        ${LH_LIB_SRC_PATH}/core/str/format/bytes.c
        ${LH_LIB_SRC_PATH}/core/str/format/base64.c
        ${LH_LIB_SRC_PATH}/core/str/parse/text.c
        ${LH_LIB_SRC_PATH}/core/str/parse/uint.c
        ${LH_LIB_SRC_PATH}/core/str/parse/ullong.c
        ${LH_LIB_SRC_PATH}/core/str/parse/sllong.c
        ${LH_LIB_SRC_PATH}/core/str/parse/real.c
        ${LH_LIB_SRC_PATH}/core/str/parse/hex.c
        ${LH_LIB_SRC_PATH}/core/str/parse/radix.c
        ${LH_LIB_SRC_PATH}/core/str/split/next.c
        ${LH_LIB_SRC_PATH}/core/str/split/line.c
        ${LH_LIB_SRC_PATH}/core/str/split/once.c
        ${LH_LIB_SRC_PATH}/core/str/utf8.c
        ${LH_LIB_SRC_PATH}/core/str/line/reader.c
        ${LH_LIB_SRC_PATH}/core/str/scanf/spec.c
        ${LH_LIB_SRC_PATH}/core/str/scanf/next.c
        ${LH_LIB_SRC_PATH}/core/str/list.c
        ${LH_LIB_SRC_PATH}/core/str/template.c
        ${LH_LIB_SRC_PATH}/core/str/template/registry/entry.c
        ${LH_LIB_SRC_PATH}/core/str/template/registry.c
        ${LH_LIB_SRC_PATH}/core/wstr/list.c
        ${LH_LIB_SRC_PATH}/core/str/list/span.c
        ${LH_LIB_SRC_PATH}/core/str/wrap.c

        ${LH_LIB_SRC_PATH}/core/console/call.c
        ${LH_LIB_SRC_PATH}/core/console/command.c
        ${LH_LIB_SRC_PATH}/core/console/entry.c
        ${LH_LIB_SRC_PATH}/core/console.c

        ${LH_LIB_SRC_PATH}/core/fs/path.c
        ${LH_LIB_SRC_PATH}/core/fs/path/style.c
        ${LH_LIB_SRC_PATH}/core/fs/stat.c

        ${LH_LIB_SRC_PATH}/core/logger.c
        ${LH_LIB_SRC_PATH}/core/logger/level.c

        ${LH_LIB_SRC_PATH}/core/crypto/sha.c
        ${LH_LIB_SRC_PATH}/core/crypto/rijndael.c
        ${LH_LIB_SRC_PATH}/core/crypto/ed25519.c
        ${LH_LIB_SRC_PATH}/core/crypto/wipe.c
        ${LH_LIB_SRC_PATH}/core/crypto/is_equal.c
        ${LH_LIB_SRC_PATH}/core/crypto/curve25519/field.c
        ${LH_LIB_SRC_PATH}/core/crypto/ed25519/scalar.c
        ${LH_LIB_SRC_PATH}/core/crypto/ed25519/slide.c
        ${LH_LIB_SRC_PATH}/core/crypto/ed25519/base.c
        ${LH_LIB_SRC_PATH}/core/crypto/ed25519/point.c

        ${LH_LIB_SRC_PATH}/core/hash/fnv.c
        ${LH_LIB_SRC_PATH}/core/hash/crc.c
        ${LH_LIB_SRC_PATH}/core/hash/adler.c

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

        ${LH_LIB_SRC_PATH}/core/io/reader.c
        ${LH_LIB_SRC_PATH}/core/io/writer.c
        ${LH_LIB_SRC_PATH}/core/io/stream.c
        ${LH_LIB_SRC_PATH}/core/io/dgram/reader.c
        ${LH_LIB_SRC_PATH}/core/io/dgram/writer.c
        ${LH_LIB_SRC_PATH}/core/io/dgram.c

        ${LH_LIB_SRC_PATH}/lh.c

        # The application and its windows are portable: they call the contracts
        # below them (lh/os/app/backend.h, lh/os/window/backend.h), and whoever
        # fills those — the system, a board, a test — is the host's choice. Built
        # everywhere, with or without an operating system.
        ${LH_LIB_SRC_PATH}/os/app.c
        ${LH_LIB_SRC_PATH}/os/app/backend.c
        ${LH_LIB_SRC_PATH}/os/clipboard.c
        ${LH_LIB_SRC_PATH}/os/clipboard/backend.c
        ${LH_LIB_SRC_PATH}/os/clipboard/backend/memory.c
        ${LH_LIB_SRC_PATH}/os/dialog.c
        ${LH_LIB_SRC_PATH}/os/dialog/backend.c
        ${LH_LIB_SRC_PATH}/os/font.c
        ${LH_LIB_SRC_PATH}/os/font/backend.c
        ${LH_LIB_SRC_PATH}/os/fs.c
        ${LH_LIB_SRC_PATH}/os/fs/backend.c
        ${LH_LIB_SRC_PATH}/os/menu.c
        ${LH_LIB_SRC_PATH}/os/menu/backend.c
        ${LH_LIB_SRC_PATH}/os/menu/item.c
        ${LH_LIB_SRC_PATH}/os/window.c
        ${LH_LIB_SRC_PATH}/os/window/surface.c
        ${LH_LIB_SRC_PATH}/os/window/backend.c
)

# The CPU layer under the rail base without an OS (lh/rail/system/cpu.h): the
# real one on a Cortex-M, the model elsewhere (tests run the base on a PC).
#
# Decided by what the compiler targets (ACLE: __ARM_ARCH_PROFILE == 'M'), not
# only by CMAKE_SYSTEM_PROCESSOR, which a toolchain file may spell any way: a
# board build that said "arm" got the model, whose "masked interrupts" are a
# variable and whose "wait for interrupt" does not wait, and LTO then folded the
# tick clock to a constant (found on an STM32F407, 2026-11-12).
include(CheckCSourceCompiles)
check_c_source_compiles("
#if !defined(__ARM_ARCH_PROFILE) || __ARM_ARCH_PROFILE != 'M'
#error not an M-profile core
#endif
int lh_rail_system_cpu_probe;
int main(void) { return 0; }" LH_RAIL_SYSTEM_CPU_IS_CORTEX_M)
if (LH_RAIL_SYSTEM_CPU_IS_CORTEX_M OR CMAKE_SYSTEM_PROCESSOR MATCHES "^cortex-m")
    message(STATUS "lh: rail CPU layer: Cortex-M (lh/rail/system/cortexm)")
    list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/rail/system/cortexm/cpu.c)
else ()
    message(STATUS "lh: rail CPU layer: the model (lh/rail/system/sim), for tests on a host")
    list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/rail/system/sim/cpu.c)
endif ()

if (LH_LIBRARY_OPTION_OS)
    # The OS implementation of the rail base (lh/os/rail/base.h).
    list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/rail/base.c)
    list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/fs/backend/system.c)
    list(APPEND LH_LIB_SOURCES
            ${LH_LIB_SRC_PATH}/os.c
            ${LH_LIB_SRC_PATH}/os/error.c
            ${LH_LIB_SRC_PATH}/os/alloc.c
            ${LH_LIB_SRC_PATH}/os/system.c
            ${LH_LIB_SRC_PATH}/os/system/error.c
            ${LH_LIB_SRC_PATH}/os/system/error/capture.c
            ${LH_LIB_SRC_PATH}/os/system/str.c
            ${LH_LIB_SRC_PATH}/os/timestamp.c
            ${LH_LIB_SRC_PATH}/os/tick.c
            ${LH_LIB_SRC_PATH}/os/thread.c
            ${LH_LIB_SRC_PATH}/os/mutex.c
            ${LH_LIB_SRC_PATH}/os/condition.c
            ${LH_LIB_SRC_PATH}/os/wake.c
            ${LH_LIB_SRC_PATH}/os/net/socket/poll.c
            ${LH_LIB_SRC_PATH}/os/env.c
            ${LH_LIB_SRC_PATH}/os/debug.c
            ${LH_LIB_SRC_PATH}/os/memory.c
            ${LH_LIB_SRC_PATH}/os/fs/path.c
            ${LH_LIB_SRC_PATH}/os/fs/stat.c
            ${LH_LIB_SRC_PATH}/os/fs/file.c
            ${LH_LIB_SRC_PATH}/os/fs/dir.c
            ${LH_LIB_SRC_PATH}/os/net.c
            ${LH_LIB_SRC_PATH}/os/net/socket.c
            ${LH_LIB_SRC_PATH}/os/net/interface.c
            ${LH_LIB_SRC_PATH}/os/audio.c
            ${LH_LIB_SRC_PATH}/os/serial.c
            ${LH_LIB_SRC_PATH}/os/shared.c
            ${LH_LIB_SRC_PATH}/os/module.c
            ${LH_LIB_SRC_PATH}/os/module/api.c
            ${LH_LIB_SRC_PATH}/os/module/event/entry.c
            ${LH_LIB_SRC_PATH}/os/module/event/subscription.c
            ${LH_LIB_SRC_PATH}/os/module/event/bus.c
            ${LH_LIB_SRC_PATH}/os/module/hook/handler.c
            ${LH_LIB_SRC_PATH}/os/module/hook.c
            ${LH_LIB_SRC_PATH}/os/thread/group/member.c
            ${LH_LIB_SRC_PATH}/os/thread/group.c
            ${LH_LIB_SRC_PATH}/os/logger/record.c
            ${LH_LIB_SRC_PATH}/os/logger/capture/line.c
            ${LH_LIB_SRC_PATH}/os/logger/capture.c
            ${LH_LIB_SRC_PATH}/os/logger/sink.c
            ${LH_LIB_SRC_PATH}/os/logger/queue.c
            ${LH_LIB_SRC_PATH}/os/logger/daily/channel.c
            ${LH_LIB_SRC_PATH}/os/logger/daily.c
            ${LH_LIB_SRC_PATH}/os/loader.c
            ${LH_LIB_SRC_PATH}/os/loader/image.c
            ${LH_LIB_SRC_PATH}/os/loader/scan.c
            ${LH_LIB_SRC_PATH}/os/loader/list.c
            ${LH_LIB_SRC_PATH}/os/sql/mysql.c
            ${LH_LIB_SRC_PATH}/os/sql/address.c
            ${LH_LIB_SRC_PATH}/os/sql/keep.c
            ${LH_LIB_SRC_PATH}/os/sql/worker.c
            ${LH_LIB_SRC_PATH}/os/sql/mysql/api.c
            ${LH_LIB_SRC_PATH}/os/sql/mysql/conn.c
            ${LH_LIB_SRC_PATH}/os/sql/mysql/prepared.c
    )
    # Kernel backend: the only sources that call Win32 / POSIX directly.
    # Each backend also names the system libraries it links against.
    set(LH_LIBRARY_OPTION_OS_SYSTEM_BACKEND "AUTO" CACHE STRING
        "System OS backend: AUTO, win, posix, or none")
    if (LH_LIBRARY_OPTION_OS_SYSTEM_BACKEND STREQUAL "AUTO")
        if (WIN32)
            set(LH_OS_SYSTEM_BACKEND win)
        else ()
            set(LH_OS_SYSTEM_BACKEND posix)
        endif ()
    else ()
        set(LH_OS_SYSTEM_BACKEND "${LH_LIBRARY_OPTION_OS_SYSTEM_BACKEND}")
    endif ()

    if (LH_OS_SYSTEM_BACKEND STREQUAL "win")
        set(LH_OS_SYSTEM_LINK_LIBS ws2_32 iphlpapi winmm)
    elseif (LH_OS_SYSTEM_BACKEND STREQUAL "posix")
        set(LH_OS_SYSTEM_LINK_LIBS ${CMAKE_DL_LIBS})
    else ()
        set(LH_OS_SYSTEM_LINK_LIBS)
    endif ()

    if (NOT LH_OS_SYSTEM_BACKEND STREQUAL "none")
        list(APPEND LH_LIB_SOURCES
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/error/capture.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/error/kind.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/timestamp.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/tick.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/name.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/concurrency.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/env.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/debug.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/memory.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/fs/path.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/fs/file.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/fs/dir.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/fs/stat.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/net.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/net/socket.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/net/interface.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/serial.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/str.c
        )
    endif ()
    # Mach-O and dyld are Apple-specific, not the ELF/GNU POSIX loader.
    if (APPLE)
        list(APPEND LH_LIB_SOURCES
                ${LH_LIB_SRC_PATH}/os/system/apple/audio.c
                ${LH_LIB_SRC_PATH}/os/system/apple/shared.c
                ${LH_LIB_SRC_PATH}/os/system/apple/shared/image.c)
        list(APPEND LH_OS_SYSTEM_LINK_LIBS "-framework AudioToolbox")
    else ()
        list(APPEND LH_LIB_SOURCES
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/audio.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/shared.c)
    endif ()
    # libasound, opened with dlopen when the first output is, as libX11 is.
    if (NOT WIN32 AND NOT APPLE)
        list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/system/posix/alsa.c)
    endif ()
    # Unix kernel of lh/os/system/input.h: what the input driver says, apart from any
    # window system (X11 is posix/). Built wherever the posix backend is, and with it
    # lh/os/input.c, the brick over it. On Windows both come with the window backend.
    if (NOT WIN32)
        list(APPEND LH_LIB_SOURCES
                ${LH_LIB_SRC_PATH}/os/system/unix/input.c
                ${LH_LIB_SRC_PATH}/os/input.c)
    endif ()
    if (LH_LIBRARY_OPTION_OS_WINDOW)
        list(APPEND LH_LIB_SOURCES
                # The system backend: the contracts filled with the window system.
                ${LH_LIB_SRC_PATH}/os/app/backend/system.c
                ${LH_LIB_SRC_PATH}/os/clipboard/backend/system.c
                ${LH_LIB_SRC_PATH}/os/dialog/backend/system.c
                ${LH_LIB_SRC_PATH}/os/font/backend/system.c
                ${LH_LIB_SRC_PATH}/os/menu/backend/system.c
                ${LH_LIB_SRC_PATH}/os/window/backend/system.c
                ${LH_LIB_SRC_PATH}/os/window/corner.c
        )
        if (WIN32)
            list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/clipboard.c)
            list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/dialog.c)
            list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/font.c)
            list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/menu.c)
            list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/window.c)
            list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/window/dib.c)
            list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/window/icon.c)
            list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/window/layer.c)
            list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/key.c)
            list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/input.c)
            list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/os/input.c)
            list(APPEND LH_OS_SYSTEM_LINK_LIBS user32 gdi32 comdlg32 shell32 ole32)
        elseif (APPLE)
            # AppKit. The sources are Objective-C; nothing here is the X11 backend.
            enable_language(OBJC)
            list(APPEND LH_LIB_SOURCES
                    ${LH_LIB_SRC_PATH}/os/system/apple/clipboard.m
                    ${LH_LIB_SRC_PATH}/os/system/apple/dialog.m
                    ${LH_LIB_SRC_PATH}/os/system/apple/font.m
                    ${LH_LIB_SRC_PATH}/os/system/apple/menu.m
                    ${LH_LIB_SRC_PATH}/os/system/apple/window.m
            )
            set_source_files_properties(
                    ${LH_LIB_SRC_PATH}/os/system/apple/clipboard.m
                    ${LH_LIB_SRC_PATH}/os/system/apple/dialog.m
                    ${LH_LIB_SRC_PATH}/os/system/apple/font.m
                    ${LH_LIB_SRC_PATH}/os/system/apple/menu.m
                    ${LH_LIB_SRC_PATH}/os/system/apple/window.m
                    PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
            list(APPEND LH_OS_SYSTEM_LINK_LIBS "-framework AppKit")
        else ()
            # Xlib, opened with dlopen when the first window is: nothing to link but
            # the loader, and no X11 headers or development package to build with.
            list(APPEND LH_LIB_SOURCES
                    ${LH_LIB_SRC_PATH}/os/system/posix/clipboard.c
                    ${LH_LIB_SRC_PATH}/os/system/posix/dialog.c
                    ${LH_LIB_SRC_PATH}/os/system/posix/font.c
                    ${LH_LIB_SRC_PATH}/os/system/posix/menu.c
                    ${LH_LIB_SRC_PATH}/os/system/posix/x11.c
                    ${LH_LIB_SRC_PATH}/os/system/posix/window.c
                    ${LH_LIB_SRC_PATH}/os/system/posix/window/shape.c
                    ${LH_LIB_SRC_PATH}/os/system/posix/key.c
                    ${LH_LIB_SRC_PATH}/os/system/posix/input.c
            )
            list(APPEND LH_OS_SYSTEM_LINK_LIBS ${CMAKE_DL_LIBS})
        endif ()
    endif ()
endif ()

# SQLite and its lh/sql backend (LH_LIBRARY_OPTION_SQL_SQLITE). The amalgamation
# is someone else's code: built with its own defines and without warnings.
# Kept beside its driver, in a third_party folder the checkers skip.
set(LH_SQLITE_PATH ${LH_LIB_SRC_PATH}/os/sql/sqlite/third_party)
if (LH_LIBRARY_OPTION_SQL_SQLITE)
    list(APPEND LH_LIB_SOURCES
            ${LH_LIB_SRC_PATH}/os/sql/sqlite.c
            ${LH_SQLITE_PATH}/sqlite3.c
    )
    set_source_files_properties(${LH_SQLITE_PATH}/sqlite3.c PROPERTIES
            COMPILE_DEFINITIONS "SQLITE_OMIT_LOAD_EXTENSION;SQLITE_THREADSAFE=1"
            COMPILE_OPTIONS "$<IF:$<C_COMPILER_ID:MSVC>,/w,-w>"
    )
endif ()

# The web host (LH_LIBRARY_OPTION_WEB): HTTP and WebSocket over the OS's sockets.
if (LH_LIBRARY_OPTION_WEB AND LH_LIBRARY_OPTION_OS)
    list(APPEND LH_LIB_SOURCES
            ${LH_LIB_SRC_PATH}/os/web/host.c
            ${LH_LIB_SRC_PATH}/os/web/host/deadline.c
            ${LH_LIB_SRC_PATH}/os/web/host/gzip/workspace.c
            ${LH_LIB_SRC_PATH}/os/web/host/client.c
            ${LH_LIB_SRC_PATH}/os/web/host/frame.c
            ${LH_LIB_SRC_PATH}/os/web/host/hooks.c
            ${LH_LIB_SRC_PATH}/os/web/host/stream.c
            ${LH_LIB_SRC_PATH}/os/web/host/gate.c
            ${LH_LIB_SRC_PATH}/os/web/host/tap.c
            ${LH_LIB_SRC_PATH}/os/web/host/finish.c
            ${LH_LIB_SRC_PATH}/os/web/host/pipe.c
            ${LH_LIB_SRC_PATH}/os/web/host/conn.c
            ${LH_LIB_SRC_PATH}/os/web/app.c
            ${LH_LIB_SRC_PATH}/os/web/app/route.c
            ${LH_LIB_SRC_PATH}/os/web/app/stream/route.c
    )
endif ()

# The deflate / gzip codec of lh/core/compress (LH_LIBRARY_OPTION_COMPRESS). Data like
# the rest of the core, but its 32 KB window does not fit a 16-bit address space, so a
# target like the 6502 leaves it out. The web host serves gzip and needs it, and so does
# the unpacking of a deflated ZIP member (lh/core/zip/inflate.c).
if (LH_LIBRARY_OPTION_WEB AND NOT LH_LIBRARY_OPTION_COMPRESS)
    message(FATAL_ERROR "LH_LIBRARY_OPTION_WEB needs LH_LIBRARY_OPTION_COMPRESS: the web host serves gzip")
endif ()
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_LIB_SOURCES
        ${LH_LIB_SRC_PATH}/core/compress/deflate.c
        ${LH_LIB_SRC_PATH}/core/compress/deflate/encoder.c
        ${LH_LIB_SRC_PATH}/core/compress/deflate/matcher.c
        ${LH_LIB_SRC_PATH}/core/compress/deflate/tokens.c
        ${LH_LIB_SRC_PATH}/core/compress/deflate/reader.c
        ${LH_LIB_SRC_PATH}/core/compress/gzip.c
        ${LH_LIB_SRC_PATH}/core/compress/gzip/reader.c
        ${LH_LIB_SRC_PATH}/core/compress/gzip/header/decoder.c
        ${LH_LIB_SRC_PATH}/core/compress/brotli/dict.c
        ${LH_LIB_SRC_PATH}/core/compress/brotli/prefix.c
        ${LH_LIB_SRC_PATH}/core/compress/brotli.c
        ${LH_LIB_SRC_PATH}/core/draw/image/decode.c
        ${LH_LIB_SRC_PATH}/core/draw/png.c
        ${LH_LIB_SRC_PATH}/core/zip/inflate.c
    )
endif ()

# The JavaScript engine of lh/core/web/js (LH_LIBRARY_OPTION_JS). Our own code, on our
# own bricks; the QuickJS implementation is the reference for the algorithms,
# not a dependency.
if (LH_LIBRARY_OPTION_JS)
    list(APPEND LH_LIB_SOURCES
            ${LH_LIB_SRC_PATH}/core/web/js/lexer.c
            ${LH_LIB_SRC_PATH}/core/web/js/lexer/token.c
            ${LH_LIB_SRC_PATH}/core/web/js/parser.c
            ${LH_LIB_SRC_PATH}/core/web/js/value.c
            ${LH_LIB_SRC_PATH}/core/web/js/object/prop.c
            ${LH_LIB_SRC_PATH}/core/web/js/object.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/fn.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/frame.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/closure.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/builtin.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/gc.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/program.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/compiler.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm.c
    )
endif ()

# The float math is always in the library, as `float` is in the C standard
# library: the scalar functions (lh/core/math/float), the fractional 2D geometry
# and the 3D vectors. A host that never calls them pays nothing -- the linker
# drops what is not called -- and a host without an FPU that does gets the
# compiler's software float.
list(APPEND LH_LIB_SOURCES
        ${LH_LIB_SRC_PATH}/core/math/float/bits.c
        ${LH_LIB_SRC_PATH}/core/math/float/exp.c
        ${LH_LIB_SRC_PATH}/core/math/float/expm1.c
        ${LH_LIB_SRC_PATH}/core/math/float/finite.c
        ${LH_LIB_SRC_PATH}/core/math/float/log.c
        ${LH_LIB_SRC_PATH}/core/math/float/pow.c
        ${LH_LIB_SRC_PATH}/core/math/float/round.c
        ${LH_LIB_SRC_PATH}/core/math/float/sin_cos.c
        ${LH_LIB_SRC_PATH}/core/math/float/sqrt.c
        ${LH_LIB_SRC_PATH}/core/math/float/tan.c
        ${LH_LIB_SRC_PATH}/core/math/float/tanh.c
        ${LH_LIB_SRC_PATH}/core/math/slice.c
        ${LH_LIB_SRC_PATH}/core/math/view.c
        ${LH_LIB_SRC_PATH}/core/math/fpoint.c
        ${LH_LIB_SRC_PATH}/core/math/fsize.c
        ${LH_LIB_SRC_PATH}/core/math/frect.c
        ${LH_LIB_SRC_PATH}/core/math/vec2.c
        ${LH_LIB_SRC_PATH}/core/math/vec3.c
        ${LH_LIB_SRC_PATH}/core/math/vec4.c
        ${LH_LIB_SRC_PATH}/core/math/quat.c
        ${LH_LIB_SRC_PATH}/core/math/mat4.c
)

# Square roots go through __builtin_sqrtf (src/lh/core/math/float/sqrt.c). Without
# -fno-math-errno GCC/Clang keep a call to libm's sqrtf next to the CPU
# instruction, only to set errno on negative input: a dependency a
# freestanding build cannot satisfy, for a value lh never reads. The flag is
# a property of these sources only -- never of the target's PUBLIC/INTERFACE
# options -- so code that includes lh/core/math/float/*.h builds with its own flags;
# vec*.c call lh_math_float_sqrt and no longer need it.
if (CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
    set_source_files_properties(
            ${LH_LIB_SRC_PATH}/core/math/float/sqrt.c
            ${LH_LIB_SRC_PATH}/core/math/float/sin_cos.c
            ${LH_LIB_SRC_PATH}/core/math/float/round.c
            PROPERTIES COMPILE_OPTIONS -fno-math-errno
    )
endif ()

# lh is a static library only: it is linked into its host, never loaded as a
# DLL / shared object.
add_library(${PROJECT_NAME} STATIC ${LH_LIB_SOURCES})
set_target_properties(${PROJECT_NAME} PROPERTIES
        POSITION_INDEPENDENT_CODE ${LH_POSITION_INDEPENDENT_CODE})

# Under -fPIC GCC treats every exported function as interposable and so never
# inlines one, not even into its own file. lh is a static archive, nothing
# interposes it: let the API calls between the bricks inline as without PIC
# (Clang assumes this already).
if (LH_POSITION_INDEPENDENT_CODE AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(${PROJECT_NAME} PRIVATE -fno-semantic-interposition)
endif ()

# No identical code folding. lh has many one-line accessors that compile to the
# same instructions on different types — lh_list_node_get_prev and
# lh_memory_tree_header_get_parent both load a pointer at offset 4. GCC's IPA-ICF
# merges such functions; GCC 11 with LTO then inlines the merged body with the
# other type's alias set, so a list-node access reads as a tree-header access
# that "cannot" overlap the list. In lh_memory_tree_realloc that dropped the loop
# re-parenting the children: they kept pointing at the freed block (seen with
# GCC 11.4 -O3 + LTO, i386; not with GCC 16). Known class of GCC bugs: PR 113907,
# PR 106921, PR 118924. The flag is read per function at compile time, so it
# also holds when lh is folded into a consumer's LTO link.
if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(${PROJECT_NAME} PRIVATE -fno-ipa-icf)
endif ()

# Float math in SSE registers on x86, 32-bit included. GCC and Clang targeting
# i386 compute float on the x87 stack by default: 80-bit intermediates, rounded
# wherever a value happens to spill, so the same expression gives a different
# last bit in lh and in its caller, and a 32-bit build differs from a 64-bit one.
# SSE math rounds every operation to its type (FLT_EVAL_METHOD 0). PUBLIC: the
# inline math in lh's headers compiles in the consumer. A no-op on x86-64.
if (NOT MSVC AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" AND
        CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86|X86|i[3-6]86|AMD64|amd64|x86_64)$")
    target_compile_options(${PROJECT_NAME} PUBLIC -msse2 -mfpmath=sse)
endif ()

# Expose generated and public include directories to consumers.
# The generated one comes FIRST on purpose: `#include <lh/config.h>` has to find
# this build tree's header, not one that happens to sit in the source tree.
target_include_directories(
        ${PROJECT_NAME}
        PUBLIC
        ${CMAKE_CURRENT_BINARY_DIR}/include
        ${LH_LIB_INCLUDE_PATH}
        # Library-private headers under src/lh/, included as <lh/...>.
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Kernel backend's system libraries (chosen with LH_OS_SYSTEM_BACKEND above).

if (LH_LIBRARY_OPTION_OS AND LH_OS_SYSTEM_LINK_LIBS)
    target_link_libraries(${PROJECT_NAME} PUBLIC ${LH_OS_SYSTEM_LINK_LIBS})
endif ()

# Both OS workers and SQLite need the POSIX thread runtime independently.
if (NOT WIN32 AND NOT LH_OS_SYSTEM_BACKEND STREQUAL "none" AND
    (LH_LIBRARY_OPTION_OS OR LH_LIBRARY_OPTION_SQL_SQLITE))
    find_package(Threads REQUIRED)
    target_link_libraries(${PROJECT_NAME} PUBLIC Threads::Threads)
endif ()

if (LH_LIBRARY_OPTION_SQL_SQLITE)
    target_include_directories(${PROJECT_NAME} PRIVATE ${LH_SQLITE_PATH})
endif ()

# ---------------------------------------------------------------------------
# Option: LH_STATIC_LIBGCC
#
# Hosts that ship an older libgcc_s (HLDS is the usual case) reject a module
# built against a newer GCC with `version GCC_7.0.0 not found`. Linking the
# runtime into the dependent with -static-libgcc / -static-libstdc++ avoids
# that. lh itself is a static archive; INTERFACE forwards the flags to whoever
# links it (e.g. authum_mm.so). No effect on MSVC.
# ---------------------------------------------------------------------------
option(LH_STATIC_LIBGCC
        "Pass -static-libgcc and -static-libstdc++ to dependents (GCC/Clang). For hosts with an older libgcc_s."
        OFF)
if (LH_STATIC_LIBGCC)
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
        target_link_options(${PROJECT_NAME} INTERFACE -static-libgcc -static-libstdc++)
        message(STATUS "LH_STATIC_LIBGCC=ON: dependents get -static-libgcc -static-libstdc++")
    else ()
        message(STATUS "LH_STATIC_LIBGCC=ON ignored on ${CMAKE_C_COMPILER_ID}")
    endif ()
endif ()

# Strong release optimizations for the core library (optional; Release only).
if (LH_ENABLE_RELEASE_MAX_OPT)
    if (MSVC)
        # /GL and /LTCG come from LH_LIBRARY_OPTION_LTO below, not from here.
        target_compile_options(${PROJECT_NAME} PRIVATE
                $<$<CONFIG:Release>:/O2 /Oi /Ot /Gy>
        )
    else ()
        target_compile_options(${PROJECT_NAME} PRIVATE
                $<$<CONFIG:Release>:-O3 -DNDEBUG -ffunction-sections -fdata-sections>
        )
        target_link_options(${PROJECT_NAME} PRIVATE
                $<$<CONFIG:Release>:-Wl,--gc-sections>
        )
    endif ()
endif ()

# Link-time optimization (LH_LIBRARY_OPTION_LTO, cmake/library_options.cmake).
# Decided before test/ and bench/ are added: when the archive holds compiler
# IR, its consumers link with IPO too (clang only loads its LTO plugin under
# -flto; GCC's driver loads its own either way).
if (NOT LH_LIBRARY_OPTION_LTO MATCHES "^(OFF|ON|FAT)$")
    message(FATAL_ERROR "LH_LIBRARY_OPTION_LTO must be OFF, ON or FAT (got '${LH_LIBRARY_OPTION_LTO}')")
endif ()
set(LH_IPO_SUPPORTED FALSE)
if (NOT LH_LIBRARY_OPTION_LTO STREQUAL "OFF")
    include(CheckIPOSupported)
    check_ipo_supported(RESULT LH_IPO_SUPPORTED LANGUAGES C)
    if (LH_IPO_SUPPORTED)
        set_property(TARGET ${PROJECT_NAME} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    else ()
        message(STATUS "LH_LIBRARY_OPTION_LTO=${LH_LIBRARY_OPTION_LTO}: the C toolchain has no LTO; building without it.")
    endif ()
endif ()
if (LH_IPO_SUPPORTED AND LH_LIBRARY_OPTION_LTO STREQUAL "FAT")
    set(LH_LTO_FAT FALSE)
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
        set(LH_LTO_FAT TRUE)
    elseif (CMAKE_C_COMPILER_ID MATCHES "Clang" AND NOT WIN32 AND NOT APPLE
            AND CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL 17)
        include(CheckCCompilerFlag)
        check_c_compiler_flag(-ffat-lto-objects LH_C_HAS_FAT_LTO_OBJECTS)
        set(LH_LTO_FAT ${LH_C_HAS_FAT_LTO_OBJECTS})
    endif ()
    if (LH_LTO_FAT)
        # After CMake's own IPO flags (GCC gets -fno-fat-lto-objects from them),
        # so this one wins.
        target_compile_options(${PROJECT_NAME} PRIVATE $<$<CONFIG:Release>:-ffat-lto-objects>)
        message(STATUS "LH_LIBRARY_OPTION_LTO=FAT: archive holds IR plus machine code.")
    else ()
        message(STATUS "LH_LIBRARY_OPTION_LTO=FAT: no fat LTO objects on ${CMAKE_C_COMPILER_ID} "
                "${CMAKE_C_COMPILER_VERSION}; using ON (IR only, hosts must link with LTO).")
    endif ()
endif ()

# Tests (after ${PROJECT_NAME} exists for target_link_libraries).
if (LH_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif ()

# Benchmarks (after ${PROJECT_NAME} exists for target_link_libraries).
if (LH_BUILD_BENCH)
    add_subdirectory(bench)
endif ()

if (LH_LIBRARY_OPTION_OS AND WIN32)
    add_subdirectory(example/ui_window)
endif ()

if (LH_LIBRARY_OPTION_WEB AND LH_LIBRARY_OPTION_OS)
    add_subdirectory(example/ui_web)
endif ()
