#include <lh/test/place.h>

#include <lh/core/assert/runtime.h>

lh_void
lh_test_place_init(lh_test_place_t *self, lh_str_cptr label, lh_test_value_t value)
{
    lh_assert_runtime_ref(self);
    self->label = label;
    self->value = value;
}

lh_str_cptr
lh_test_place_get_label(const lh_test_place_t *self)
{
    lh_assert_runtime_ref(self);
    return self->label;
}

const lh_test_value_t *
lh_test_place_get_value(const lh_test_place_t *self)
{
    lh_assert_runtime_ref(self);
    return &self->value;
}

lh_bool_t
lh_test_place_has_label(const lh_test_place_t *self, lh_str_cptr label)
{
    const lh_test_value_t known = lh_test_value_from_text(lh_test_place_get_label(self));
    const lh_test_value_t asked = lh_test_value_from_text(label);

    return lh_test_value_is_equal(&known, &asked);
}
