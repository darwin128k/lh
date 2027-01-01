cmake_minimum_required(VERSION 3.13)
project(lh
        DESCRIPTION "Light Helper — portable C utility library"
        LANGUAGES C
)

option(LH_BUILD_DOCS "Build documentation" ON)
option(LH_BUILD_BENCH "Build microbenchmarks (requires the bench/lib/benchmark submodule)" OFF)

include(cmake/common.cmake)
include(cmake/component.cmake)

if (LH_BUILD_DOCS)
    add_subdirectory(docs)
endif ()

# The components, each a project of its own under components/, and lh over them: a
# name for all of them at once, with no code of its own. A host links lh for everything,
# or only the component it needs, which brings what it stands on.
set(LH_COMPONENTS core draw net data rail os ui)
lh_require(${LH_COMPONENTS})
add_library(${PROJECT_NAME} INTERFACE)
target_link_libraries(${PROJECT_NAME} INTERFACE lh_ui lh_os lh_rail lh_data lh_net lh_draw lh_core)

# lh_test is for programs that test, those of a host too. It is no part of what lh brings.
lh_require(test)

# Tests of every component.
if (LH_BUILD_TESTS)
    enable_testing()
    set(LH_TEST_COMPONENTS ${LH_COMPONENTS} test)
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
