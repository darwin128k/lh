# Exactly one complete memory implementation. AUTO selects NASM only for a
# known hosted x86-64 target with an available assembler, otherwise pure C.
# LEGACY is an explicit comparison / compatibility selection, never an implicit fallback.
set(LH_LIBRARY_OPTION_MEMORY_KERNEL "AUTO" CACHE STRING
    "Memory kernel implementation: AUTO, C, LEGACY or X86_64_ASM (hosted NASM).")
set_property(CACHE LH_LIBRARY_OPTION_MEMORY_KERNEL PROPERTY STRINGS AUTO C LEGACY X86_64_ASM)
set(memory_backend src/lh/core/memory/std/backend)
set(memory_selection "${LH_LIBRARY_OPTION_MEMORY_KERNEL}")
include(CheckCSourceCompiles)
if (memory_selection STREQUAL "AUTO")
    set(memory_selection C)
    if (LH_LIBRARY_OPTION_MEMORY_STD_BACKEND STREQUAL "LIBC")
        set(memory_selection LEGACY) # explicit compatibility request only
    elseif (LH_LIBRARY_OPTION_OS AND NOT CMAKE_CROSSCOMPILING AND
            (WIN32 OR APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux"))
        check_c_source_compiles("
#if (!defined(__x86_64__) && !defined(_M_X64)) || (defined(__STDC_HOSTED__) && !__STDC_HOSTED__)
#error requires hosted x86-64
#endif
int main(void) { return 0; }" LH_MEMORY_STD_HOST_X86_64)
        if (LH_MEMORY_STD_HOST_X86_64)
            include(CheckLanguage)
            check_language(ASM_NASM)
            if (CMAKE_ASM_NASM_COMPILER)
                set(memory_selection X86_64_ASM)
            endif ()
        endif ()
    endif ()
endif ()
if (memory_selection STREQUAL "C")
    if (LH_LIBRARY_OPTION_MEMORY_STD_BACKEND STREQUAL "LIBC")
        message(FATAL_ERROR "C is independent of libc; select OWN or AUTO")
    endif ()
    list(APPEND LH_CORE_SOURCES "${memory_backend}/c/std.c")
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
        set_source_files_properties("${memory_backend}/c/std.c" PROPERTIES
            COMPILE_OPTIONS "-ffreestanding;-fno-builtin;-fno-tree-loop-distribute-patterns")
    elseif (CMAKE_C_COMPILER_ID MATCHES "Clang")
        set_source_files_properties("${memory_backend}/c/std.c" PROPERTIES
            COMPILE_OPTIONS "-ffreestanding;-fno-builtin")
    endif ()
elseif (memory_selection STREQUAL "LEGACY")
    list(APPEND LH_CORE_SOURCES "${memory_backend}/legacy/std.c" "${memory_backend}/legacy/copy.c")
elseif (memory_selection STREQUAL "X86_64_ASM")
    if (CMAKE_CROSSCOMPILING OR LH_LIBRARY_OPTION_MEMORY_STD_BACKEND STREQUAL "LIBC")
        message(FATAL_ERROR "X86_64_ASM requires a native hosted OWN memory build")
    endif ()
    check_c_source_compiles("
#if (!defined(__x86_64__) && !defined(_M_X64)) || (defined(__STDC_HOSTED__) && !__STDC_HOSTED__)
#error requires hosted x86-64
#endif
int main(void) { return 0; }" LH_MEMORY_STD_COPY_X86_64_HOST)
    if (NOT LH_MEMORY_STD_COPY_X86_64_HOST OR
        NOT (WIN32 OR APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux"))
        message(FATAL_ERROR "X86_64_ASM is not available for this compiler target")
    endif ()
    # Separate assembler object prevents C compiler options leaking into NASM.
    enable_language(ASM_NASM)
    add_library(lh_memory_kernel_asm OBJECT "${memory_backend}/x86/std.asm")
    list(APPEND LH_CORE_SOURCES "${memory_backend}/x86/invalid.c" $<TARGET_OBJECTS:lh_memory_kernel_asm>)
else ()
    message(FATAL_ERROR "Unknown LH_LIBRARY_OPTION_MEMORY_KERNEL")
endif ()
message(STATUS "lh: memory kernel: ${memory_selection}")
