# Tests of lh_test, linked against it and what it stands on (test/CMakeLists.txt).
# lh_test judges itself here, so the other half are programs that have to fail.
lh_add_test_core(lh_test_test
        src/lh/test.cpp
        src/lh/test/cpp/case.cpp
        src/lh/test/cpp/show.cpp
        src/lh/test/filter.cpp
        src/lh/test/main.cpp
        src/lh/test/relation.cpp
        src/lh/test/run.cpp
        src/lh/test/value.cpp
)

# Every test of it fails, and broken.cmake wants exactly that.
add_executable(lh_test_broken ${LH_TEST_RUNNER} src/lh/test/cpp/broken.cpp)
set_target_properties(lh_test_broken PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${LH_BINARY_DIR}/test"
        INTERPROCEDURAL_OPTIMIZATION_RELEASE "${LH_TEST_IPO}")
target_link_libraries(lh_test_broken PRIVATE lh_test_cpp)
add_test(NAME lh_test_broken COMMAND "${CMAKE_COMMAND}"
        "-DPROGRAM=$<TARGET_FILE:lh_test_broken>"
        "-DEMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/broken.cmake")
list(APPEND LH_TEST_LISTED_SOURCES src/lh/test/cpp/broken.cpp src/lh/test/sample.c)

lh_check_test_sources()

add_executable(lh_test_sample src/lh/test/sample.c)
set_target_properties(lh_test_sample PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${LH_BINARY_DIR}/test"
        INTERPROCEDURAL_OPTIMIZATION_RELEASE "${LH_TEST_IPO}")
target_link_libraries(lh_test_sample PRIVATE lh_test)
add_test(NAME lh_test_sample COMMAND lh_test_sample sample.*)
# A failed check and an unknown name have to reach the exit code.
add_test(NAME lh_test_sample_broken COMMAND lh_test_sample broken.*)
add_test(NAME lh_test_sample_unknown COMMAND lh_test_sample no.such_test)
set_tests_properties(lh_test_sample_broken lh_test_sample_unknown PROPERTIES WILL_FAIL TRUE)
