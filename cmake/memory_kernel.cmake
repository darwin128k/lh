# The memory contract has exactly one selected implementation.
# ARM assembly is explicit until native performance is measured.
set(LH_LIBRARY_OPTION_MEMORY_KERNEL "AUTO" CACHE STRING
        "Memory kernel: AUTO, C, LEGACY, X86_64_ASM, ARM32_ASM or ARM64_ASM")
set_property(CACHE LH_LIBRARY_OPTION_MEMORY_KERNEL PROPERTY STRINGS
        AUTO C LEGACY X86_64_ASM ARM32_ASM ARM64_ASM)

include(CheckCSourceCompiles)
include(CheckLanguage)

# A compiler-target check, including freestanding and cross builds.
function(lh_memory_target expression result)
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    check_c_source_compiles("
#if !(${expression})
#error unsupported memory kernel target
#endif
int lh_memory_target_probe;" ${result})
endfunction()

set(memory_backend src/lh/core/memory/std/backend)
set(memory_selection "${LH_LIBRARY_OPTION_MEMORY_KERNEL}")
set(memory_gnu_asm FALSE)
if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    set(memory_gnu_asm TRUE)
endif ()

if (NOT memory_selection STREQUAL "C" AND NOT memory_selection STREQUAL "LEGACY")
    lh_memory_target("(defined(__x86_64__) || defined(_M_X64)) && (!defined(__STDC_HOSTED__) || __STDC_HOSTED__)"
            LH_MEMORY_X86_64)
    if (memory_gnu_asm)
        # ARM-state, ARMv5TE or newer: never select this on Cortex-M.
        lh_memory_target("defined(__arm__) && defined(__ARM_ARCH) && (__ARM_ARCH >= 6 || defined(__ARM_ARCH_5TE__) || defined(__ARM_ARCH_5TEJ__)) && !defined(__thumb__) && (!defined(__ARM_ARCH_PROFILE) || __ARM_ARCH_PROFILE != 'M')"
                LH_MEMORY_ARM32)
        # Advanced SIMD is used only when the hosted target supports it.
        lh_memory_target("(defined(__aarch64__) || defined(__arm64__)) && defined(__ARM_NEON) && defined(__STDC_HOSTED__) && __STDC_HOSTED__"
                LH_MEMORY_ARM64)
    endif ()
endif ()

if (memory_selection STREQUAL "AUTO")
    set(memory_selection C)
    if (LH_LIBRARY_OPTION_MEMORY_STD_BACKEND STREQUAL "LIBC")
        set(memory_selection LEGACY)
    elseif (LH_MEMORY_X86_64 AND LH_LIBRARY_OPTION_OS AND NOT CMAKE_CROSSCOMPILING
            AND (WIN32 OR APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux"))
        check_language(ASM_NASM)
        if (CMAKE_ASM_NASM_COMPILER)
            set(memory_selection X86_64_ASM)
        endif ()
    endif ()
endif ()

if (NOT memory_selection STREQUAL "LEGACY" AND LH_LIBRARY_OPTION_MEMORY_STD_BACKEND STREQUAL "LIBC")
    message(FATAL_ERROR "Select LEGACY for the explicit libc backend.")
endif ()

if (memory_selection STREQUAL "C")
    list(APPEND LH_CORE_SOURCES "${memory_backend}/c/std.c")
    # Keep freestanding memory loops out of hosted link-time optimization.
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
        set_source_files_properties("${memory_backend}/c/std.c" PROPERTIES
                COMPILE_OPTIONS "-ffreestanding;-fno-builtin;-fno-tree-loop-distribute-patterns;-fno-lto")
    elseif (CMAKE_C_COMPILER_ID MATCHES "Clang")
        set_source_files_properties("${memory_backend}/c/std.c" PROPERTIES
                COMPILE_OPTIONS "-ffreestanding;-fno-builtin;-fno-lto")
    endif ()
elseif (memory_selection STREQUAL "LEGACY")
    list(APPEND LH_CORE_SOURCES
            "${memory_backend}/legacy/std.c"
            "${memory_backend}/legacy/copy.c")
elseif (memory_selection STREQUAL "X86_64_ASM")
    if (NOT LH_MEMORY_X86_64 OR CMAKE_CROSSCOMPILING
            OR NOT (WIN32 OR APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux"))
        message(FATAL_ERROR "X86_64_ASM requires a native hosted x86-64 target.")
    endif ()
    enable_language(ASM_NASM)
    add_library(lh_memory_kernel_asm OBJECT "${memory_backend}/x86/std.asm")
    list(APPEND LH_CORE_SOURCES "${memory_backend}/invalid.c" $<TARGET_OBJECTS:lh_memory_kernel_asm>)
elseif (memory_selection STREQUAL "ARM32_ASM" OR memory_selection STREQUAL "ARM64_ASM")
    if (NOT memory_gnu_asm OR WIN32)
        message(FATAL_ERROR "ARM memory assembly requires a GNU-compatible assembler.")
    endif ()
    if (memory_selection STREQUAL "ARM32_ASM")
        if (NOT LH_MEMORY_ARM32 OR APPLE)
            message(FATAL_ERROR "ARM32_ASM requires ARM-state ARMv5TE or newer, not Cortex-M.")
        endif ()
        set(memory_asm_source "${memory_backend}/arm32/std.S")
    else ()
        if (NOT LH_MEMORY_ARM64 OR NOT (APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux"))
            message(FATAL_ERROR "ARM64_ASM requires hosted AArch64 with Advanced SIMD.")
        endif ()
        set(memory_asm_source "${memory_backend}/arm64/std.S")
    endif ()
    if (CMAKE_C_COMPILER_TARGET AND NOT CMAKE_ASM_COMPILER_TARGET)
        set(CMAKE_ASM_COMPILER_TARGET "${CMAKE_C_COMPILER_TARGET}")
    endif ()
    enable_language(ASM)
    add_library(lh_memory_kernel_asm OBJECT "${memory_asm_source}")
    list(APPEND LH_CORE_SOURCES "${memory_backend}/invalid.c" $<TARGET_OBJECTS:lh_memory_kernel_asm>)
else ()
    message(FATAL_ERROR "Unknown LH_LIBRARY_OPTION_MEMORY_KERNEL: ${memory_selection}")
endif ()

message(STATUS "lh: memory kernel: ${memory_selection}")
