# lh_os: the application, its windows and the operating system under them, with the SQL
# drivers and the web host, over every part but lh_ui.
set(LH_OS_SOURCES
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

if (LH_LIBRARY_OPTION_OS)
    # The OS implementation of the rail base (lh/os/rail/base.h).
    list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/rail/base.c)
    list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/fs/backend/system.c)
    list(APPEND LH_OS_SOURCES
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
    if (LH_OS_SYSTEM_BACKEND STREQUAL "win")
        set(LH_OS_SYSTEM_LINK_LIBS ws2_32 iphlpapi winmm)
    elseif (LH_OS_SYSTEM_BACKEND STREQUAL "posix")
        set(LH_OS_SYSTEM_LINK_LIBS ${CMAKE_DL_LIBS})
    else ()
        set(LH_OS_SYSTEM_LINK_LIBS)
    endif ()

    if (NOT LH_OS_SYSTEM_BACKEND STREQUAL "none")
        list(APPEND LH_OS_SOURCES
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
        list(APPEND LH_OS_SOURCES
                ${LH_LIB_SRC_PATH}/os/system/apple/audio.c
                ${LH_LIB_SRC_PATH}/os/system/apple/shared.c
                ${LH_LIB_SRC_PATH}/os/system/apple/shared/image.c)
        list(APPEND LH_OS_SYSTEM_LINK_LIBS "-framework AudioToolbox")
    else ()
        list(APPEND LH_OS_SOURCES
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/audio.c
                ${LH_LIB_SRC_PATH}/os/system/${LH_OS_SYSTEM_BACKEND}/shared.c)
    endif ()
    # libasound, opened with dlopen when the first output is, as libX11 is.
    if (NOT WIN32 AND NOT APPLE)
        list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/system/posix/alsa.c)
    endif ()
    # Unix kernel of lh/os/system/input.h: what the input driver says, apart from any
    # window system (X11 is posix/). Built wherever the posix backend is, and with it
    # lh/os/input.c, the brick over it. On Windows both come with the window backend.
    if (NOT WIN32)
        list(APPEND LH_OS_SOURCES
                ${LH_LIB_SRC_PATH}/os/system/unix/input.c
                ${LH_LIB_SRC_PATH}/os/input.c)
    endif ()
    if (LH_LIBRARY_OPTION_OS_WINDOW)
        list(APPEND LH_OS_SOURCES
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
            list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/clipboard.c)
            list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/dialog.c)
            list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/font.c)
            list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/menu.c)
            list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/window.c)
            list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/window/dib.c)
            list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/window/icon.c)
            list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/window/layer.c)
            list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/key.c)
            list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/system/win/input.c)
            list(APPEND LH_OS_SOURCES ${LH_LIB_SRC_PATH}/os/input.c)
            list(APPEND LH_OS_SYSTEM_LINK_LIBS user32 gdi32 comdlg32 shell32 ole32)
        elseif (APPLE)
            # AppKit. The sources are Objective-C; nothing here is the X11 backend.
            list(APPEND LH_OS_SOURCES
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
            list(APPEND LH_OS_SOURCES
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
    list(APPEND LH_OS_SOURCES
            ${LH_LIB_SRC_PATH}/os/sql/sqlite.c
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
    target_include_directories(lh_os PRIVATE ${LH_SQLITE_PATH})
endif ()
