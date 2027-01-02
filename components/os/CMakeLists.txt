cmake_minimum_required(VERSION 3.13)
project(lh_os LANGUAGES C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/component.cmake")
lh_require(core draw net data rail)

# lh_os: the application, its windows and the operating system under them, with the SQL
# drivers and the web host, over every part but lh_ui.
set(LH_OS_SOURCES
        # The application and its windows are portable: they call the contracts
        # below them (lh/os/app/backend.h, lh/os/window/backend.h), and whoever
        # fills those — the system, a board, a test — is the host's choice. Built
        # everywhere, with or without an operating system.
        src/lh/os/app.c
        src/lh/os/app/backend.c
        src/lh/os/dialog.c
        src/lh/os/dialog/backend.c
        src/lh/os/font.c
        src/lh/os/font/backend.c
        src/lh/os/fs.c
        src/lh/os/fs/backend.c
        src/lh/os/menu.c
        src/lh/os/menu/backend.c
        src/lh/os/menu/item.c
        src/lh/os/window.c
        src/lh/os/window/surface.c
        src/lh/os/window/backend.c
)

if (LH_LIBRARY_OPTION_OS)
    # The OS implementation of the rail base (lh/os/rail/base.h).
    list(APPEND LH_OS_SOURCES src/lh/os/rail/base.c)
    list(APPEND LH_OS_SOURCES src/lh/os/fs/backend/system.c)
    list(APPEND LH_OS_SOURCES
            src/lh/os.c
            src/lh/os/error.c
            src/lh/os/alloc.c
            src/lh/os/system.c
            src/lh/os/system/error.c
            src/lh/os/system/error/capture.c
            src/lh/os/system/str.c
            src/lh/os/timestamp.c
            src/lh/os/tick.c
            src/lh/os/thread.c
            src/lh/os/mutex.c
            src/lh/os/condition.c
            src/lh/os/wake.c
            src/lh/os/net/socket/poll.c
            src/lh/os/env.c
            src/lh/os/debug.c
            src/lh/os/memory.c
            src/lh/os/fs/path.c
            src/lh/os/fs/stat.c
            src/lh/os/fs/file.c
            src/lh/os/fs/dir.c
            src/lh/os/net.c
            src/lh/os/net/socket.c
            src/lh/os/net/interface.c
            src/lh/os/audio.c
            src/lh/os/serial.c
            src/lh/os/terminal.c
            src/lh/os/terminal/pending.c
            src/lh/os/shared.c
            src/lh/os/shared/load.c
            src/lh/os/module.c
            src/lh/os/module/load.c
            src/lh/os/module/api.c
            src/lh/os/module/event/entry.c
            src/lh/os/module/event/subscription.c
            src/lh/os/module/event/bus.c
            src/lh/os/module/hook/handler.c
            src/lh/os/module/hook.c
            src/lh/os/thread/group/member.c
            src/lh/os/thread/group.c
            src/lh/os/logger/record.c
            src/lh/os/logger/capture/line.c
            src/lh/os/logger/capture.c
            src/lh/os/logger/sink.c
            src/lh/os/logger/queue.c
            src/lh/os/logger/daily/channel.c
            src/lh/os/logger/daily.c
            src/lh/os/loader.c
            src/lh/os/loader/image.c
            src/lh/os/loader/scan.c
            src/lh/os/loader/list.c
            src/lh/os/sql/mysql.c
            src/lh/os/sql/address.c
            src/lh/os/sql/keep.c
            src/lh/os/sql/worker.c
            src/lh/os/sql/mysql/api.c
            src/lh/os/sql/mysql/conn.c
            src/lh/os/sql/mysql/prepared.c
    )
    # Kernel backend: the only sources that call Win32 / POSIX directly.
    # Each backend also names the system libraries it links against.
    if (LH_OS_SYSTEM_BACKEND STREQUAL "win")
        set(LH_OS_SYSTEM_LINK_LIBS ws2_32 iphlpapi winmm)
    elseif (LH_OS_SYSTEM_BACKEND STREQUAL "posix")
        set(LH_OS_SYSTEM_LINK_LIBS ${CMAKE_DL_LIBS})
    else ()
        set(LH_OS_SYSTEM_LINK_LIBS)
    endif ()

    if (NOT LH_OS_SYSTEM_BACKEND STREQUAL "none")
        list(APPEND LH_OS_SOURCES
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/error/capture.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/error/kind.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/timestamp.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/tick.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/name.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/concurrency.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/env.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/debug.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/memory.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/fs/path.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/fs/file.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/fs/dir.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/fs/stat.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/net.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/net/socket.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/net/interface.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/serial.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/terminal.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/str.c
        )
    endif ()
    # Mach-O and dyld are Apple-specific, not the ELF/GNU POSIX loader.
    if (APPLE)
        list(APPEND LH_OS_SOURCES
                src/lh/os/system/apple/audio.c
                src/lh/os/system/apple/shared.c
                src/lh/os/system/apple/shared/image.c)
        list(APPEND LH_OS_SYSTEM_LINK_LIBS "-framework AudioToolbox")
    else ()
        list(APPEND LH_OS_SOURCES
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/audio.c
                src/lh/os/system/${LH_OS_SYSTEM_BACKEND}/shared.c)
    endif ()
    # libasound, opened with dlopen when the first output is, as libX11 is.
    if (NOT WIN32 AND NOT APPLE)
        list(APPEND LH_OS_SOURCES src/lh/os/system/posix/alsa.c)
    endif ()
    # Unix kernel of lh/os/system/input.h: what the input driver says, apart from any
    # window system (X11 is posix/). Built wherever the posix backend is, and with it
    # lh/os/input.c, the brick over it. On Windows both come with the window backend.
    if (NOT WIN32)
        list(APPEND LH_OS_SOURCES
                src/lh/os/system/unix/input.c
                src/lh/os/input.c)
    endif ()
    if (LH_LIBRARY_OPTION_OS_WINDOW)
        list(APPEND LH_OS_SOURCES
                # The system backend: the contracts filled with the window system.
                src/lh/os/app/backend/system.c
                src/lh/os/clipboard/backend/system.c
                src/lh/os/dialog/backend/system.c
                src/lh/os/font/backend/system.c
                src/lh/os/menu/backend/system.c
                src/lh/os/window/backend/system.c
                src/lh/os/window/corner.c
        )
        if (WIN32)
            list(APPEND LH_OS_SOURCES src/lh/os/system/win/clipboard.c)
            list(APPEND LH_OS_SOURCES src/lh/os/system/win/dialog.c)
            list(APPEND LH_OS_SOURCES src/lh/os/system/win/font.c)
            list(APPEND LH_OS_SOURCES src/lh/os/system/win/menu.c)
            list(APPEND LH_OS_SOURCES src/lh/os/system/win/window.c)
            list(APPEND LH_OS_SOURCES src/lh/os/system/win/window/dib.c)
            list(APPEND LH_OS_SOURCES src/lh/os/system/win/window/icon.c)
            list(APPEND LH_OS_SOURCES src/lh/os/system/win/window/layer.c)
            list(APPEND LH_OS_SOURCES src/lh/os/system/win/key.c)
            list(APPEND LH_OS_SOURCES src/lh/os/system/win/input.c)
            list(APPEND LH_OS_SOURCES src/lh/os/input.c)
            list(APPEND LH_OS_SYSTEM_LINK_LIBS user32 gdi32 comdlg32 shell32 ole32)
        elseif (APPLE)
            # AppKit. The sources are Objective-C; nothing here is the X11 backend.
            list(APPEND LH_OS_SOURCES
                    src/lh/os/system/apple/clipboard.m
                    src/lh/os/system/apple/dialog.m
                    src/lh/os/system/apple/font.m
                    src/lh/os/system/apple/menu.m
                    src/lh/os/system/apple/window.m
            )
            set_source_files_properties(
                    src/lh/os/system/apple/clipboard.m
                    src/lh/os/system/apple/dialog.m
                    src/lh/os/system/apple/font.m
                    src/lh/os/system/apple/menu.m
                    src/lh/os/system/apple/window.m
                    PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
            list(APPEND LH_OS_SYSTEM_LINK_LIBS "-framework AppKit")
        else ()
            # Xlib, opened with dlopen when the first window is: nothing to link but
            # the loader, and no X11 headers or development package to build with.
            list(APPEND LH_OS_SOURCES
                    src/lh/os/system/posix/clipboard.c
                    src/lh/os/system/posix/dialog.c
                    src/lh/os/system/posix/font.c
                    src/lh/os/system/posix/menu.c
                    src/lh/os/system/posix/x11.c
                    src/lh/os/system/posix/window.c
                    src/lh/os/system/posix/window/shape.c
                    src/lh/os/system/posix/key.c
                    src/lh/os/system/posix/input.c
            )
            list(APPEND LH_OS_SYSTEM_LINK_LIBS ${CMAKE_DL_LIBS})
        endif ()
    endif ()
endif ()

# SQLite and its lh/sql backend (LH_LIBRARY_OPTION_SQL_SQLITE). The amalgamation
# is someone else's code: built with its own defines and without warnings.
# Kept beside its driver, in a third_party folder the checkers skip.
set(LH_SQLITE_PATH src/lh/os/sql/sqlite/third_party)
if (LH_LIBRARY_OPTION_SQL_SQLITE)
    list(APPEND LH_OS_SOURCES
            src/lh/os/sql/sqlite.c
            ${LH_SQLITE_PATH}/sqlite3.c
    )
    set_source_files_properties(${LH_SQLITE_PATH}/sqlite3.c PROPERTIES
            COMPILE_DEFINITIONS "SQLITE_OMIT_LOAD_EXTENSION;SQLITE_THREADSAFE=1"
            COMPILE_OPTIONS "$<IF:$<C_COMPILER_ID:MSVC>,/w,-w>"
    )
endif ()

# The web host (LH_LIBRARY_OPTION_WEB): HTTP and WebSocket over the OS's sockets.
if (LH_LIBRARY_OPTION_WEB AND NOT LH_LIBRARY_OPTION_COMPRESS)
    message(FATAL_ERROR "LH_LIBRARY_OPTION_WEB needs LH_LIBRARY_OPTION_COMPRESS: the web host serves gzip")
endif ()
if (LH_LIBRARY_OPTION_WEB AND LH_LIBRARY_OPTION_OS)
    list(APPEND LH_OS_SOURCES
            src/lh/os/web/host.c
            src/lh/os/web/host/deadline.c
            src/lh/os/web/host/gzip/workspace.c
            src/lh/os/web/host/client.c
            src/lh/os/web/host/frame.c
            src/lh/os/web/host/hooks.c
            src/lh/os/web/host/stream.c
            src/lh/os/web/host/gate.c
            src/lh/os/web/host/tap.c
            src/lh/os/web/host/finish.c
            src/lh/os/web/host/pipe.c
            src/lh/os/web/host/conn.c
            src/lh/os/web/app.c
            src/lh/os/web/app/route.c
            src/lh/os/web/app/stream/route.c
    )
endif ()

lh_add_library(lh_os ${LH_OS_SOURCES})
target_link_libraries(lh_os PUBLIC lh_rail lh_net lh_data lh_draw lh_core)

# The system libraries of the backend.
if (LH_LIBRARY_OPTION_OS AND LH_OS_SYSTEM_LINK_LIBS)
    target_link_libraries(lh_os PUBLIC ${LH_OS_SYSTEM_LINK_LIBS})
endif ()
if (LH_OS_NEEDS_THREADS)
    target_link_libraries(lh_os PUBLIC Threads::Threads)
endif ()

if (LH_LIBRARY_OPTION_SQL_SQLITE)
    target_include_directories(lh_os PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/${LH_SQLITE_PATH}")
endif ()

lh_component_tests(os)
