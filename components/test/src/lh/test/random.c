#include <lh/test/random.h>

#include <lh/core/assert/runtime.h>

lh_void
lh_test_random_init(lh_test_random_t *self, lh_u32_t seed)
{
    lh_assert_runtime_ref(self);
    /* The odd constant keeps a seed of 0 away from the one state that never changes. */
    self->state = 0x9E3779B97F4A7C15u ^ seed;
    for (lh_usize_t i = 0u; i < 8u; ++i)
    {
        lh_test_random_next(self);
    }
}

lh_u64_t
lh_test_random_next(lh_test_random_t *self)
{
    lh_assert_runtime_ref(self);
    self->state ^= self->state << 13;
    self->state ^= self->state >> 7;
    self->state ^= self->state << 17;
    return self->state;
}
