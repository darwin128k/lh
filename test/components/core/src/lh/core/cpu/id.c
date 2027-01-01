#include <lh/core/compiler/arch/family.h>
#include <lh/core/cpu/id.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
cpu_id_missing_leaf_leaves_the_registers(lh_test_t *test)
{
    lh_u32_t regs[LH_CPU_ID_REGISTER_COUNT];
    for (int i = 0; i < LH_CPU_ID_REGISTER_COUNT; ++i)
    {
        regs[i] = 0xA5A5A5A5U;
    }

    lh_test_check(test, !lh_cpu_id(0x7FFFFFFFU, 0U, regs));
    for (int i = 0; i < LH_CPU_ID_REGISTER_COUNT; ++i)
    {
        lh_test_check_eq(test, regs[i], 0xA5A5A5A5U);
    }
}

lh_void
cpu_id_leaf_zero_follows_the_target(lh_test_t *test)
{
    lh_u32_t regs[LH_CPU_ID_REGISTER_COUNT] = {0};

#if LH_COMPILER_ARCH_FAMILY_IS_X86
    lh_test_require(test, lh_cpu_id(0U, 0U, regs));

    lh_u32_t again[LH_CPU_ID_REGISTER_COUNT] = {0};
    lh_test_require(test, lh_cpu_id(0U, 0U, again));
    lh_test_check_eq(test, regs[LH_CPU_ID_EAX], again[LH_CPU_ID_EAX]);
    lh_test_check_eq(test, regs[LH_CPU_ID_EBX], again[LH_CPU_ID_EBX]);
    lh_test_check_eq(test, regs[LH_CPU_ID_ECX], again[LH_CPU_ID_ECX]);
    lh_test_check_eq(test, regs[LH_CPU_ID_EDX], again[LH_CPU_ID_EDX]);
    // EBX:EDX:ECX is the 12-byte vendor string. An empty one is a misread.
    lh_test_check_ne(test, regs[LH_CPU_ID_EBX] | regs[LH_CPU_ID_EDX] | regs[LH_CPU_ID_ECX], 0U);
#else
    lh_test_check(test, !lh_cpu_id(0U, 0U, regs));
#endif
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(cpu_id, missing_leaf_leaves_the_registers),
    lh_test_entry_of(cpu_id, leaf_zero_follows_the_target),
};

const lh_test_list_t lh_core_cpu_id_tests = lh_test_list_initializer(entries);
