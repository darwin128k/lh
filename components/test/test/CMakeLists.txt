# Tests of lh_test, linked against it and what it stands on (test/CMakeLists.txt).
# GoogleTest judges the pieces; the sample is a C program that runs on them alone.
lh_add_test_core(lh_test_test
        src/lh/test.cpp
        src/lh/test/filter.cpp
        src/lh/test/main.cpp
        src/lh/test/relation.cpp
        src/lh/test/run.cpp
        src/lh/test/value.cpp
)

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
