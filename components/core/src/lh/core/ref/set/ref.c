/**
 * @file ref.c
 * @brief Exact identity and release of caller-owned reference tokens.
 */

#include <lh/core/ref/set.h>
#include <lh/core/assert/runtime.h>

struct lh_ref_set *
lh_ref_set_ref_get_owner(const lh_ref_set_ref_t *self)
{
    lh_assert_runtime_ref(self);
    return self->owner;
}

lh_void
lh_ref_set_ref_set_owner(lh_ref_set_ref_t *self, struct lh_ref_set *owner)
{
    lh_assert_runtime_ref(self);
    self->owner = owner;
}

const lh_ptr
lh_ref_set_ref_get_key(const lh_ref_set_ref_t *self)
{
    lh_assert_runtime_ref(self);
    return self->key;
}

lh_void
lh_ref_set_ref_set_key(lh_ref_set_ref_t *self, const lh_ptr key)
{
    lh_assert_runtime_ref(self);
    self->key = key;
}

const lh_list_node_t *
lh_ref_set_ref_get_node(const lh_ref_set_ref_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->node);
}

lh_list_node_t *
lh_ref_set_ref_get_node_mut(lh_ref_set_ref_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->node);
}

lh_bool_t
lh_ref_set_ref_is_live(const lh_ref_set_ref_t *self)
{
    if (lh_ptr_is_null(self))
    {
        return lh_bool_false;
    }
    const lh_ref_set_t *owner = lh_ref_set_ref_get_owner(self);
    return lh_ref_set_is_valid(owner) &&
           lh_list_contains(lh_ref_set_get_list(owner), lh_ref_set_ref_get_node(self));
}

const lh_ptr
lh_ref_set_ref_get_target(const lh_ref_set_ref_t *self)
{
    return lh_ref_set_ref_is_live(self) ? lh_ref_set_ref_get_key(self) : lh_null;
}

lh_bool_t
lh_ref_set_ref_try_release(lh_ref_set_ref_t *self)
{
    if (lh_ptr_is_null(self))
    {
        return lh_bool_false;
    }
    if (lh_ptr_is_null(lh_ref_set_ref_get_owner(self)))
    {
        return lh_bool_true;
    }
    if (!lh_ref_set_ref_is_live(self))
    {
        return lh_bool_false;
    }
    lh_list_node_unlink(lh_ref_set_ref_get_node_mut(self));
    lh_ref_set_ref_set_owner(self, lh_null);
    lh_ref_set_ref_set_key(self, lh_null);
    return lh_bool_true;
}
