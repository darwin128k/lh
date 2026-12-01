# Using lh: three targets

The same library builds for very different targets. What changes between them
is not the application code but **the set of `LH_LIBRARY_OPTION_*`** and what the
host installs: a microcontroller with no OS, or a desktop program.

| Target | Reference project | Guide |
|---|---|---|
| Microcontroller, no OS (STM32F407 + ILI9341) | `H:\Projects\f4ve-bare` | [usage-embedded.md](usage-embedded.md) |
| Desktop window (Win32, X11) | — | [usage-desktop.md](usage-desktop.md) |

---

## 1. The model

lh is bricks and contracts: the core is data, the OS layer is files, sockets,
windows and input, and whatever needs something from below states it as a table
of slots the host fills. The application code is one for every target; only the
options and the installed backends differ.

Drawing is not part of lh any more: the `lh/gl/` UI model was removed on
2026-12-01 (commit 178e9b17 is the last tree with it). A program draws with its
own renderer, or with the one that replaces gl when it lands.

---

## 2. Adding lh with CMake

lh is a static library only and is added as a subdirectory:

```cmake
# Turn off what the host does not need, BEFORE add_subdirectory
set(LH_BUILD_DOCS  OFF CACHE BOOL "" FORCE)
set(LH_BUILD_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(lib/lh EXCLUDE_FROM_ALL)
target_link_libraries(my_app PRIVATE lh)
```

The core `lh` uses no C library and has no defaults: its runtime slots start
empty. Every program — desktop or firmware — installs what lh needs (an
allocator, a terminate handler, a logger, ...) first thing in `main`; see
the README section "What the host must install before using lh".

`target_link_libraries` brings the include paths (the generated `lh/config.h`
directory comes **first**) and the system libraries of the OS layer
(`ws2_32`, `user32`, `gdi32`, `dl`). Do not add your own
`include_directories` pointing at lh — it can pick up someone else's
`config.h`.

---

## 3. Option matrix by target

| Option | MCU (f4ve-bare) | Desktop | Web |
|---|---|---|---|
| `LH_LIBRARY_OPTION_OS` | **OFF** | ON | ON (sockets) |
| `LH_LIBRARY_OPTION_OS_WINDOW` | **OFF** | ON | not needed¹ |
| `LH_LIBRARY_OPTION_WEB` | OFF | OFF | **ON** |
| `LH_LIBRARY_OPTION_THREAD_LOCAL` | **OFF** | ON | ON |
| `LH_LIBRARY_OPTION_LTO` | **OFF** | FAT (default) | FAT |
| `LH_POSITION_INDEPENDENT_CODE` | **OFF** | ON | ON |

¹ The web host (`lh/os/web/host.h`) does not need a window; a build tree that
makes the desktop and the browser program together has it on anyway.

Everything turned off in the MCU column **must be wired by the host**: the
fatal exit (`lh_runtime_terminate_get_mut`), output
(`lh_runtime_writer_get_mut`), and the allocator
(`lh_runtime_allocator_get_mut`) if anything allocates.

---

## 4. Common mistakes

| Symptom | Cause | Fix |
|---|---|---|
| On an MCU the runtime writer / terminate is `NULL`; crash on the first `print` | PIC: `.got` is never copied, globals are read through an empty table | `LH_POSITION_INDEPENDENT_CODE=OFF` and `-fno-pic -fno-pie` in the toolchain file |
| The linker wants `malloc` / `abort` / `stdout` in firmware | the firmware's own host code calls them | Install a pool / UART / reset instead; lh itself calls none of them |
| `lh_os_window_open` is undefined at link time | Platform without a window backend (macOS) | Windows exist for Win32 and X11 only |
| Window "hangs" and stops repainting | A long loop inside `on_tick` / `on_paint` | One pass per call; nothing blocking in callbacks |
| Russian / non-ASCII text cut short | `snprintf` cuts UTF-8 in the middle of a code point | Size text buffers in bytes, ×2 for Cyrillic |
