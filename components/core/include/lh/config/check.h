/**
 * @file check.h
 * @brief Compile-time validation of LH configuration values.
 *
 * Included by <lh/config.h> after its option definitions. Invalid values,
 * required missing definitions, and incompatible option combinations are
 * rejected here for both generated and manually maintained configurations.
 */

#ifndef LH_CONFIG_CHECK_H
#define LH_CONFIG_CHECK_H

#include <lh/core/compiler/arch.h>
#include <lh/core/compiler/os.h>

/* ── Required definitions and binary (0/1) options ────────────────────────── */

/* lh_crypto_rijndael_t's layout depends on LH_LIBRARY_OPTION_SIMD_HAVE_AESNI,
   so a manual lh/config.h that omits it would otherwise read it silently as 0. */
#ifndef LH_LIBRARY_OPTION_SIMD_HAVE_AESNI
#    error                                                                                         \
        "lh/config.h does not define LH_LIBRARY_OPTION_SIMD_HAVE_AESNI (0 or 1); lh_crypto_rijndael_t's layout depends on it"
#elif LH_LIBRARY_OPTION_SIMD_HAVE_AESNI != 0 && LH_LIBRARY_OPTION_SIMD_HAVE_AESNI != 1
#    error "LH_LIBRARY_OPTION_SIMD_HAVE_AESNI must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_SIMD_HAVE_SSE2) && LH_LIBRARY_OPTION_SIMD_HAVE_SSE2 != 0 &&          \
    LH_LIBRARY_OPTION_SIMD_HAVE_SSE2 != 1
#    error "LH_LIBRARY_OPTION_SIMD_HAVE_SSE2 must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_SIMD_HAVE_SSSE3) && LH_LIBRARY_OPTION_SIMD_HAVE_SSSE3 != 0 &&        \
    LH_LIBRARY_OPTION_SIMD_HAVE_SSSE3 != 1
#    error "LH_LIBRARY_OPTION_SIMD_HAVE_SSSE3 must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_SIMD_HAVE_AVX2) && LH_LIBRARY_OPTION_SIMD_HAVE_AVX2 != 0 &&          \
    LH_LIBRARY_OPTION_SIMD_HAVE_AVX2 != 1
#    error "LH_LIBRARY_OPTION_SIMD_HAVE_AVX2 must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_THREAD_LOCAL) && LH_LIBRARY_OPTION_THREAD_LOCAL != 0 &&              \
    LH_LIBRARY_OPTION_THREAD_LOCAL != 1
#    error "LH_LIBRARY_OPTION_THREAD_LOCAL must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_OS) && LH_LIBRARY_OPTION_OS != 0 && LH_LIBRARY_OPTION_OS != 1
#    error "LH_LIBRARY_OPTION_OS must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_OS_WERROR) && LH_LIBRARY_OPTION_OS_WERROR != 0 &&                    \
    LH_LIBRARY_OPTION_OS_WERROR != 1
#    error "LH_LIBRARY_OPTION_OS_WERROR must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_OS_WINDOW) && LH_LIBRARY_OPTION_OS_WINDOW != 0 &&                    \
    LH_LIBRARY_OPTION_OS_WINDOW != 1
#    error "LH_LIBRARY_OPTION_OS_WINDOW must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_ALLOCATOR_INIT_ALLOCATED) &&                                  \
    LH_LIBRARY_OPTION_MEMORY_ALLOCATOR_INIT_ALLOCATED != 0 &&                                      \
    LH_LIBRARY_OPTION_MEMORY_ALLOCATOR_INIT_ALLOCATED != 1
#    error "LH_LIBRARY_OPTION_MEMORY_ALLOCATOR_INIT_ALLOCATED must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_SQL_SQLITE) && LH_LIBRARY_OPTION_SQL_SQLITE != 0 &&                  \
    LH_LIBRARY_OPTION_SQL_SQLITE != 1
#    error "LH_LIBRARY_OPTION_SQL_SQLITE must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_COMPRESS) && LH_LIBRARY_OPTION_COMPRESS != 0 &&                      \
    LH_LIBRARY_OPTION_COMPRESS != 1
#    error "LH_LIBRARY_OPTION_COMPRESS must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_JS) && LH_LIBRARY_OPTION_JS != 0 && LH_LIBRARY_OPTION_JS != 1
#    error "LH_LIBRARY_OPTION_JS must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_WEB) && LH_LIBRARY_OPTION_WEB != 0 && LH_LIBRARY_OPTION_WEB != 1
#    error "LH_LIBRARY_OPTION_WEB must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_STR_CASE_MAP_USE_TABLE) &&                                           \
    LH_LIBRARY_OPTION_STR_CASE_MAP_USE_TABLE != 0 && LH_LIBRARY_OPTION_STR_CASE_MAP_USE_TABLE != 1
#    error "LH_LIBRARY_OPTION_STR_CASE_MAP_USE_TABLE must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_WSTR_CASE_MAP_USE_TABLE) &&                                          \
    LH_LIBRARY_OPTION_WSTR_CASE_MAP_USE_TABLE != 0 &&                                              \
    LH_LIBRARY_OPTION_WSTR_CASE_MAP_USE_TABLE != 1
#    error "LH_LIBRARY_OPTION_WSTR_CASE_MAP_USE_TABLE must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_HAVE_FAST_DATA_SECTION) &&                                           \
    LH_LIBRARY_OPTION_HAVE_FAST_DATA_SECTION != 0 && LH_LIBRARY_OPTION_HAVE_FAST_DATA_SECTION != 1
#    error "LH_LIBRARY_OPTION_HAVE_FAST_DATA_SECTION must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_STD_BACKEND_LIBC) &&                                          \
    LH_LIBRARY_OPTION_MEMORY_STD_BACKEND_LIBC != 0 &&                                              \
    LH_LIBRARY_OPTION_MEMORY_STD_BACKEND_LIBC != 1
#    error "LH_LIBRARY_OPTION_MEMORY_STD_BACKEND_LIBC must be 0 or 1"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_STD_USE_ERMS) &&                                              \
    LH_LIBRARY_OPTION_MEMORY_STD_USE_ERMS != 0 && LH_LIBRARY_OPTION_MEMORY_STD_USE_ERMS != 1
#    error "LH_LIBRARY_OPTION_MEMORY_STD_USE_ERMS must be 0 or 1"
#endif

/* ── Enumerated options and required combinations ─────────────────────────── */

#if defined(LH_LIBRARY_OPTION_RUNTIME_CHECK_REPORT) &&                                             \
    (LH_LIBRARY_OPTION_RUNTIME_CHECK_REPORT < 0 || LH_LIBRARY_OPTION_RUNTIME_CHECK_REPORT > 2)
#    error "LH_LIBRARY_OPTION_RUNTIME_CHECK_REPORT must be 0 (NONE), 1 (LOCATION), or 2 (FULL)"
#endif

#if defined(LH_LIBRARY_OPTION_ATOMIC) && LH_LIBRARY_OPTION_ATOMIC != 0 &&                          \
    LH_LIBRARY_OPTION_ATOMIC != 1
#    error "LH_LIBRARY_OPTION_ATOMIC must be 0 (COMPILER) or 1 (CRITICAL)"
#endif

#if defined(LH_LIBRARY_OPTION_OS_WINDOW) && LH_LIBRARY_OPTION_OS_WINDOW && !LH_LIBRARY_OPTION_OS
#    error "LH_LIBRARY_OPTION_OS_WINDOW requires LH_LIBRARY_OPTION_OS"
#endif

#if defined(LH_LIBRARY_OPTION_WEB) && LH_LIBRARY_OPTION_WEB &&                                     \
    defined(LH_LIBRARY_OPTION_COMPRESS) && !LH_LIBRARY_OPTION_COMPRESS
#    error "LH_LIBRARY_OPTION_WEB requires LH_LIBRARY_OPTION_COMPRESS"
#endif

#if LH_LIBRARY_OPTION_OS && LH_LIBRARY_OPTION_OS_WERROR && LH_COMPILER_OS != LH_COMPILER_OS_WINDOWS
#    error "lh/os/system/posix/error/capture.c: LH_LIBRARY_OPTION_OS_WERROR is Windows-only for now"
#endif

/* ── Positive / bounded numeric options ───────────────────────────────────── */

#if defined(LH_LIBRARY_OPTION_ARRAY_INITIAL_CAPACITY) &&                                           \
    LH_LIBRARY_OPTION_ARRAY_INITIAL_CAPACITY < 1
#    error "LH_LIBRARY_OPTION_ARRAY_INITIAL_CAPACITY must be > 0"
#endif

#if defined(LH_LIBRARY_OPTION_ARRAY_GROWTH_FACTOR) && LH_LIBRARY_OPTION_ARRAY_GROWTH_FACTOR <= 1
#    error "LH_LIBRARY_OPTION_ARRAY_GROWTH_FACTOR must be > 1"
#endif

#if defined(LH_LIBRARY_OPTION_DRAW_CLIP_DEPTH) && LH_LIBRARY_OPTION_DRAW_CLIP_DEPTH < 1
#    error "LH_LIBRARY_OPTION_DRAW_CLIP_DEPTH must be > 0"
#endif

#if defined(LH_LIBRARY_OPTION_HTTP_LIMIT_BUCKET_SCALE) &&                                          \
    LH_LIBRARY_OPTION_HTTP_LIMIT_BUCKET_SCALE < 1
#    error "LH_LIBRARY_OPTION_HTTP_LIMIT_BUCKET_SCALE must be > 0"
#endif

#if defined(LH_LIBRARY_OPTION_HTTP_LIMIT_BUCKET_SCALE) &&                                          \
    LH_LIBRARY_OPTION_HTTP_LIMIT_BUCKET_SCALE % 1000 != 0
#    error "LH_LIBRARY_OPTION_HTTP_LIMIT_BUCKET_SCALE must be a multiple of 1000"
#endif

#if defined(LH_LIBRARY_OPTION_ALGORITHM_COMPARE_BLOCK) &&                                          \
    LH_LIBRARY_OPTION_ALGORITHM_COMPARE_BLOCK < 1
#    error "LH_LIBRARY_OPTION_ALGORITHM_COMPARE_BLOCK must be > 0"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_STD_SIMD_MIN_THRESHOLD) &&                                    \
    LH_LIBRARY_OPTION_MEMORY_STD_SIMD_MIN_THRESHOLD < 1
#    error "LH_LIBRARY_OPTION_MEMORY_STD_SIMD_MIN_THRESHOLD must be > 0"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_STD_SIMD_SET_THRESHOLD) &&                                    \
    LH_LIBRARY_OPTION_MEMORY_STD_SIMD_SET_THRESHOLD < 1
#    error "LH_LIBRARY_OPTION_MEMORY_STD_SIMD_SET_THRESHOLD must be > 0"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_STD_SIMD_XOR_THRESHOLD) &&                                    \
    LH_LIBRARY_OPTION_MEMORY_STD_SIMD_XOR_THRESHOLD < 1
#    error "LH_LIBRARY_OPTION_MEMORY_STD_SIMD_XOR_THRESHOLD must be > 0"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_STD_SIMD_DIRECT_DISPATCH_THRESHOLD) &&                        \
    LH_LIBRARY_OPTION_MEMORY_STD_SIMD_DIRECT_DISPATCH_THRESHOLD < 1
#    error "LH_LIBRARY_OPTION_MEMORY_STD_SIMD_DIRECT_DISPATCH_THRESHOLD must be > 0"
#endif

#if LH_LIBRARY_OPTION_MEMORY_STD_SIMD_DIRECT_DISPATCH_THRESHOLD > 512
#    error "LH_LIBRARY_OPTION_MEMORY_STD_SIMD_DIRECT_DISPATCH_THRESHOLD must be <= 512"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_STD_SIMD_STREAM_THRESHOLD) &&                                 \
    LH_LIBRARY_OPTION_MEMORY_STD_SIMD_STREAM_THRESHOLD < 1
#    error "LH_LIBRARY_OPTION_MEMORY_STD_SIMD_STREAM_THRESHOLD must be > 0"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_STD_GCC_REP_MOVSB_THRESHOLD) &&                               \
    LH_LIBRARY_OPTION_MEMORY_STD_GCC_REP_MOVSB_THRESHOLD < 1
#    error "LH_LIBRARY_OPTION_MEMORY_STD_GCC_REP_MOVSB_THRESHOLD must be > 0"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_STD_ERMS_COPY_THRESHOLD) &&                                   \
    LH_LIBRARY_OPTION_MEMORY_STD_ERMS_COPY_THRESHOLD < 1
#    error "LH_LIBRARY_OPTION_MEMORY_STD_ERMS_COPY_THRESHOLD must be > 0"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_STD_PREFETCH_TRIGGER) &&                                      \
    LH_LIBRARY_OPTION_MEMORY_STD_PREFETCH_TRIGGER < 1
#    error "LH_LIBRARY_OPTION_MEMORY_STD_PREFETCH_TRIGGER must be > 0"
#endif

#if defined(LH_LIBRARY_OPTION_MEMORY_STD_PREFETCH_DISTANCE) &&                                     \
    LH_LIBRARY_OPTION_MEMORY_STD_PREFETCH_DISTANCE < 1
#    error "LH_LIBRARY_OPTION_MEMORY_STD_PREFETCH_DISTANCE must be > 0"
#endif

/* ── Target architecture width ────────────────────────────────────────────── */

#if LH_COMPILER_ARCH != LH_COMPILER_ARCH_8 && LH_COMPILER_ARCH != LH_COMPILER_ARCH_16 &&           \
    LH_COMPILER_ARCH != LH_COMPILER_ARCH_32 && LH_COMPILER_ARCH != LH_COMPILER_ARCH_64
#    error "LH_COMPILER_ARCH must be 8, 16, 32, or 64"
#endif

#endif /* LH_CONFIG_CHECK_H */
