# The runner and the checks in C++ over lh_test, shared by the tests of every component. The tests
# themselves are in test/components/<component>, as the library is in components/, where each lies at the path of its source;
# LH_TEST_COMPONENTS says whose are built.
project(lh_tests)

# Paths of the runner.
set(LH_TEST_SRC_PATH "${CMAKE_CURRENT_SOURCE_DIR}/src/lh/test")
set(LH_TEST_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/include")

# The checks and the list of tests: lh_test, which the component test holds.
lh_require(test)

# lh_test_cpp: TEST, EXPECT_EQ and the others (include/lh/test/cpp.h). Hosted C++, unlike
# lh_test itself.
set(LH_TEST_CPP_SOURCES
        src/lh/test/cpp/compare.cpp
        src/lh/test/cpp/death.cpp
        src/lh/test/cpp/failure.cpp
        src/lh/test/cpp/registry.cpp
)
if (WIN32)
    list(APPEND LH_TEST_CPP_SOURCES src/lh/test/cpp/death/windows.cpp)
else ()
    list(APPEND LH_TEST_CPP_SOURCES src/lh/test/cpp/death/posix.cpp)
endif ()
add_library(lh_test_cpp STATIC ${LH_TEST_CPP_SOURCES})
target_compile_features(lh_test_cpp PUBLIC cxx_std_17)
target_include_directories(lh_test_cpp PUBLIC "${LH_TEST_INCLUDE_PATH}")
find_package(Threads REQUIRED)
target_link_libraries(lh_test_cpp PUBLIC lh_test Threads::Threads)

# lh_test_host: what a program of tests in C needs from the system: a child process for the
# checks of a death (include/lh/test/death.h), and a lock.
if (WIN32)
    set(LH_TEST_SYSTEM windows)
else ()
    set(LH_TEST_SYSTEM posix)
endif ()
add_library(lh_test_host STATIC
        src/lh/test/alloc/counter.c
        src/lh/test/buffer.c
        src/lh/test/core/zip/archive.c
        src/lh/test/death.c
        src/lh/test/death/${LH_TEST_SYSTEM}.c
        src/lh/test/lock/${LH_TEST_SYSTEM}.c
        src/lh/test/pages/${LH_TEST_SYSTEM}.c
        src/lh/test/thread.c
        src/lh/test/thread/${LH_TEST_SYSTEM}.c
)
target_compile_features(lh_test_host PUBLIC c_std_11)
target_include_directories(lh_test_host PUBLIC "${LH_TEST_INCLUDE_PATH}")
target_link_libraries(lh_test_host PUBLIC lh_test Threads::Threads)

# One executable per mechanism, not one for everything. The guard at the end of every
# component's list turns "a test file nobody runs" from a silent hole into a
# configure error: math/rescale.cpp was once in the tree and in no build at all.
set(LH_TEST_RUNNER ${LH_TEST_SRC_PATH}/main.cpp)

# The library is built with IPO (LH_IPO_SUPPORTED, cmake/library.cmake): its
# archives hold IR, so every test executable must be linked with IPO as well.
set(LH_TEST_IPO FALSE)
if (LH_IPO_SUPPORTED)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT LH_TEST_IPO_SUPPORTED LANGUAGES CXX)
    set(LH_TEST_IPO ${LH_TEST_IPO_SUPPORTED})
endif ()

# lh_add_test_core(<name> <sources...>): one executable of the current component, linked
# against that component and what it stands on: a component that came to need something
# above itself fails here. Registered with CTest under the bare name.
#
# A source src/lh/core/array.c in C defines the list lh_core_array_tests; the table of the
# lists is written here. A program is in one language: C, or still C++ over lh_test_cpp.
function(lh_add_test_core name)
    set(language "${ARGV1}")
    if (language MATCHES "\\.c$")
        set(LH_TEST_LIST_EXTERNS "")
        set(LH_TEST_LIST_NAMES "")
        foreach (source IN LISTS ARGN)
            string(REGEX REPLACE "^src/(.*)\\.c$" "\\1_tests" list "${source}")
            string(REPLACE "/" "_" list "${list}")
            string(APPEND LH_TEST_LIST_EXTERNS "extern const lh_test_list_t ${list};\n")
            string(APPEND LH_TEST_LIST_NAMES "    &${list},\n")
        endforeach ()
        configure_file("${LH_TEST_SRC_PATH}/lists.c.in" "${CMAKE_CURRENT_BINARY_DIR}/${name}.c" @ONLY)
        set(runner "${LH_TEST_SRC_PATH}/main.c" "${CMAKE_CURRENT_BINARY_DIR}/${name}.c")
        set(library lh_test_host)
    else ()
        set(runner "${LH_TEST_RUNNER}")
        set(library lh_test_cpp)
    endif ()
    add_executable(${name} ${runner} ${ARGN})
    # All in one place, whichever component they come from.
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${LH_BINARY_DIR}/test")
    target_compile_features(${name} PRIVATE cxx_std_17)
    if (LH_TEST_IPO)
        set_property(TARGET ${name} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    endif ()
    target_link_libraries(${name} PRIVATE lh_${LH_TEST_COMPONENT} ${library})
    # The runner gives rail the OS base where there is one.
    if (LH_LIBRARY_OPTION_OS AND LH_TEST_COMPONENT STREQUAL "os")
        target_compile_definitions(${name} PRIVATE LH_TEST_HAS_OS=1)
    endif ()
    # The bare target name (not $<TARGET_FILE:...>): CMake then runs the test through
    # CMAKE_CROSSCOMPILING_EMULATOR when there is one (cmake/toolchain/m68k-linux.cmake).
    add_test(NAME ${name} COMMAND ${name} --trace)
    set(LH_TEST_LISTED_SOURCES ${LH_TEST_LISTED_SOURCES} ${ARGN} PARENT_SCOPE)
endfunction()

# lh_check_test_sources(): every test file of the component is in a list above, or the
# build says so. A file whose option is off is the one allowed exception
# (LH_TEST_OPTION_OFF_SOURCES): it is not built here and is not run here.
function(lh_check_test_sources)
    file(GLOB_RECURSE sources CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c" "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
    if (sources)
        list(REMOVE_ITEM sources ${LH_TEST_LISTED_SOURCES} ${LH_TEST_OPTION_OFF_SOURCES} "")
    endif ()
    if (sources)
        string(REPLACE ";" "\n  " text "${sources}")
        message(FATAL_ERROR "test files that no lh_test_* of lh_${LH_TEST_COMPONENT} builds:\n  ${text}")
    endif ()
endfunction()

foreach (LH_TEST_COMPONENT IN LISTS LH_TEST_COMPONENTS)
    add_subdirectory(components/${LH_TEST_COMPONENT})
endforeach ()
