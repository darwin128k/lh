/**
 * @file set.c
 * @brief Count and acquire exact references using LH's intrusive list.
 */

#include <lh/core/ref/set.h>
#include <lh/core/assert/runtime.h>

const lh_ref_set_t *
lh_ref_set_get_identity(const lh_ref_set_t *self)
{
    lh_assert_runtime_ref(self);
    return self->identity;
}

lh_void
lh_ref_set_set_identity(lh_ref_set_t *self, const lh_ref_set_t *identity)
{
    lh_assert_runtime_ref(self);
    self->identity = identity;
}

const lh_list_t *
lh_ref_set_get_list(const lh_ref_set_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->list);
}

lh_list_t *
lh_ref_set_get_list_mut(lh_ref_set_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->list);
}

lh_void
lh_ref_set_init(lh_ref_set_t *self)
{
    lh_ref_set_set_identity(self, self);
    lh_list_init(lh_ref_set_get_list_mut(self));
}

lh_bool_t
lh_ref_set_is_valid(const lh_ref_set_t *self)
{
    return lh_ptr_is_set(self) && lh_ptr_eq(lh_ref_set_get_identity(self), self);
}

lh_bool_t
lh_ref_set_try_acquire(lh_ref_set_t *self, const lh_ptr key, lh_ref_set_ref_t *ref)
{
    if (!lh_ref_set_is_valid(self) || lh_ptr_is_null(key) || lh_ptr_is_null(ref) ||
        lh_ptr_is_set(lh_ref_set_ref_get_owner(ref)))
    {
        return lh_bool_false;
    }
    lh_list_node_t *node = lh_ref_set_ref_get_node_mut(ref);
    lh_list_node_init(node);
    lh_list_push_back(lh_ref_set_get_list_mut(self), node);
    lh_ref_set_ref_set_key(ref, key);
    lh_ref_set_ref_set_owner(ref, self);
    return lh_bool_true;
}

lh_usize_t
lh_ref_set_get_count(const lh_ref_set_t *self, const lh_ptr key)
{
    if (!lh_ref_set_is_valid(self))
    {
        return 0U;
    }
    const lh_list_t *list = lh_ref_set_get_list(self);
    if (lh_ptr_is_null(key))
    {
        return lh_list_get_size(list);
    }
    lh_usize_t count = 0U;
    for (const lh_list_node_t *node = lh_list_get_first(list); lh_ptr_is_set(node);
         node = lh_list_get_next(list, node))
    {
        const lh_ref_set_ref_t *ref = lh_list_entry(lh_ref_set_ref_t, node, node);
        if (lh_ptr_eq(lh_ref_set_ref_get_key(ref), key))
        {
            ++count;
        }
    }
    return count;
}

lh_bool_t
lh_ref_set_has_refs(const lh_ref_set_t *self, const lh_ptr key)
{
    return lh_ref_set_get_count(self, key) != 0U;
}
