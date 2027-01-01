#include <lh/test/failure.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/null.h>

lh_void
lh_test_failure_init(lh_test_failure_t *self, lh_str_cptr file, lh_uint_t line,
                     lh_str_cptr expression, const lh_test_value_t *left,
                     const lh_test_value_t *right)
{
    lh_assert_runtime_ref(self);
    self->file = file;
    self->line = line;
    self->expression = expression;
    self->left = left;
    self->right = right;
    self->note = lh_null;
}

lh_void
lh_test_failure_set_note(lh_test_failure_t *self, lh_str_cptr note)
{
    lh_assert_runtime_ref(self);
    self->note = note;
}

lh_str_cptr
lh_test_failure_get_file(const lh_test_failure_t *self)
{
    lh_assert_runtime_ref(self);
    return self->file;
}

lh_uint_t
lh_test_failure_get_line(const lh_test_failure_t *self)
{
    lh_assert_runtime_ref(self);
    return self->line;
}

lh_str_cptr
lh_test_failure_get_expression(const lh_test_failure_t *self)
{
    lh_assert_runtime_ref(self);
    return self->expression;
}

const lh_test_value_t *
lh_test_failure_get_left(const lh_test_failure_t *self)
{
    lh_assert_runtime_ref(self);
    return self->left;
}

const lh_test_value_t *
lh_test_failure_get_right(const lh_test_failure_t *self)
{
    lh_assert_runtime_ref(self);
    return self->right;
}

lh_str_cptr
lh_test_failure_get_note(const lh_test_failure_t *self)
{
    lh_assert_runtime_ref(self);
    return self->note;
}
