/**
 * @file main.c
 * @brief Hosted C11 memory kernel timings, recorded as CSV.
 *
 * The same source and case matrix are used for each CMake-selected kernel.
 * The libc comparisons are independent hosted references, not library
 * dependencies. Timed entries are called through a volatile function pointer
 * so the compiler cannot fold the loop into one operation.
 */

#include "backend.h"
#include "clock.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

enum
{
    LH_MEMORY_BENCH_ROUNDS = 7,
    LH_MEMORY_BENCH_ALIGN = 64,
    LH_MEMORY_BENCH_ARENA = 32 * 1024 * 1024,
    LH_MEMORY_BENCH_BYTES = 64 * 1024 * 1024,
    LH_MEMORY_BENCH_MIN_CALLS = 8192,
    LH_MEMORY_BENCH_MAX_CALLS = 1048576,
    LH_MEMORY_BENCH_VERIFY_BYTES = 1088
};

static volatile unsigned lh_memory_bench_sink;
static const char *lh_memory_bench_filter_operation;
static size_t lh_memory_bench_filter_size;
static int lh_memory_bench_filter_matched;
static const unsigned char lh_memory_bench_needle[4] = {0xA5, 0xA5, 0xA5, 0xA5};

/* Hosted reference wrappers give the same result as LH in the measured case. */
lh_ptr
lh_memory_bench_libc_copy(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    memcpy(dst, src, (size_t)n);
    return (unsigned char *)dst + n;
}

lh_ptr
lh_memory_bench_move(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)src;
    return lh_memory_std_move((unsigned char *)dst + 1u, dst, n);
}

lh_ptr
lh_memory_bench_libc_move(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)src;
    memmove((unsigned char *)dst + 1u, dst, (size_t)n);
    return (unsigned char *)dst + 1u + n;
}

lh_ptr
lh_memory_bench_set(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)src;
    return lh_memory_std_set(dst, 0xA5, n);
}

lh_ptr
lh_memory_bench_libc_set(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)src;
    memset(dst, 0xA5, (size_t)n);
    return (unsigned char *)dst + n;
}

lh_ptr
lh_memory_bench_compare(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    return (lh_ptr)lh_memory_std_compare(dst, src, n);
}

lh_ptr
lh_memory_bench_libc_compare(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    /* Only the equal-buffer case is measured: memcmp does not return a mismatch pointer. */
    return memcmp(dst, src, (size_t)n) == 0 ? NULL : dst;
}

lh_ptr
lh_memory_bench_find(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)dst;
    return (lh_ptr)lh_memory_std_find(src, n, (lh_ptr)lh_memory_bench_needle, 1);
}

lh_ptr
lh_memory_bench_libc_find(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)dst;
    return memchr(src, lh_memory_bench_needle[0], (size_t)n);
}

lh_ptr
lh_memory_bench_find_sequence(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)dst;
    return (lh_ptr)lh_memory_std_find(src, n, (lh_ptr)lh_memory_bench_needle,
                                      sizeof(lh_memory_bench_needle));
}

lh_ptr
lh_memory_bench_rfind_sequence(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    (void)dst;
    return (lh_ptr)lh_memory_std_rfind(src, n, (lh_ptr)lh_memory_bench_needle,
                                       sizeof(lh_memory_bench_needle));
}

/**
 * @brief Check copy sizes, alignments, returned pointer and untouched bytes.
 * @param copy Measured implementation.
 * @return Nonzero on exact agreement with a hosted independent reference.
 */
int
lh_memory_bench_verify(lh_memory_bench_copy_cb copy)
{
    unsigned char src[LH_MEMORY_BENCH_VERIFY_BYTES];
    unsigned char dst[LH_MEMORY_BENCH_VERIFY_BYTES];
    unsigned char expected[LH_MEMORY_BENCH_VERIFY_BYTES];
    for (size_t i = 0; i < sizeof(src); ++i)
    {
        src[i] = (unsigned char)(i * 37u + 13u);
    }
    for (size_t n = 0; n <= 1024; ++n)
    {
        for (size_t offset = 0; offset < 32; ++offset)
        {
            memset(dst, 0xA5, sizeof(dst));
            memset(expected, 0xA5, sizeof(expected));
            memcpy(expected + offset, src + (31u - offset), n);
            if (copy(dst + offset, src + (31u - offset), (lh_usize_t)n) != dst + offset + n ||
                memcmp(dst, expected, sizeof(dst)) != 0)
            {
                return 0;
            }
        }
    }
    return 1;
}

/**
 * @brief Time a fixed batch with a warmed or rotating working set.
 * @return Nanoseconds per call or negative on failure.
 */
double
lh_memory_bench_measure(lh_memory_bench_copy_cb operation, enum lh_memory_bench_kind kind,
                        unsigned char *dst, unsigned char *src, size_t n, size_t offset,
                        int streaming, size_t calls)
{
    lh_memory_bench_copy_cb volatile entry = operation;
    size_t stride =
        streaming ? (n + LH_MEMORY_BENCH_ALIGN - 1u) & ~(size_t)(LH_MEMORY_BENCH_ALIGN - 1u) : 0u;
    /* Initialization is outside timing. An overlapping move needs one extra byte. */
    size_t span = streaming ? LH_MEMORY_BENCH_ARENA - offset : n + 1u;
    memset(dst + offset, 0xC5, span);
    if (kind == bench_compare)
    {
        memcpy(dst + offset, src, span);
    }
    if (kind >= bench_find)
    {
        memset(src, 0xC5, span);
        size_t width = kind == bench_find ? 1u : sizeof(lh_memory_bench_needle);
        for (size_t pos = 0; pos + n + offset + 1u <= LH_MEMORY_BENCH_ARENA;)
        {
            size_t hit = kind == bench_rfind_sequence ? pos : pos + n - width;
            memset(src + hit, 0xA5, width);
            if (!stride)
            {
                break;
            }
            pos += stride;
        }
    }
    lh_ptr warm = entry(dst + offset, src, (lh_usize_t)n);
    if ((kind == bench_compare && warm != NULL) || (kind == bench_find && warm != src + n - 1u) ||
        (kind == bench_find_sequence && warm != src + n - sizeof(lh_memory_bench_needle)) ||
        (kind == bench_rfind_sequence && warm != src))
    {
        fprintf(stderr, "incorrect result before timing operation %d, size %zu\n", kind, n);
        return -1.0;
    }
    double start = lh_memory_bench_clock();
    size_t position = 0;
    for (size_t i = 0; i < calls; ++i)
    {
        (void)entry(dst + position + offset, src + position, (lh_usize_t)n);
        position += stride;
        if (position + n + offset + 1u > LH_MEMORY_BENCH_ARENA)
        {
            position = 0;
        }
    }
    double end = lh_memory_bench_clock();
    lh_memory_bench_sink ^= dst[offset];
    return start < 0.0 || end <= start ? -1.0 : (end - start) * 1.0e9 / (double)calls;
}

/** @brief Return the median of seven timings, sorting the writable array. */
double
lh_memory_bench_median(double *values)
{
    for (size_t i = 1; i < LH_MEMORY_BENCH_ROUNDS; ++i)
    {
        double value = values[i];
        size_t j = i;
        while (j && values[j - 1u] > value)
        {
            values[j] = values[j - 1u];
            --j;
        }
        values[j] = value;
    }
    return values[LH_MEMORY_BENCH_ROUNDS / 2];
}

/**
 * @brief Run every size, alignment and working-set case for an operation.
 * @return Nonzero on success.
 */
int
lh_memory_bench_matrix(const char *name, enum lh_memory_bench_kind kind,
                       lh_memory_bench_copy_cb operation, lh_memory_bench_copy_cb reference,
                       unsigned char *dst, unsigned char *src, int quick)
{
    if (lh_memory_bench_filter_operation && strcmp(name, lh_memory_bench_filter_operation) != 0)
    {
        return 1;
    }
    static const size_t sizes[] = {1,   4,   8,   15,  16,   31,   32,    63,    64,      127,
                                   128, 255, 256, 512, 1024, 4096, 16384, 65536, 1048576, 8388608};
    lh_memory_bench_copy_cb entries[3] = {operation};
    const char *names[3] = {"lh"};
    size_t count = 1U;
    if (reference)
    {
        entries[count] = reference;
        names[count++] = "libc";
    }
    lh_memory_bench_copy_cb original = lh_memory_bench_original(kind);
    if (original)
    {
        entries[count] = original;
        names[count++] = "original";
    }
    for (size_t size_index = 0; size_index < sizeof(sizes) / sizeof(sizes[0]); ++size_index)
    {
        size_t n = sizes[size_index];
        if (lh_memory_bench_filter_size && n != lh_memory_bench_filter_size)
        {
            continue;
        }
        if (quick && n != 64u && n != 512u && n != 4096u && n != 65536u)
        {
            continue;
        }
        if (kind >= bench_find_sequence && n < sizeof(lh_memory_bench_needle))
        {
            continue;
        }
        lh_memory_bench_filter_matched = 1;
        size_t calls = LH_MEMORY_BENCH_BYTES / n;
        if (calls < LH_MEMORY_BENCH_MIN_CALLS)
        {
            calls = LH_MEMORY_BENCH_MIN_CALLS;
        }
        if (calls > LH_MEMORY_BENCH_MAX_CALLS)
        {
            calls = LH_MEMORY_BENCH_MAX_CALLS;
        }
        if (n >= 4096)
        {
            calls = LH_MEMORY_BENCH_BYTES / n;
        }
        if (quick)
        {
            calls = calls / 64u + 1u;
        }
        for (size_t offset = 0; offset <= 1u; ++offset)
        {
            for (int streaming = 0; streaming <= (!quick && n >= 4096); ++streaming)
            {
                double values[3][LH_MEMORY_BENCH_ROUNDS];
                for (size_t round = 0; round < LH_MEMORY_BENCH_ROUNDS; ++round)
                {
                    for (size_t slot = 0; slot < count; ++slot)
                    {
                        size_t i = (round + slot) % count;
                        values[i][round] = lh_memory_bench_measure(entries[i], kind, dst, src, n,
                                                                   offset, streaming, calls);
                        if (values[i][round] <= 0.0)
                        {
                            return 0;
                        }
                    }
                }
                for (size_t i = 0; i < count; ++i)
                {
                    double median = lh_memory_bench_median(values[i]);
                    printf("%s,%zu,%zu,%s,%s,%.3f,%.3f,%.3f,%.3f\n", name, n, offset,
                           streaming ? "rotating" : "hot", names[i], median,
                           (double)n / median * (1.0e9 / 1073741824.0), values[i][0],
                           values[i][LH_MEMORY_BENCH_ROUNDS - 1]);
                }
            }
        }
    }
    return 1;
}

int
main(int argc, char **argv)
{
    int quick = argc == 2 && strcmp(argv[1], "--quick") == 0;
    if (argc == 4 && strcmp(argv[1], "--case") == 0)
    {
        char *end;
        unsigned long long size = strtoull(argv[3], &end, 10);
        if (end == argv[3] || *end != '\0' || argv[3][0] == '-' || size == 0 || size > SIZE_MAX)
        {
            fprintf(stderr, "invalid case size\n");
            return EXIT_FAILURE;
        }
        lh_memory_bench_filter_operation = argv[2];
        lh_memory_bench_filter_size = (size_t)size;
    }
    else if (argc != 1 && !quick)
    {
        fprintf(stderr, "usage: lh_memory_bench [--quick | --case OPERATION BYTES]\n");
        return EXIT_FAILURE;
    }
    if (!lh_memory_bench_verify(lh_memory_std_copy))
    {
        fprintf(stderr, "copy verification failed\n");
        return EXIT_FAILURE;
    }
    unsigned char *allocation_src = malloc(LH_MEMORY_BENCH_ARENA + LH_MEMORY_BENCH_ALIGN);
    unsigned char *allocation_dst = malloc(LH_MEMORY_BENCH_ARENA + LH_MEMORY_BENCH_ALIGN);
    if (!allocation_src || !allocation_dst)
    {
        free(allocation_src);
        free(allocation_dst);
        return EXIT_FAILURE;
    }
    unsigned char *src =
        (unsigned char *)(((uintptr_t)allocation_src + LH_MEMORY_BENCH_ALIGN - 1u) &
                          ~(uintptr_t)(LH_MEMORY_BENCH_ALIGN - 1u));
    unsigned char *dst =
        (unsigned char *)(((uintptr_t)allocation_dst + LH_MEMORY_BENCH_ALIGN - 1u) &
                          ~(uintptr_t)(LH_MEMORY_BENCH_ALIGN - 1u));
    for (size_t i = 0; i < LH_MEMORY_BENCH_ARENA; ++i)
    {
        src[i] = (unsigned char)(i * 37u + 13u);
    }
    puts("operation,bytes,dst_offset,working_set,implementation,ns_per_call,gib_per_second,min_ns,"
         "max_ns");
    int ok = lh_memory_bench_matrix("copy", bench_copy, lh_memory_std_copy,
                                    lh_memory_bench_libc_copy, dst, src, quick) &&
             lh_memory_bench_matrix("move_backward_overlap", bench_move, lh_memory_bench_move,
                                    lh_memory_bench_libc_move, dst, src, quick) &&
             lh_memory_bench_matrix("set", bench_set, lh_memory_bench_set, lh_memory_bench_libc_set,
                                    dst, src, quick) &&
             lh_memory_bench_matrix("compare_equal", bench_compare, lh_memory_bench_compare,
                                    lh_memory_bench_libc_compare, dst, src, quick) &&
             lh_memory_bench_matrix("find_byte_end", bench_find, lh_memory_bench_find,
                                    lh_memory_bench_libc_find, dst, src, quick) &&
             lh_memory_bench_matrix("find_sequence_end", bench_find_sequence,
                                    lh_memory_bench_find_sequence, NULL, dst, src, quick) &&
             lh_memory_bench_matrix("rfind_sequence_start", bench_rfind_sequence,
                                    lh_memory_bench_rfind_sequence, NULL, dst, src, quick);
    free(allocation_src);
    free(allocation_dst);
    if (!lh_memory_bench_filter_matched)
    {
        fprintf(stderr, "no matching benchmark case\n");
        return EXIT_FAILURE;
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
