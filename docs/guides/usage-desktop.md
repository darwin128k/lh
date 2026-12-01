# lh in a desktop application

A desktop program on lh: a Win32 (or X11) window, its input, and work on a
timer. What the window shows is the program's: lh hands it the paint call.

Drawing is not part of lh any more: the `lh/gl/` UI model was removed on
2026-12-01 (commit 178e9b17 is the last tree with it). A program draws with its
own renderer, or with the one that replaces gl when it lands.

Overview and option matrix: [usage.md](usage.md).

---

## 1. Build

The default options suit the desktop: OS and window are on. All that is left is adding the library:

```cmake
cmake_minimum_required(VERSION 3.12)
project(my_app LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# One Windows API level for lh and the app: lh reads LH_OS_WINDOWS_VERSION (default 0x0501, XP)
# and defines WINVER / _WIN32_WINNT from it. Don't add your own WINVER definitions
# before add_subdirectory -- lh's sources would get two different values.
set(LH_OS_WINDOWS_VERSION "0x0501" CACHE STRING "Windows API level for lh and my_app")

set(LH_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/lh" CACHE PATH "Path to lh")
add_subdirectory("${LH_DIR}" "${CMAKE_BINARY_DIR}/lh" EXCLUDE_FROM_ALL)

add_executable(my_app src/main.c)
target_link_libraries(my_app PRIVATE lh)   # brings user32, gdi32, ws2_32
if (WIN32)
    target_compile_definitions(my_app PRIVATE WINVER=${LH_OS_WINDOWS_VERSION} _WIN32_WINNT=${LH_OS_WINDOWS_VERSION})
endif ()
```

Worth adding:

- **`-O2` for lh even in Debug** — a software-rendered UI at `-O0` is
  noticeably slower, and you usually debug the application, not the library:

  ```cmake
  if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
      target_compile_options(lh PRIVATE
          $<$<NOT:$<CONFIG:Release,RelWithDebInfo,MinSizeRel>>:-O2>)
  endif ()
  ```

- **No `include_directories` pointing at lh** — `target_link_libraries`
  already puts the generated `config.h` first.
- Windows exist on Win32 and X11 (libX11 is opened with `dlopen` at run time,
  so no development package is needed to build). macOS has no window backend
  yet.

---

## 2. Skeleton: app, window, loop

```c
#include <lh/os/app.h>
#include <lh/os/window.h>
#include <lh/core/util/addr.h>

int
main(void)
{
    lh_os_app_t app;
    lh_os_window_t window;
    static lh_os_app_backend_t loop;         /* the host's tables: they outlive the app */
    static lh_os_window_backend_t windows;
    static struct my_main self;      /* static: the state can be large */

    my_host_install();               /* allocator, terminate, logger: see the README */
    lh_os_app_init(lh_addr_of(app));
    lh_os_app_backend_system_init(lh_addr_of(loop));      /* the contracts below the app: */
    lh_os_window_backend_system_init(lh_addr_of(windows)); /* the system fills both        */
    lh_os_app_install_backend(lh_addr_of(app), lh_addr_of(loop), lh_null);
    lh_os_app_install_window_backend(lh_addr_of(app), lh_addr_of(windows), lh_null);
    lh_os_window_init(lh_addr_of(window));

    if (!my_main_init(lh_addr_of(self)))   /* the program's own state */
        return 1;

    lh_os_window_set_on_paint  (lh_addr_of(window), on_paint,   lh_addr_of(self));
    lh_os_window_set_on_resize (lh_addr_of(window), on_resize,  lh_addr_of(self));
    lh_os_window_set_on_close  (lh_addr_of(window), on_close,   lh_addr_of(self));
    lh_os_window_set_on_input  (lh_addr_of(window), on_input,   lh_addr_of(self));
    lh_os_window_set_on_tick   (lh_addr_of(window), on_tick,    lh_addr_of(self), 20U); /* ms */

    if (!lh_os_window_open(lh_addr_of(app), lh_addr_of(window), "My app", 980, 620))
        return 1;

    lh_os_app_run(lh_addr_of(app));   /* until lh_os_app_quit */

    lh_os_window_deinit(lh_addr_of(window));
    lh_os_app_deinit(lh_addr_of(app));
    return 0;
}

static lh_void
on_close(lh_os_window_t *window, lh_os_window_close_reason_t reason, lh_ptr context)
{
    (void)reason; (void)context;
    lh_os_app_quit(lh_os_window_get_app(window));
}
```

Lessons:

- **The main struct is `static`.** One that holds a large session (a Modbus
  poller's is ~1 MB) on the stack is an overflow, and it surfaces as an exception inside the
  window procedure — i.e. it looks like a drawing bug.
- **Set the timer before `open`** — the period is kept and armed on open.
- **`on_tick` is the only thing that comes back on a schedule.** Device
  polling and animations belong there, not in `on_paint`.
- **One pass per call.** A callback that loops "while there is work" stops
  the message pump: the window cannot paint, take a click, or be closed.
- **All input is one event type.** Every mouse, touch, pen, wheel, key, text
  and focus event is one `lh_input_event_t`; there are no per-event setters.
  The window hands each one to its sink (`lh_os_window_set_on_input`); a
  recognizer in front of it (`lh_os_window_set_recognizer`) adds the
  gestures, and the window feeds it and ticks it itself. A click is not an
  event of the window: the recognizer makes it from press and release.
