# -----------------------------------------------------------------------------
# lh — what every component is configured with
#
# Included once, by whoever is on top: the root project, or a component built on its
# own (cmake/component.cmake). Sets the options, the generated lh/config.h, the target
# platform and the system packages, all of them seen by every component below.
#
#   LH_ROOT        — the root of the lh tree.
#   LH_BINARY_DIR  — where the archives and the generated header go.
# -----------------------------------------------------------------------------
get_filename_component(LH_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(LH_BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}")

# Project helper modules: version parsing, generated config, and feature options.
include("${CMAKE_CURRENT_LIST_DIR}/version.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/config.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/library_options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/check_simd.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/library.cmake")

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
option(LH_BUILD_TESTS "Build tests" ON)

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
# Version (read from VERSION file; substituted into lh/version.h via .in)
# ---------------------------------------------------------------------------
lh_read_version("${LH_ROOT}/VERSION"
        LH_VERSION_MAJOR LH_VERSION_MINOR LH_VERSION_PATCH)

# Generate `lh/config.h` and `lh/version.h` from the .in files in components/core/include/lh.
lh_generate_config()

# ---------------------------------------------------------------------------

if (LH_LIBRARY_OPTION_OS)
    # Kernel backend of lh_os (components/os).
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
endif ()

# Both OS workers and SQLite need the POSIX thread runtime independently. Found here,
# not in lh_os: an imported target is seen only below the directory that finds it, and
# whoever links lh_os needs it too. The same holds for the language of the AppKit files.
set(LH_OS_NEEDS_THREADS FALSE)
if (NOT WIN32 AND NOT LH_OS_SYSTEM_BACKEND STREQUAL "none" AND
    (LH_LIBRARY_OPTION_OS OR LH_LIBRARY_OPTION_SQL_SQLITE))
    find_package(Threads REQUIRED)
    set(LH_OS_NEEDS_THREADS TRUE)
endif ()
if (APPLE AND LH_LIBRARY_OPTION_OS AND LH_LIBRARY_OPTION_OS_WINDOW)
    enable_language(OBJC)
endif ()

lh_check_lto()
