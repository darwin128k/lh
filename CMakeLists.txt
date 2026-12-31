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
include(cmake/library.cmake)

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

# What is not in a part of its own yet: network, web, data formats, rail, ui and
# the operating-system layer. The parts it stands on are added below.
set(LH_LIB_SOURCES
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
    list(APPEND LH_LIB_SOURCES ${LH_LIB_SRC_PATH}/core/zip/inflate.c)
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

# The parts, lowest first, and lh over them. A host links lh for everything, or
# only the part it needs: lh_core, or lh_draw, which brings lh_core.
lh_check_lto()
add_subdirectory(src/lh/core)
add_subdirectory(src/lh/core/draw)
lh_add_library(${PROJECT_NAME} ${LH_LIB_SOURCES})
target_link_libraries(${PROJECT_NAME} PUBLIC lh_draw lh_core)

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
# that. lh itself is static archives; INTERFACE on the lowest one forwards the
# flags to whoever links any of them (e.g. authum_mm.so). No effect on MSVC.
# ---------------------------------------------------------------------------
option(LH_STATIC_LIBGCC
        "Pass -static-libgcc and -static-libstdc++ to dependents (GCC/Clang). For hosts with an older libgcc_s."
        OFF)
if (LH_STATIC_LIBGCC)
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
        target_link_options(lh_core INTERFACE -static-libgcc -static-libstdc++)
        message(STATUS "LH_STATIC_LIBGCC=ON: dependents get -static-libgcc -static-libstdc++")
    else ()
        message(STATUS "LH_STATIC_LIBGCC=ON ignored on ${CMAKE_C_COMPILER_ID}")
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
