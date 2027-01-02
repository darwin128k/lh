# Each public header must compile as the first include of a C translation unit.
# The configuration validator is deliberately included by lh/config.h after
# that file has supplied the option values. Test the generated config itself.
set(header_root "${LH_ROOT}/components/core/include")
file(GLOB_RECURSE headers RELATIVE "${header_root}" CONFIGURE_DEPENDS "${header_root}/*.h")
list(REMOVE_ITEM headers lh/config/check.h)
list(APPEND headers lh/config.h)

set(sources)
foreach(header IN LISTS headers)
    set(source "${CMAKE_CURRENT_BINARY_DIR}/headers/${header}.c")
    file(GENERATE OUTPUT "${source}" CONTENT
        "#include <${header}>\ntypedef int lh_test_header_translation_unit_t;\n")
    list(APPEND sources "${source}")
endforeach()

# Compile only: there is no executable or host service to supply missing types.
add_library(lh_test_core_headers OBJECT ${sources})
set_target_properties(lh_test_core_headers PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_link_libraries(lh_test_core_headers PRIVATE lh_core)
