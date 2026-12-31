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

if (LH_LIBRARY_OPTION_OS)
    # Kernel backend of lh_os (src/lh/os/CMakeLists.txt).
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

# The parts, lowest first, and lh over them: the version and every part at once. A
# host links lh for everything, or only the part it needs, which brings what it
# stands on.
lh_check_lto()
add_subdirectory(src/lh/core)
add_subdirectory(src/lh/core/draw)
add_subdirectory(src/lh/core/net)
add_subdirectory(src/lh/core/web)
add_subdirectory(src/lh/rail)
add_subdirectory(src/lh/os)
add_subdirectory(src/lh/ui)
lh_add_library(${PROJECT_NAME} ${LH_LIB_SRC_PATH}/lh.c)
target_link_libraries(${PROJECT_NAME} PUBLIC lh_ui lh_os lh_rail lh_data lh_net lh_draw lh_core)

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
