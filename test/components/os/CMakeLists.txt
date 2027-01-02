# Tests of lh_os, linked against it and what it stands on (test/CMakeLists.txt).

# The event bus modules talk through: registry, subscribers, deferred removal.
if (LH_LIBRARY_OPTION_OS)
    lh_add_test_core(lh_test_events src/lh/os/module/event/bus.c
                     src/lh/os/module/hook.c)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/module/event/bus.c
         src/lh/os/module/hook.c)
endif ()

# The thread executor and the loop of lh/rail, on the base lh_os gives them, and the
# ring of lh/core/spsc between two threads.
if (LH_LIBRARY_OPTION_OS)
    lh_add_test_core(lh_test_os_rail src/lh/core/spsc.c src/lh/rail/thread.c src/lh/rail/loop.c)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/core/spsc.c src/lh/rail/thread.c src/lh/rail/loop.c)
endif ()

set(LH_TEST_OS_SOURCES
        src/lh/os.c
        src/lh/os/fs/dir.c
        src/lh/os/fs/file.c
        src/lh/os/fs/path.c
        src/lh/os/input.c
        src/lh/os/memory.c
        src/lh/os/net/interface.c
        src/lh/os/net/modbus_tcp.c
        src/lh/os/net/socket.c
        src/lh/os/audio.c
        src/lh/os/serial.c
        src/lh/os/terminal.c
        src/lh/os/terminal/pending.c
        src/lh/os/shared.c
        src/lh/os/tick.c
        src/lh/os/timestamp.c
        src/lh/os/debug.c
        src/lh/os/thread/group.c
        src/lh/os/logger/queue.c
        src/lh/os/logger/daily.c
        src/lh/os/logger/capture.c
        src/lh/os/loader/image.c
        src/lh/os/loader/scan.c
        src/lh/os/loader/list.c
        src/lh/os/system/name.c
        src/lh/os/fs/stat.c
        src/lh/os/sql/mysql.c
        src/lh/os/window.c
        src/lh/os/window/backend.c
        src/lh/os/window/present.c
        src/lh/os/app.c
        src/lh/os/app/backend.c
        src/lh/os/clipboard/backend/system.c
        src/lh/os/dialog.c
        src/lh/os/font.c
        src/lh/os/fs.c
        src/lh/os/menu.c
        src/lh/os/system/posix/input.c
        src/lh/os/system/posix/key.c
        src/lh/os/system/posix/shape.c
        src/lh/os/system/unix/input.c
        src/lh/os/system/win/input.c
        src/lh/os/system/win/layer.c
)
# The web host's tests (LH_LIBRARY_OPTION_WEB, over the OS's sockets).
set(LH_TEST_WEB_OS_SOURCES
        src/lh/os/web/app.c
        src/lh/os/web/app/route.c
        src/lh/os/web/host.c
        src/lh/os/web/host/serve.c
)
if (LH_LIBRARY_OPTION_WEB)
    list(APPEND LH_TEST_OS_SOURCES ${LH_TEST_WEB_OS_SOURCES})
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_WEB_OS_SOURCES})
endif ()
set(LH_TEST_OS_PRIMITIVE_SOURCES
        src/lh/os/concurrency.c
        src/lh/os/rail/base.c
        src/lh/os/net/nonblocking.c
        src/lh/os/poll_file.c
)
if (LH_LIBRARY_OPTION_OS)
    list(APPEND LH_TEST_OS_SOURCES ${LH_TEST_OS_PRIMITIVE_SOURCES})
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_OS_PRIMITIVE_SOURCES})
endif ()
if (NOT LH_LIBRARY_OPTION_OS)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/fs/path.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/fs/path.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/fs/file.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/fs/file.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/fs/dir.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/fs/dir.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/fs/stat.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/fs/stat.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/loader/scan.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/loader/scan.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/loader/image.c
         src/lh/os/loader/list.c
         src/lh/os/system/name.c
         src/lh/os.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/loader/image.c
         src/lh/os/loader/list.c
         src/lh/os/system/name.c
         src/lh/os.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/memory.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/memory.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/net/interface.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/net/interface.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/input.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/input.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/tick.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/tick.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/net/modbus_tcp.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/net/modbus_tcp.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/net/socket.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/net/socket.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/audio.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/audio.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/serial.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/serial.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/terminal.c src/lh/os/terminal/pending.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/terminal.c src/lh/os/terminal/pending.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/shared.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/shared.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/sql/mysql.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/sql/mysql.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/timestamp.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/timestamp.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/debug.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/debug.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/thread/group.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/thread/group.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/logger/queue.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/logger/queue.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/logger/daily.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/logger/daily.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/logger/capture.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/logger/capture.c)
endif ()
# lh/os/input.c is built where a kernel is: on Windows only with the window backend.
if (WIN32 AND LH_LIBRARY_OPTION_OS AND NOT LH_LIBRARY_OPTION_OS_WINDOW)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/input.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/input.c)
endif ()
if (WIN32 OR NOT LH_LIBRARY_OPTION_OS)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/unix/input.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/unix/input.c)
endif ()
# These tests exercise X11, not the native AppKit or Win32 backend.
if (WIN32 OR APPLE OR NOT (LH_LIBRARY_OPTION_OS AND LH_LIBRARY_OPTION_OS_WINDOW))
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/posix/key.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/posix/key.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/posix/input.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/posix/input.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/posix/shape.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/posix/shape.c)
endif ()
if (NOT (WIN32 AND LH_LIBRARY_OPTION_OS AND LH_LIBRARY_OPTION_OS_WINDOW))
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/win/input.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/win/input.c)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/win/layer.c)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/win/layer.c)
endif ()
if (LH_TEST_OS_SOURCES)
    # os is being rebuilt from scratch, one piece at a time.
    lh_add_test_core(lh_test_os ${LH_TEST_OS_SOURCES})
    target_include_directories(lh_test_os PRIVATE "${LH_ROOT}/components/os/src")
    set_tests_properties(lh_test_os PROPERTIES TIMEOUT 120)
    if (LH_LIBRARY_OPTION_OS)
        # A real native shared image with an exported module table and counters.
        # The same source builds as a DLL, SO or dylib using CMake's native linker.
        add_library(lh_test_loader_fixture SHARED fixtures/loader/module.c)
        target_link_libraries(lh_test_loader_fixture PRIVATE lh_os)
        if (WIN32)
            # GetProcAddress needs these exact data names, not an inferred export list.
            target_sources(lh_test_loader_fixture PRIVATE fixtures/loader/module.def)
        endif ()
        add_dependencies(lh_test_os lh_test_loader_fixture)
        target_compile_definitions(lh_test_os PRIVATE
                LH_TEST_LOADER_FIXTURE_PATH="$<TARGET_FILE:lh_test_loader_fixture>")
    endif ()
endif ()

# The SQLite backend exists only with LH_LIBRARY_OPTION_SQL_SQLITE.
if (LH_LIBRARY_OPTION_SQL_SQLITE)
    lh_add_test_core(lh_test_sql src/lh/os/sql/sqlite.c
            src/lh/os/sql/worker.c
            src/lh/os/sql/keep.c)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/sql/sqlite.c
            src/lh/os/sql/worker.c
            src/lh/os/sql/keep.c)
endif ()

lh_check_test_sources()
