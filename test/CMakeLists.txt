# The runner and GoogleTest, shared by the tests of every component. The tests
# themselves are in components/<component>/test; LH_TEST_COMPONENTS says whose are built.
project(lh_test)

# Paths for bundled test dependencies and test sources.
set(LH_TEST_LIB_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lib")
set(LH_TEST_SRC_PATH "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(LH_TEST_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/include")

# Test builds require the dependency already pinned by LH's submodule.
if (NOT EXISTS "${LH_TEST_LIB_PATH}/googletest/CMakeLists.txt")
    message(FATAL_ERROR
            "GoogleTest is required with LH_BUILD_TESTS=ON. "
            "Run git submodule update --init --recursive test/lib/googletest in the LH tree.")
endif ()

# Keep GoogleTest CRT consistent with this project on MSVC (/MD vs /MT).
if (MSVC)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
endif ()

# Add GoogleTest from the local submodule.
add_subdirectory(${LH_TEST_LIB_PATH}/googletest)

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
function(lh_add_test_core name)
    add_executable(${name} ${LH_TEST_RUNNER} ${ARGN})
    # All in one place, whichever component they come from.
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${LH_BINARY_DIR}/test")
    target_compile_features(${name} PRIVATE cxx_std_17)
    if (LH_TEST_IPO)
        set_property(TARGET ${name} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    endif ()
    target_include_directories(${name} PRIVATE "${LH_TEST_INCLUDE_PATH}")
    target_link_libraries(${name} PRIVATE lh_${LH_TEST_COMPONENT} gtest)
    # The runner gives rail the OS base where there is one.
    if (LH_LIBRARY_OPTION_OS AND LH_TEST_COMPONENT MATCHES "^(os|ui)$")
        target_compile_definitions(${name} PRIVATE LH_TEST_HAS_OS=1)
    endif ()
    # The bare target name (not $<TARGET_FILE:...>): CMake then runs the test through
    # CMAKE_CROSSCOMPILING_EMULATOR when there is one (cmake/toolchain/m68k-linux.cmake).
    add_test(NAME ${name} COMMAND ${name})
    set(LH_TEST_LISTED_SOURCES ${LH_TEST_LISTED_SOURCES} ${ARGN} PARENT_SCOPE)
endfunction()

# lh_check_test_sources(): every test file of the component is in a list above, or the
# build says so. A file whose option is off is the one allowed exception
# (LH_TEST_OPTION_OFF_SOURCES): it is not built here and is not run here.
function(lh_check_test_sources)
    file(GLOB_RECURSE sources CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
    if (sources)
        list(REMOVE_ITEM sources ${LH_TEST_LISTED_SOURCES} ${LH_TEST_OPTION_OFF_SOURCES} "")
    endif ()
    if (sources)
        string(REPLACE ";" "\n  " text "${sources}")
        message(FATAL_ERROR "test files that no lh_test_* of lh_${LH_TEST_COMPONENT} builds:\n  ${text}")
    endif ()
endfunction()

foreach (LH_TEST_COMPONENT IN LISTS LH_TEST_COMPONENTS)
    add_subdirectory("${LH_ROOT}/components/${LH_TEST_COMPONENT}/test" ${LH_TEST_COMPONENT})
endforeach ()
