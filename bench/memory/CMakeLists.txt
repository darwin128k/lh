cmake_minimum_required(VERSION 3.13)
project(lh_memory_bench LANGUAGES C)

# Independent hosted C11 benchmark: no Google Benchmark, C++ or other component.
set(LH_BUILD_TESTS OFF CACHE BOOL "Build LH tests")
set(LH_LIBRARY_OPTION_OS OFF CACHE BOOL "Build LH operating-system layer")
include("../../cmake/component.cmake")
lh_require(core)

set(sources main.c)
if (WIN32)
    list(APPEND sources clock/win.c)
else ()
    list(APPEND sources clock/posix.c)
endif ()


add_executable(lh_memory_bench ${sources})
target_include_directories(lh_memory_bench PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(lh_memory_bench PRIVATE lh_core)
set_target_properties(lh_memory_bench PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)

set(LH_MEMORY_BENCH_REFERENCE_DIR "" CACHE PATH
    "Optional pristine LH source tree providing the original std.c for paired timings")
if (LH_MEMORY_BENCH_REFERENCE_DIR)
    set(reference_core "${LH_MEMORY_BENCH_REFERENCE_DIR}/components/core")
    if (NOT EXISTS "${reference_core}/src/lh/core/memory/std.c")
        message(FATAL_ERROR "Reference must be the original LH source tree")
    endif ()
    add_library(lh_memory_bench_reference OBJECT "${reference_core}/src/lh/core/memory/std.c")
    target_include_directories(lh_memory_bench_reference BEFORE PRIVATE "${reference_core}/src")
    target_link_libraries(lh_memory_bench_reference PRIVATE lh_core)
    # This renaming is benchmark-only: no reference symbols are part of lh_core.
    foreach(operation copy copy_words copy_mismatched fill_words copy_rev rcopy rcopy_words
            move set xor compare rcompare find rfind)
        target_compile_definitions(lh_memory_bench_reference PRIVATE
            "lh_memory_std_${operation}=lh_memory_bench_original_${operation}")
    endforeach ()
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(lh_memory_bench_reference PRIVATE -fno-semantic-interposition -fno-ipa-icf)
    endif ()
    if (LH_IPO_SUPPORTED)
        set_property(TARGET lh_memory_bench_reference PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    endif ()
    target_sources(lh_memory_bench PRIVATE reference.c $<TARGET_OBJECTS:lh_memory_bench_reference>)
else ()
    target_sources(lh_memory_bench PRIVATE reference-none.c)
endif ()
if (LH_IPO_SUPPORTED)
    set_property(TARGET lh_memory_bench PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
endif ()
