#include <lh/core/memory/heap/node.h>
#include <lh/core/assert.h>
#include <lh/core/null.h>
#include <lh/core/util/ptr.h>

lh_memory_heap_block_t *
lh_memory_heap_node_get_prev(const lh_memory_heap_node_t *self)
{
    lh_assert_runtime_ref(self);
    return self->prev;
}

lh_void
lh_memory_heap_node_set_prev(lh_memory_heap_node_t *self, lh_memory_heap_block_t *prev)
{
    lh_assert_runtime_ref(self);
    self->prev = prev;
}

lh_memory_heap_block_t *
lh_memory_heap_node_get_next(const lh_memory_heap_node_t *self)
{
    lh_assert_runtime_ref(self);
    return self->next;
}

lh_void
lh_memory_heap_node_set_next(lh_memory_heap_node_t *self, lh_memory_heap_block_t *next)
{
    lh_assert_runtime_ref(self);
    self->next = next;
}

lh_memory_heap_node_t *
lh_memory_heap_node_from_block(lh_memory_heap_block_t *block)
{
    return lh_ptr_rcast(lh_memory_heap_node_t, lh_memory_heap_block_get_data(block));
}

lh_void
lh_memory_heap_node_init(lh_memory_heap_node_t *self)
{
    lh_memory_heap_node_set_prev(self, lh_null);
    lh_memory_heap_node_set_next(self, lh_null);
}
