# -----------------------------------------------------------------------------
# lh — how every component of the library is built
#
#   lh_check_lto()                  — once, before the parts: sets LH_IPO_SUPPORTED
#                                     and LH_LTO_FAT.
#   lh_add_library(<name> <src...>) — a static part with lh's own compile options.
#
# The components are listed in the root CMakeLists.txt. One function builds them all, so
# an option cannot be given to one and forgotten in another.
# -----------------------------------------------------------------------------

# Link-time optimization (LH_LIBRARY_OPTION_LTO, cmake/library_options.cmake).
# Decided before test/ and bench/ are added: when an archive holds compiler
# IR, its consumers link with IPO too (clang only loads its LTO plugin under
# -flto; GCC's driver loads its own either way).
function(lh_check_lto)
    if (NOT LH_LIBRARY_OPTION_LTO MATCHES "^(OFF|ON|FAT)$")
        message(FATAL_ERROR "LH_LIBRARY_OPTION_LTO must be OFF, ON or FAT (got '${LH_LIBRARY_OPTION_LTO}')")
    endif ()
    set(LH_IPO_SUPPORTED FALSE)
    set(LH_LTO_FAT FALSE)
    if (NOT LH_LIBRARY_OPTION_LTO STREQUAL "OFF")
        include(CheckIPOSupported)
        check_ipo_supported(RESULT LH_IPO_SUPPORTED LANGUAGES C)
        if (NOT LH_IPO_SUPPORTED)
            message(STATUS "LH_LIBRARY_OPTION_LTO=${LH_LIBRARY_OPTION_LTO}: the C toolchain has no LTO; building without it.")
        endif ()
    endif ()
    if (LH_IPO_SUPPORTED AND LH_LIBRARY_OPTION_LTO STREQUAL "FAT")
        if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
            set(LH_LTO_FAT TRUE)
        elseif (CMAKE_C_COMPILER_ID MATCHES "Clang" AND NOT WIN32 AND NOT APPLE
                AND CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL 17)
            include(CheckCCompilerFlag)
            check_c_compiler_flag(-ffat-lto-objects LH_C_HAS_FAT_LTO_OBJECTS)
            set(LH_LTO_FAT ${LH_C_HAS_FAT_LTO_OBJECTS})
        endif ()
        if (LH_LTO_FAT)
            message(STATUS "LH_LIBRARY_OPTION_LTO=FAT: archive holds IR plus machine code.")
        else ()
            message(STATUS "LH_LIBRARY_OPTION_LTO=FAT: no fat LTO objects on ${CMAKE_C_COMPILER_ID} "
                    "${CMAKE_C_COMPILER_VERSION}; using ON (IR only, hosts must link with LTO).")
        endif ()
    endif ()
    set(LH_IPO_SUPPORTED ${LH_IPO_SUPPORTED} PARENT_SCOPE)
    set(LH_LTO_FAT ${LH_LTO_FAT} PARENT_SCOPE)
endfunction()

# lh is static only: it is linked into its host, never loaded as a DLL / shared
# object. Every archive lands in the build root, beside the others.
function(lh_add_library name)
    add_library(${name} STATIC ${ARGN})
    set_target_properties(${name} PROPERTIES
            ARCHIVE_OUTPUT_DIRECTORY "${LH_BINARY_DIR}"
            POSITION_INDEPENDENT_CODE ${LH_POSITION_INDEPENDENT_CODE})

    # Under -fPIC GCC treats every exported function as interposable and so never
    # inlines one, not even into its own file. lh is a static archive, nothing
    # interposes it: let the API calls between the bricks inline as without PIC
    # (Clang assumes this already).
    if (LH_POSITION_INDEPENDENT_CODE AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${name} PRIVATE -fno-semantic-interposition)
    endif ()

    # No identical code folding. lh has many one-line accessors that compile to the
    # same instructions on different types — lh_list_node_get_prev and
    # lh_memory_tree_header_get_parent both load a pointer at offset 4. GCC's IPA-ICF
    # merges such functions; GCC 11 with LTO then inlines the merged body with the
    # other type's alias set, so a list-node access reads as a tree-header access
    # that "cannot" overlap the list. In lh_memory_tree_realloc that dropped the loop
    # re-parenting the children: they kept pointing at the freed block (seen with
    # GCC 11.4 -O3 + LTO, i386; not with GCC 16). Known class of GCC bugs: PR 113907,
    # PR 106921, PR 118924. The flag is read per function at compile time, so it
    # also holds when lh is folded into a consumer's LTO link.
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${name} PRIVATE -fno-ipa-icf)
    endif ()

    # No mod/ref summaries on GCC 11, the first version that has them (IPA-modref).
    # With LTO its summary of a one-line accessor can miss what the accessor writes:
    # lh_net_ip4_socket_addr_get_ip copied the address into a caller's variable, and
    # the caller went on reading the variable as it was before the call. So
    # lh_net_ip4_socket_addr_is_less denied that 1.2.3.4:80 is less than 1.2.3.4:81
    # (seen with GCC 11.4 -O3 + LTO, x86-64; not with GCC 12.3 or 15.2, and not with
    # -flto-partition=none). The flag is per function too, as above.
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU" AND
            CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL 11 AND
            CMAKE_C_COMPILER_VERSION VERSION_LESS 12)
        target_compile_options(${name} PRIVATE -fno-ipa-modref)
    endif ()

    # Float math in SSE registers on x86, 32-bit included. GCC and Clang targeting
    # i386 compute float on the x87 stack by default: 80-bit intermediates, rounded
    # wherever a value happens to spill, so the same expression gives a different
    # last bit in lh and in its caller, and a 32-bit build differs from a 64-bit one.
    # SSE math rounds every operation to its type (FLT_EVAL_METHOD 0). PUBLIC: the
    # inline math in lh's headers compiles in the consumer. A no-op on x86-64.
    if (NOT MSVC AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" AND
            CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86|X86|i[3-6]86|AMD64|amd64|x86_64)$")
        target_compile_options(${name} PUBLIC -msse2 -mfpmath=sse)
    endif ()

    # Expose generated and public include directories to consumers.
    # The generated one comes FIRST on purpose: `#include <lh/config.h>` has to find
    # this build tree's header, not one that happens to sit in the source tree.
    target_include_directories(${name}
            PUBLIC
            ${LH_BINARY_DIR}/include
            ${CMAKE_CURRENT_SOURCE_DIR}/include
            # Private headers of the component under src/lh/, included as <lh/...>.
            PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    # Strong release optimizations (optional; Release only).
    if (LH_ENABLE_RELEASE_MAX_OPT)
        if (MSVC)
            # /GL and /LTCG come from LH_LIBRARY_OPTION_LTO, not from here.
            target_compile_options(${name} PRIVATE
                    $<$<CONFIG:Release>:/O2 /Oi /Ot /Gy>
            )
        else ()
            target_compile_options(${name} PRIVATE
                    $<$<CONFIG:Release>:-O3 -DNDEBUG -ffunction-sections -fdata-sections>
            )
            target_link_options(${name} PRIVATE
                    $<$<CONFIG:Release>:-Wl,--gc-sections>
            )
        endif ()
    endif ()

    if (LH_IPO_SUPPORTED)
        set_property(TARGET ${name} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    endif ()
    if (LH_LTO_FAT)
        # After CMake's own IPO flags (GCC gets -fno-fat-lto-objects from them),
        # so this one wins.
        target_compile_options(${name} PRIVATE $<$<CONFIG:Release>:-ffat-lto-objects>)
    endif ()
endfunction()
