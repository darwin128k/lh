/**
 * @file vm.c
 * @brief Independent VM tests with a small non-graphics instruction set.
 */

#include <lh/core/vm.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

struct registers
{
    lh_u32_t value;
};

typedef struct registers registers_t;

/* A separate ISA: add immediate, jump absolute, dec/jump if nonzero, halt.
   The VM does not know these opcodes or the register layout. */
lh_vm_result_t
test_step(lh_ptr context, const lh_byte_t *instruction, lh_usize_t remaining, lh_usize_t *pc)
{
    registers_t *r = (registers_t *)context;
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

lh_void
vm_non_graphics_instructions_and_bounded_resume(lh_test_t *test)
{
    const lh_byte_t program[] = {1, 3, 3, 2, 1, 7, 4};
    lh_vm_t vm;
    lh_vm_init(&vm, program, sizeof(program));
    registers_t r = {0};
    lh_test_check_eq(test, lh_vm_run(&vm, sizeof(program), test_step, &r, 0), lh_vm_result_budget);
    lh_test_check_eq(test, lh_vm_get_pc(&vm), 0U);
    lh_test_check_eq(test, lh_vm_run(&vm, sizeof(program), test_step, &r, 2), lh_vm_result_budget);
    lh_test_check_eq(test, r.value, 2U);
    lh_test_check_eq(test, lh_vm_get_pc(&vm), 2U);
    lh_test_check_eq(test, lh_vm_run(&vm, sizeof(program), test_step, &r, 10), lh_vm_result_halt);
    lh_test_check_eq(test, r.value, 7U);
    lh_test_check_eq(test, lh_vm_get_pc(&vm), sizeof(program));
    lh_test_check_eq(test, lh_vm_run(&vm, sizeof(program), test_step, &r, 0), lh_vm_result_end);
}

lh_void
vm_invalid_instruction_range_and_branch_are_rejected(lh_test_t *test)
{
    lh_vm_t vm;
    registers_t r = {0};
    const lh_byte_t truncated[] = {1};
    lh_vm_init(&vm, truncated, sizeof(truncated));
    lh_test_check_eq(test, lh_vm_run(&vm, sizeof(truncated), test_step, &r, 10),
                     lh_vm_result_fault);
    lh_test_check_eq(test, lh_vm_get_pc(&vm), 0U);
    lh_test_check_eq(test, lh_vm_run(&vm, 2, test_step, &r, 10), lh_vm_result_fault);
    lh_test_check_eq(test, lh_vm_run(&vm, 1, lh_null, &r, 10), lh_vm_result_fault);
    lh_test_check(test, !lh_vm_try_seek(&vm, 2));
    lh_test_check_eq(test, lh_vm_get_pc(&vm), 0U);
    const lh_byte_t *out = truncated;
    lh_test_check(test, !lh_vm_try_get_range(&vm, 2, 1, &out));
    lh_test_check_eq(test, out, truncated);

    const lh_byte_t bad_jump[] = {2, 9};
    lh_vm_init(&vm, bad_jump, sizeof(bad_jump));
    lh_test_check_eq(test, lh_vm_run(&vm, sizeof(bad_jump), test_step, &r, 10), lh_vm_result_fault);
    lh_test_check_eq(test, lh_vm_get_pc(&vm), 0U);
}

lh_void
vm_infinite_branch_is_limited_and_empty_program_is_safe(lh_test_t *test)
{
    const lh_byte_t loop[] = {2, 0};
    lh_vm_t vm;
    lh_vm_init(&vm, loop, sizeof(loop));
    registers_t r = {0};
    lh_test_check_eq(test, lh_vm_run(&vm, sizeof(loop), test_step, &r, 1000), lh_vm_result_budget);
    lh_test_check_eq(test, lh_vm_get_pc(&vm), 0U);

    lh_vm_init(&vm, lh_null, 0);
    lh_test_check_eq(test, lh_vm_run(&vm, 0, test_step, &r, 1), lh_vm_result_end);
    lh_vm_init(&vm, lh_null, 1);
    lh_test_check_eq(test, lh_vm_run(&vm, 1, test_step, &r, 1), lh_vm_result_fault);
}

lh_vm_result_t
invalid(lh_ptr context, const lh_byte_t *program, lh_usize_t size, lh_usize_t *next_pc)
{
    (lh_void) context;
    (lh_void) program;
    (lh_void) size;
    ++*next_pc;
    return lh_vm_result_budget; // only the runner may produce budget
}

lh_void
vm_range_seek_and_invalid_callback_result(lh_test_t *test)
{
    const lh_byte_t program[] = {1, 5, 1, 7};
    lh_vm_t vm;
    lh_vm_init(&vm, program, sizeof(program));
    registers_t r = {0};
    const lh_byte_t *bytes = lh_null;
    lh_test_require(test, lh_vm_try_get_range(&vm, 2, 4, &bytes));
    lh_test_check_eq(test, bytes, program + 2);
    lh_test_require(test, lh_vm_try_seek(&vm, 2));
    lh_test_check_eq(test, lh_vm_run(&vm, 4, test_step, &r, 1), lh_vm_result_end);
    lh_test_check_eq(test, r.value, 7U);
    lh_test_check_eq(test, lh_vm_get_pc(&vm), 4U);

    lh_test_require(test, lh_vm_try_seek(&vm, 0));
    lh_test_check_eq(test, lh_vm_run(&vm, sizeof(program), invalid, &r, 1), lh_vm_result_fault);
    lh_test_check_eq(test, lh_vm_get_pc(&vm), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(vm, non_graphics_instructions_and_bounded_resume),
    lh_test_entry_of(vm, invalid_instruction_range_and_branch_are_rejected),
    lh_test_entry_of(vm, infinite_branch_is_limited_and_empty_program_is_safe),
    lh_test_entry_of(vm, range_seek_and_invalid_callback_result),
};

const lh_test_list_t lh_core_vm_vm_tests = lh_test_list_initializer(entries);
