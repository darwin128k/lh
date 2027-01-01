# Tests of lh_os, linked against it and what it stands on (test/CMakeLists.txt).

# The event bus modules talk through: registry, subscribers, deferred removal.
if (LH_LIBRARY_OPTION_OS)
    lh_add_test_core(lh_test_events src/lh/os/module/event/bus.cpp
                     src/lh/os/module/hook.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/module/event/bus.cpp
         src/lh/os/module/hook.cpp)
endif ()

# The thread executor and the loop of lh/rail, on the base lh_os gives them, and the
# ring of lh/core/spsc between two threads.
if (LH_LIBRARY_OPTION_OS)
    lh_add_test_core(lh_test_os_rail src/lh/core/spsc.cpp src/lh/rail/thread.cpp src/lh/rail/loop.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/core/spsc.cpp src/lh/rail/thread.cpp src/lh/rail/loop.cpp)
endif ()

set(LH_TEST_OS_SOURCES
        src/lh/os.cpp
        src/lh/os/fs/dir.cpp
        src/lh/os/fs/file.cpp
        src/lh/os/fs/path.cpp
        src/lh/os/input.cpp
        src/lh/os/memory.cpp
        src/lh/os/net/interface.cpp
        src/lh/os/net/modbus_emu.cpp
        src/lh/os/net/modbus_tcp.cpp
        src/lh/os/net/socket.cpp
        src/lh/os/audio.cpp
        src/lh/os/serial.cpp
        src/lh/os/terminal.cpp
        src/lh/os/terminal/pending.cpp
        src/lh/os/shared.cpp
        src/lh/os/tick.cpp
        src/lh/os/timestamp.cpp
        src/lh/os/debug.cpp
        src/lh/os/thread/group.cpp
        src/lh/os/logger/queue.cpp
        src/lh/os/logger/daily.cpp
        src/lh/os/logger/capture.cpp
        src/lh/os/loader/image.cpp
        src/lh/os/loader/scan.cpp
        src/lh/os/loader/list.cpp
        src/lh/os/system/name.cpp
        src/lh/os/fs/stat.cpp
        src/lh/os/sql/mysql.cpp
        src/lh/os/window.cpp
        src/lh/os/window/backend.cpp
        src/lh/os/window/present.cpp
        src/lh/os/app.cpp
        src/lh/os/app/backend.cpp
        src/lh/os/clipboard/backend/system.cpp
        src/lh/os/dialog.cpp
        src/lh/os/font.cpp
        src/lh/os/fs.cpp
        src/lh/os/menu.cpp
        src/lh/os/system/posix/input.cpp
        src/lh/os/system/posix/key.cpp
        src/lh/os/system/posix/shape.cpp
        src/lh/os/system/unix/input.cpp
        src/lh/os/system/win/input.cpp
        src/lh/os/system/win/layer.cpp
)
# The web host's tests (LH_LIBRARY_OPTION_WEB, over the OS's sockets).
set(LH_TEST_WEB_OS_SOURCES
        src/lh/os/web/app.cpp
        src/lh/os/web/app/route.cpp
        src/lh/os/web/host.cpp
        src/lh/os/web/host/serve.cpp
)
if (LH_LIBRARY_OPTION_WEB)
    list(APPEND LH_TEST_OS_SOURCES ${LH_TEST_WEB_OS_SOURCES})
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_WEB_OS_SOURCES})
endif ()
set(LH_TEST_OS_PRIMITIVE_SOURCES
        src/lh/os/concurrency.cpp
        src/lh/os/rail/base.cpp
        src/lh/os/net/nonblocking.cpp
        src/lh/os/poll_file.cpp
)
if (LH_LIBRARY_OPTION_OS)
    list(APPEND LH_TEST_OS_SOURCES ${LH_TEST_OS_PRIMITIVE_SOURCES})
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_OS_PRIMITIVE_SOURCES})
endif ()
if (NOT LH_LIBRARY_OPTION_OS)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/fs/path.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/fs/path.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/fs/file.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/fs/file.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/fs/dir.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/fs/dir.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/fs/stat.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/fs/stat.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/loader/scan.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/loader/scan.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/loader/image.cpp
         src/lh/os/loader/list.cpp
         src/lh/os/system/name.cpp
         src/lh/os.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/loader/image.cpp
         src/lh/os/loader/list.cpp
         src/lh/os/system/name.cpp
         src/lh/os.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/memory.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/memory.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/net/interface.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/net/interface.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/input.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/input.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/tick.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/tick.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/net/modbus_emu.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/net/modbus_emu.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/net/modbus_tcp.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/net/modbus_tcp.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/net/socket.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/net/socket.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/audio.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/audio.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/serial.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/serial.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/terminal.cpp src/lh/os/terminal/pending.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/terminal.cpp src/lh/os/terminal/pending.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/shared.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/shared.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/sql/mysql.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/sql/mysql.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/timestamp.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/timestamp.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/debug.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/debug.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/thread/group.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/thread/group.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/logger/queue.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/logger/queue.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/logger/daily.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/logger/daily.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/logger/capture.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/logger/capture.cpp)
endif ()
# lh/os/input.c is built where a kernel is: on Windows only with the window backend.
if (WIN32 AND LH_LIBRARY_OPTION_OS AND NOT LH_LIBRARY_OPTION_OS_WINDOW)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/input.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/input.cpp)
endif ()
if (WIN32 OR NOT LH_LIBRARY_OPTION_OS)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/unix/input.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/unix/input.cpp)
endif ()
# These tests exercise X11, not the native AppKit or Win32 backend.
if (WIN32 OR APPLE OR NOT (LH_LIBRARY_OPTION_OS AND LH_LIBRARY_OPTION_OS_WINDOW))
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/posix/key.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/posix/key.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/posix/input.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/posix/input.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/posix/shape.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/posix/shape.cpp)
endif ()
if (NOT (WIN32 AND LH_LIBRARY_OPTION_OS AND LH_LIBRARY_OPTION_OS_WINDOW))
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/win/input.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/win/input.cpp)
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/system/win/layer.cpp)
    list(REMOVE_ITEM LH_TEST_OS_SOURCES src/lh/os/system/win/layer.cpp)
endif ()
if (LH_TEST_OS_SOURCES)
    # os is being rebuilt from scratch, one piece at a time.
    lh_add_test_core(lh_test_os ${LH_TEST_OS_SOURCES})
    target_include_directories(lh_test_os PRIVATE "${LH_ROOT}/components/os/src")
    set_tests_properties(lh_test_os PROPERTIES TIMEOUT 120)
endif ()

# The SQLite backend exists only with LH_LIBRARY_OPTION_SQL_SQLITE.
if (LH_LIBRARY_OPTION_SQL_SQLITE)
    lh_add_test_core(lh_test_sql src/lh/os/sql/sqlite.cpp
            src/lh/os/sql/worker.cpp
            src/lh/os/sql/keep.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES src/lh/os/sql/sqlite.cpp
            src/lh/os/sql/worker.cpp
            src/lh/os/sql/keep.cpp)
endif ()

lh_check_test_sources()
