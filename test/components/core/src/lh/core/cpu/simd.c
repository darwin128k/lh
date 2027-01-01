#include <lh/core/compiler/arch.h>
#include <lh/core/compiler/arch/family.h>
#include <lh/core/cpu/simd.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
cpu_simd_has_sse2_returns_a_valid_bool(lh_test_t *test)
{
    const lh_bool_t result = lh_cpu_simd_has_sse2();
    lh_test_check(test, result == lh_bool_true || result == lh_bool_false);
}

lh_void
cpu_simd_has_ssse3_returns_a_valid_bool(lh_test_t *test)
{
    const lh_bool_t result = lh_cpu_simd_has_ssse3();
    lh_test_check(test, result == lh_bool_true || result == lh_bool_false);
}

lh_void
cpu_simd_has_avx2_returns_a_valid_bool(lh_test_t *test)
{
    const lh_bool_t result = lh_cpu_simd_has_avx2();
    lh_test_check(test, result == lh_bool_true || result == lh_bool_false);
}

#if LH_COMPILER_ARCH_FAMILY_IS_X86 && (LH_COMPILER_ARCH == LH_COMPILER_ARCH_64)
lh_void
cpu_simd_sse2_is_always_true_on_x86_64(lh_test_t *test)
{
    // SSE2 is part of the mandatory baseline ISA on x86-64 — every x86-64 CPU has
    // it, so lh_cpu_simd_has_sse2 must report true unconditionally here, with no real
    // CPUID check involved.
    lh_test_check_eq(test, lh_cpu_simd_has_sse2(), lh_bool_true);
}
#endif

lh_void
cpu_simd_avx2_implies_sse2(lh_test_t *test)
{
    // No real CPU has AVX2 without SSE2 — a true AVX2 result without a true SSE2
    // result would indicate a bug in one of the two detectors, not a real CPU.
    if (lh_cpu_simd_has_avx2())
    {
        lh_test_check_eq(test, lh_cpu_simd_has_sse2(), lh_bool_true);
    }
}

lh_void
cpu_simd_avx2_implies_ssse3(lh_test_t *test)
{
    // No real CPU has AVX2 without SSSE3 either (SSSE3 predates AVX2 by several
    // years in every CPU generation that shipped either).
    if (lh_cpu_simd_has_avx2())
    {
        lh_test_check_eq(test, lh_cpu_simd_has_ssse3(), lh_bool_true);
    }
}

lh_void
cpu_simd_ssse3_implies_sse2(lh_test_t *test)
{
    // No real CPU has SSSE3 without SSE2 — SSSE3 is a strict superset.
    if (lh_cpu_simd_has_ssse3())
    {
        lh_test_check_eq(test, lh_cpu_simd_has_sse2(), lh_bool_true);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(cpu_simd, has_sse2_returns_a_valid_bool),
    lh_test_entry_of(cpu_simd, has_ssse3_returns_a_valid_bool),
    lh_test_entry_of(cpu_simd, has_avx2_returns_a_valid_bool),
#if LH_COMPILER_ARCH_FAMILY_IS_X86 && (LH_COMPILER_ARCH == LH_COMPILER_ARCH_64)
    lh_test_entry_of(cpu_simd, sse2_is_always_true_on_x86_64),
#endif /* LH_COMPILER_ARCH_FAMILY_IS_X86 && (LH_COMPILER_ARCH == LH_COMPILER_ARCH_64) */
    lh_test_entry_of(cpu_simd, avx2_implies_sse2),
    lh_test_entry_of(cpu_simd, avx2_implies_ssse3),
    lh_test_entry_of(cpu_simd, ssse3_implies_sse2),
};

const lh_test_list_t lh_core_cpu_simd_tests = lh_test_list_initializer(entries);
