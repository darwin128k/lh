# lh on a microcontroller (no OS)

A walk through the hot spots of the `H:\Projects\f4ve-bare` firmware
(STM32F407VET6 + 3.2″ ILI9341 TFT, 16-bit FSMC). Each section is one place
where the firmware touches lh: what happens there and what to repeat in your
own project.

Drawing is not part of lh any more: the `lh/gl/` UI model was removed on
2026-12-01 (commit 178e9b17 is the last tree with it). A program draws with its
own renderer, or with the one that replaces gl when it lands.

Overview and option matrix: [usage.md](usage.md).

---

## 1. Build: the firmware's `CMakeLists.txt`

Everything lh takes from libc and the OS by default is turned off **before**
`add_subdirectory`:

```cmake
if (F4VE_USE_LH)
    set(LH_BUILD_DOCS  OFF CACHE BOOL "" FORCE)
    set(LH_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(LH_BUILD_BENCH OFF CACHE BOOL "" FORCE)

    # No OS: no files, sockets or windows
    set(LH_LIBRARY_OPTION_OS        OFF CACHE BOOL "" FORCE)
    set(LH_LIBRARY_OPTION_OS_WINDOW OFF CACHE BOOL "" FORCE)

    # No TLS; lh has no C library — the host wires allocator/terminate/output itself
    set(LH_LIBRARY_OPTION_THREAD_LOCAL OFF CACHE BOOL "" FORCE)

    set(LH_LIBRARY_OPTION_LTO OFF CACHE STRING "" FORCE)
    # Bare metal: no loader to fix up .got
    set(LH_POSITION_INDEPENDENT_CODE OFF CACHE BOOL "" FORCE)

    add_subdirectory(lib/lh EXCLUDE_FROM_ALL)
    target_compile_definitions(f4ve_firmware PRIVATE F4VE_USE_LH=1)
    target_link_libraries(f4ve_firmware PRIVATE lh)
endif ()
```

Why:

- **`LH_POSITION_INDEPENDENT_CODE=OFF`** is the main trap. With PIC the
  runtime globals (writer, terminate, …) are read through `.got`, which
  nothing copies on bare metal — so they come out `NULL`. Besides the option,
  the toolchain file (`cmake/arm-none-eabi.cmake`) passes `-fno-pic -fno-pie`.
- **`LTO=OFF`** — an archive of machine code links with any
  `arm-none-eabi-gcc`, no LTO plugin required.
- **No C library in lh** — the core calls no `malloc`, `abort` or `stdout`.
  The host installs its own handlers instead (section 2).

Toolchain:

```cmake
set(CPU_FLAGS "-mcpu=cortex-m4 -mthumb -mfloat-abi=soft")
set(CMAKE_C_FLAGS_INIT "${CPU_FLAGS} -fno-pic -fno-pie -ffunction-sections -fdata-sections")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${CPU_FLAGS} -fno-pic -fno-pie -Wl,--gc-sections -specs=nano.specs -specs=nosys.specs")
```

`-ffunction-sections` + `--gc-sections` drop everything unused from lh — you
pay only for what you call.

Build:

```bat
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

---

## 2. Runtime: `src/app.c`, `src/board.c`

The core starts with no output and no fatal exit: an empty terminate handler
ends in a compiler trap. The first thing the application does is wire them:

```c
#include <lh/core/null.h>
#include <lh/core/runtime/terminate.h>
#include <lh/core/runtime/writer.h>

static void
host_terminate(lh_self_ptr self)
{
    extern void HardFault_Handler(void);
    (void)self;
    HardFault_Handler();          /* failed contract → into the debugger */
}

void
f4ve_app_run(void)
{
    lh_runtime_terminate_handler_init(lh_runtime_terminate_get_mut(), host_terminate, lh_null);
    lh_io_writer_init(lh_runtime_writer_get_mut(), f4ve_usart1_writer_cb, lh_null);
    /* ... */
}
```

Each runtime slot is one object for the whole program, filled through
`lh_runtime_<slot>_get_mut()` with the type's own `_init`: do it before the
scheduler starts other tasks, and every task (and every thread LH starts) uses
it. Every slot has the same two accessors, `_get` and `_get_mut`: allocator,
writer, reader, logger, terminate and check.

The writer is a plain `lh_io_writer_write_cb`: take a buffer, return how many
bytes were written.

```c
lh_ssize_t
f4ve_usart1_writer_cb(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
{
    const lh_byte_t *p = lh_cast_static(const lh_byte_t *, buf);
    lh_usize_t i;

    (void)self;
    for (i = 0; i < size; ++i)
    {
        if (f4ve_usart1_putc(p[i]) != 0)
        {
            return lh_cast_static(lh_ssize_t, i);
        }
    }
    return lh_cast_static(lh_ssize_t, size);
}
```

From then on `lh_runtime_writer_print("tick %u\r\n", n)` works — lh's own
printf engine, no newlib `printf`.

What else can be wired the same way:

| What | Call | When |
|---|---|---|
| Allocator | `lh_memory_allocator_init(lh_runtime_allocator_get_mut(), …)` (e.g. over `pvPortMalloc` / `vPortFree`) | `lh_array_t`, `lh_str_t`, anything that grows |
| Logger | `lh_logger_init(lh_runtime_logger_get_mut(), …)` | `lh_logger_info` and friends; the default failed-check report |
| Reader | `lh_io_reader_init(lh_runtime_reader_get_mut(), …)` | input from a UART |

The firmware installs no allocator: the UI and display run on static buffers.

---

## Checklist for a new MCU project

1. A toolchain file with `-fno-pic -fno-pie`, `-ffunction-sections`, `--gc-sections`.
2. The `set(... FORCE)` block from section 1 before `add_subdirectory(lib/lh)`.
3. Fill `lh_runtime_terminate_get_mut()` and `lh_runtime_writer_get_mut()` at the start of `main`.
4. An allocator and a logger if needed.
