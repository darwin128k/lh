# -----------------------------------------------------------------------------
# lh — what a component's CMakeLists.txt starts with
#
#   lh_require(<component...>)       — the components it stands on, from this tree.
#   lh_component_tests(<component>)  — its tests, when it is built on its own.
#
# A component is a project: `cmake -S components/draw -B build-draw` builds lh_draw,
# what it stands on and its tests, and nothing else of lh.
# -----------------------------------------------------------------------------
if (NOT DEFINED LH_ROOT)
    include("${CMAKE_CURRENT_LIST_DIR}/common.cmake")
endif ()

function(lh_require)
    foreach (component IN LISTS ARGN)
        if (NOT TARGET lh_${component})
            add_subdirectory("${LH_ROOT}/components/${component}"
                    "${LH_BINARY_DIR}/components/${component}")
        endif ()
    endforeach ()
endfunction()

# A macro: enable_testing() must be in effect in the top directory.
macro(lh_component_tests component)
    if (LH_BUILD_TESTS AND CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
        enable_testing()
        set(LH_TEST_COMPONENTS ${component})
        add_subdirectory("${LH_ROOT}/test" "${LH_BINARY_DIR}/test")
    endif ()
endmacro()
