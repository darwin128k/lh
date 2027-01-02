# The tests of every component and what they need from the host, in C on lh_test. The tests
# are in test/components/<component>, each at the path of its source; LH_TEST_COMPONENTS says
# whose are built.
project(lh_tests LANGUAGES C)

# Paths of the runner.
set(LH_TEST_SRC_PATH "${CMAKE_CURRENT_SOURCE_DIR}/src/lh/test")
set(LH_TEST_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/include")

# The checks and the list of tests: lh_test, which the component test holds.
lh_require(test)
find_package(Threads REQUIRED)

# lh_test_host: what a program of tests in C needs from the system: a child process for the
# checks of a death (include/lh/test/death.h), and a lock.
if (WIN32)
    set(LH_TEST_SYSTEM windows)
else ()
    set(LH_TEST_SYSTEM posix)
endif ()
add_library(lh_test_host STATIC
        src/lh/test/alloc/meter.c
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
# The tests of numbers ask the C library for the right answer; only some keep it apart.
find_library(LH_TEST_MATH_LIBRARY m)
mark_as_advanced(LH_TEST_MATH_LIBRARY)
if (UNIX AND LH_TEST_MATH_LIBRARY)
    target_link_libraries(lh_test_host PUBLIC m)
endif ()

# lh_test_host_os: what only the tests of lh_os need, made of lh_os itself.
if (LH_LIBRARY_OPTION_OS AND "os" IN_LIST LH_TEST_COMPONENTS)
    add_library(lh_test_host_os STATIC
            src/lh/test/os/deadline.c
            src/lh/test/os/fs/dir.c
            src/lh/test/os/fs/file.c
            src/lh/test/os/fs/path.c
            src/lh/test/os/loader/image.c
            src/lh/test/os/net/flags.c
            src/lh/test/os/net/head.c
            src/lh/test/os/net/loopback.c
            src/lh/test/os/net/pair.c
            src/lh/test/os/rail/dispatch.c
    )
    target_link_libraries(lh_test_host_os PUBLIC lh_test_host lh_os)
endif ()

# One executable per mechanism, not one for everything. The guard at the end of every
# component's list turns "a test file nobody runs" from a silent hole into a
# configure error: a test of math was once in the tree and in no build at all.
# The library is built with IPO (LH_IPO_SUPPORTED, cmake/library.cmake): its
# archives hold IR, so every test executable must be linked with IPO as well.
set(LH_TEST_IPO FALSE)
if (LH_IPO_SUPPORTED)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT LH_TEST_IPO_SUPPORTED LANGUAGES C)
    set(LH_TEST_IPO ${LH_TEST_IPO_SUPPORTED})
endif ()

# lh_add_test_program(<name> <sources...>): one executable of the current component, linked
# against that component and what it stands on: a component that came to need something
# above itself fails here.
#
# A source src/lh/core/array.c defines the list lh_core_array_tests; the table of the lists
# is written here.
function(lh_add_test_program name)
    set(LH_TEST_LIST_EXTERNS "")
    set(LH_TEST_LIST_NAMES "")
    foreach (source IN LISTS ARGN)
        string(REGEX REPLACE "^src/(.*)\\.c$" "\\1_tests" list "${source}")
        string(REPLACE "/" "_" list "${list}")
        string(APPEND LH_TEST_LIST_EXTERNS "extern const lh_test_list_t ${list};\n")
        string(APPEND LH_TEST_LIST_NAMES "    &${list},\n")
    endforeach ()
    configure_file("${LH_TEST_SRC_PATH}/lists.c.in" "${CMAKE_CURRENT_BINARY_DIR}/${name}.c" @ONLY)
    add_executable(${name} "${LH_TEST_SRC_PATH}/main.c" "${CMAKE_CURRENT_BINARY_DIR}/${name}.c" ${ARGN})
    # All in one place, whichever component they come from.
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${LH_BINARY_DIR}/test")
    if (LH_TEST_IPO)
        set_property(TARGET ${name} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    endif ()
    target_link_libraries(${name} PRIVATE lh_${LH_TEST_COMPONENT} lh_test_host)
    if (LH_TEST_COMPONENT STREQUAL "os" AND TARGET lh_test_host_os)
        target_link_libraries(${name} PRIVATE lh_test_host_os)
        # The runner gives rail the OS base where there is one.
        target_compile_definitions(${name} PRIVATE LH_TEST_HAS_OS=1)
    endif ()
    set(LH_TEST_LISTED_SOURCES ${LH_TEST_LISTED_SOURCES} ${ARGN} PARENT_SCOPE)
endfunction()

# lh_add_test_core(<name> <sources...>): a program whose tests have to pass, registered with
# CTest under the bare name.
function(lh_add_test_core name)
    lh_add_test_program(${name} ${ARGN})
    # The bare target name (not $<TARGET_FILE:...>): CMake then runs the test through
    # CMAKE_CROSSCOMPILING_EMULATOR when there is one (cmake/toolchain/m68k-linux.cmake).
    add_test(NAME ${name} COMMAND ${name} --trace)
    set(LH_TEST_LISTED_SOURCES ${LH_TEST_LISTED_SOURCES} PARENT_SCOPE)
endfunction()

# lh_check_test_sources(): every test file of the component is in a list above, or the
# build says so. A file whose option is off is the one allowed exception
# (LH_TEST_OPTION_OFF_SOURCES): it is not built here and is not run here.
function(lh_check_test_sources)
    file(GLOB_RECURSE sources CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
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

# A test function that its file does not list is never run, and no compiler says so.
add_test(NAME lh_test_listed COMMAND "${CMAKE_COMMAND}"
        "-DROOT=${CMAKE_CURRENT_SOURCE_DIR}/components"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/listed.cmake")
