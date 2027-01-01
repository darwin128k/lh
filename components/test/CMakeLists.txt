cmake_minimum_required(VERSION 3.13)
project(lh_test LANGUAGES C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/component.cmake")
lh_require(core)

# lh_test: a list of tests, the checks they make, and the run over them, over lh_core.
# No operating system and no heap: a board runs the same tests as a desktop, and the
# host gives the writer the report goes to.
lh_add_library(lh_test
        src/lh/test.c
        src/lh/test/block.c
        src/lh/test/entry.c
        src/lh/test/failure.c
        src/lh/test/filter.c
        src/lh/test/items.c
        src/lh/test/list.c
        src/lh/test/main.c
        src/lh/test/near.c
        src/lh/test/place.c
        src/lh/test/random.c
        src/lh/test/record.c
        src/lh/test/relation.c
        src/lh/test/report.c
        src/lh/test/report/text.c
        src/lh/test/run.c
        src/lh/test/string.c
        src/lh/test/summary.c
        src/lh/test/text.c
        src/lh/test/value.c
)
target_link_libraries(lh_test PUBLIC lh_core)

lh_component_tests(test)
