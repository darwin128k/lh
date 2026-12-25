/**
 * @file vm.cpp
 * @brief Independent VM tests with a small non-graphics instruction set.
 */

#include <gtest/gtest.h>

#include <lh/core/vm.h>

namespace
{
struct registers
{
    lh_u32_t value;
};

/* A separate ISA: add immediate, jump absolute, dec/jump if nonzero, halt.
   The VM does not know these opcodes or the register layout. */
lh_vm_result_t
step(lh_ptr context, const lh_byte_t *instruction, lh_usize_t remaining, lh_usize_t *pc)
{
    auto *r = static_cast<registers *>(context);
    switch (instruction[0])
    {
    case 1:
        if (remaining < 2)
        {
            return lh_vm_result_fault;
        }
        r->value += instruction[1];
        *pc += 2;
        return lh_vm_result_continue;
    case 2:
        if (remaining < 2)
        {
            return lh_vm_result_fault;
        }
        *pc = instruction[1];
        return lh_vm_result_continue;
    case 3:
        if (remaining < 2 || r->value == 0)
        {
            return lh_vm_result_fault;
        }
        if (--r->value != 0)
        {
            *pc = instruction[1];
        }
        else
        {
            *pc += 2;
        }
        return lh_vm_result_continue;
    case 4:
        ++*pc;
        return lh_vm_result_halt;
    default:
        return lh_vm_result_fault;
    }
}
} // namespace

TEST(vm, non_graphics_instructions_and_bounded_resume)
{
    const lh_byte_t program[] = {1, 3, 3, 2, 1, 7, 4};
    lh_vm_t vm;
    lh_vm_init(&vm, program, sizeof(program));
    registers r{};
    EXPECT_EQ(lh_vm_run(&vm, sizeof(program), step, &r, 0), lh_vm_result_budget);
    EXPECT_EQ(lh_vm_get_pc(&vm), 0U);
    EXPECT_EQ(lh_vm_run(&vm, sizeof(program), step, &r, 2), lh_vm_result_budget);
    EXPECT_EQ(r.value, 2U);
    EXPECT_EQ(lh_vm_get_pc(&vm), 2U);
    EXPECT_EQ(lh_vm_run(&vm, sizeof(program), step, &r, 10), lh_vm_result_halt);
    EXPECT_EQ(r.value, 7U);
    EXPECT_EQ(lh_vm_get_pc(&vm), sizeof(program));
    EXPECT_EQ(lh_vm_run(&vm, sizeof(program), step, &r, 0), lh_vm_result_end);
}

TEST(vm, invalid_instruction_range_and_branch_are_rejected)
{
    lh_vm_t vm;
    registers r{};
    const lh_byte_t truncated[] = {1};
    lh_vm_init(&vm, truncated, sizeof(truncated));
    EXPECT_EQ(lh_vm_run(&vm, sizeof(truncated), step, &r, 10), lh_vm_result_fault);
    EXPECT_EQ(lh_vm_get_pc(&vm), 0U);
    EXPECT_EQ(lh_vm_run(&vm, 2, step, &r, 10), lh_vm_result_fault);
    EXPECT_EQ(lh_vm_run(&vm, 1, nullptr, &r, 10), lh_vm_result_fault);
    EXPECT_FALSE(lh_vm_try_seek(&vm, 2));
    EXPECT_EQ(lh_vm_get_pc(&vm), 0U);
    const lh_byte_t *out = truncated;
    EXPECT_FALSE(lh_vm_try_get_range(&vm, 2, 1, &out));
    EXPECT_EQ(out, truncated);

    const lh_byte_t bad_jump[] = {2, 9};
    lh_vm_init(&vm, bad_jump, sizeof(bad_jump));
    EXPECT_EQ(lh_vm_run(&vm, sizeof(bad_jump), step, &r, 10), lh_vm_result_fault);
    EXPECT_EQ(lh_vm_get_pc(&vm), 0U);
}

TEST(vm, infinite_branch_is_limited_and_empty_program_is_safe)
{
    const lh_byte_t loop[] = {2, 0};
    lh_vm_t vm;
    lh_vm_init(&vm, loop, sizeof(loop));
    registers r{};
    EXPECT_EQ(lh_vm_run(&vm, sizeof(loop), step, &r, 1000), lh_vm_result_budget);
    EXPECT_EQ(lh_vm_get_pc(&vm), 0U);

    lh_vm_init(&vm, nullptr, 0);
    EXPECT_EQ(lh_vm_run(&vm, 0, step, &r, 1), lh_vm_result_end);
    lh_vm_init(&vm, nullptr, 1);
    EXPECT_EQ(lh_vm_run(&vm, 1, step, &r, 1), lh_vm_result_fault);
}

TEST(vm, range_seek_and_invalid_callback_result)
{
    const lh_byte_t program[] = {1, 5, 1, 7};
    lh_vm_t vm;
    lh_vm_init(&vm, program, sizeof(program));
    registers r{};
    const lh_byte_t *bytes = nullptr;
    ASSERT_TRUE(lh_vm_try_get_range(&vm, 2, 4, &bytes));
    EXPECT_EQ(bytes, program + 2);
    ASSERT_TRUE(lh_vm_try_seek(&vm, 2));
    EXPECT_EQ(lh_vm_run(&vm, 4, step, &r, 1), lh_vm_result_end);
    EXPECT_EQ(r.value, 7U);
    EXPECT_EQ(lh_vm_get_pc(&vm), 4U);

    ASSERT_TRUE(lh_vm_try_seek(&vm, 0));
    const auto invalid = +[](lh_ptr, const lh_byte_t *, lh_usize_t, lh_usize_t *next_pc)
    {
        ++*next_pc;
        return lh_vm_result_budget; // only the runner may produce budget
    };
    EXPECT_EQ(lh_vm_run(&vm, sizeof(program), invalid, &r, 1), lh_vm_result_fault);
    EXPECT_EQ(lh_vm_get_pc(&vm), 0U);
}
