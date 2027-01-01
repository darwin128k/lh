#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <lh/core/array.h>
#include <lh/core/memory/allocator/initializer.h>
#include <lh/core/memory/tree.h>
#include <lh/core/runtime/allocator.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* The allocator's state: how many blocks are live, so a test can tell
 * everything was given back. */
struct counting_heap
{
    int live;
};

typedef struct counting_heap counting_heap_t;

/* What destructors ran, in order. */
static lh_test_string_t g_destroyed = {0};

LH_COMPILER_EXTERN_C_BEGIN

lh_ptr
tree_test_alloc(lh_self_ptr self, lh_usize_t size)
{
    ++((counting_heap_t *)self)->live;
    return malloc((size_t)size);
}

lh_void
tree_test_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    --((counting_heap_t *)self)->live;
    free(ptr);
}

/* Each block used with it holds the name it records. */
lh_void
tree_test_record_destroy(lh_ptr ptr)
{
    lh_test_string_append(&g_destroyed, (const char *)ptr);
}

LH_COMPILER_EXTERN_C_END

struct memory_tree
{
    counting_heap_t heap;
    lh_memory_sized_allocator_t sized;
};

typedef struct memory_tree memory_tree_t;

/* A block holding @p name that records it when destroyed. */

lh_ptr
memory_tree_named(memory_tree_t *self, lh_ptr parent, const char *name)
{
    const lh_usize_t size = strlen(name) + 1;
    lh_ptr p = parent ? lh_memory_tree_alloc_child(parent, size)
                      : lh_memory_tree_alloc(&self->sized, size);
    memcpy(p, name, size);
    lh_memory_tree_set_destructor(p, tree_test_record_destroy);
    return p;
}

lh_void
memory_tree_init(memory_tree_t *self)
{
    const memory_tree_t zero = {0};

    *self = zero;
    self->heap = (counting_heap_t){0};
    lh_memory_allocator_init(&self->sized, tree_test_alloc, tree_test_dealloc);
    lh_memory_allocator_set_context(&self->sized, &self->heap);
    lh_test_string_clear(&g_destroyed);
}

lh_void
memory_tree_get_block_size_adds_the_header(lh_test_t *test)
{
    lh_test_check_gt(test, lh_memory_tree_get_block_size(0), 0u);
    lh_test_check_eq(test, lh_memory_tree_get_block_size(10),
                     lh_memory_tree_get_block_size(0) + 10u);
}

lh_void
memory_tree_allocator_callbacks_put_blocks_under_the_root(lh_test_t *test)
{
    memory_tree_t self;

    memory_tree_init(&self);
    lh_ptr root = lh_memory_tree_alloc(&self.sized, 0);

    lh_ptr child = lh_memory_tree_allocator_alloc(root, 8);
    lh_test_check_eq(test, lh_memory_tree_get_parent(child), root);
    lh_test_check_eq(test, lh_memory_tree_get_size(child), 8u);

    child = lh_memory_tree_allocator_realloc(root, child, 8, 32);
    lh_test_check_eq(test, lh_memory_tree_get_parent(child), root);
    lh_test_check_eq(test, lh_memory_tree_get_first_child(root), child);
    lh_test_check_eq(test, lh_memory_tree_get_size(child), 32u);

    lh_memory_tree_allocator_dealloc(root, child);
    lh_test_check_eq(test, lh_memory_tree_get_first_child(root), lh_null);
    lh_memory_tree_free(root);
    lh_test_check_eq(test, self.heap.live, 0);
}

lh_void
memory_tree_freeing_a_block_frees_all_it_owns(lh_test_t *test)
{
    memory_tree_t self;

    memory_tree_init(&self);
    lh_ptr root = lh_memory_tree_alloc(&self.sized, 0);
    lh_ptr a = lh_memory_tree_alloc_child(root, 10);
    lh_memory_tree_alloc_child(a, 20);
    lh_memory_tree_alloc_child(a, 30);
    lh_memory_tree_alloc_child(root, 40);
    lh_test_check_eq(test, self.heap.live, 5);

    lh_memory_tree_free(root);
    lh_test_check_eq(test, self.heap.live, 0);
}

lh_void
memory_tree_destructors_run_parent_first_then_children_oldest_first(lh_test_t *test)
{
    memory_tree_t self;

    memory_tree_init(&self);
    lh_ptr root = memory_tree_named(&self, lh_null, "R");
    lh_ptr a = memory_tree_named(&self, root, "a");
    memory_tree_named(&self, a, "1");
    memory_tree_named(&self, a, "2");
    memory_tree_named(&self, root, "b");

    lh_memory_tree_free(root);
    lh_test_check_string_eq(test, g_destroyed, "Ra12b");
    lh_test_check_eq(test, self.heap.live, 0);
}

lh_void
memory_tree_freeing_a_child_detaches_it_from_its_parent(lh_test_t *test)
{
    memory_tree_t self;

    memory_tree_init(&self);
    lh_ptr root = lh_memory_tree_alloc(&self.sized, 0);
    lh_ptr a = lh_memory_tree_alloc_child(root, 1);
    lh_ptr b = lh_memory_tree_alloc_child(root, 1);
    lh_memory_tree_alloc_child(a, 1);

    lh_memory_tree_free(a);
    lh_test_check_eq(test, self.heap.live, 2);
    lh_test_check_eq(test, lh_memory_tree_get_first_child(root), b);
    lh_test_check_eq(test, lh_memory_tree_get_next_sibling(b), lh_null);

    lh_memory_tree_free(root);
    lh_test_check_eq(test, self.heap.live, 0);
    lh_memory_tree_free(lh_null); // ignored
}

lh_void
memory_tree_size_and_alignment(lh_test_t *test)
{
    memory_tree_t self;

    memory_tree_init(&self);
    lh_ptr root = lh_memory_tree_alloc(&self.sized, 0);
    lh_ptr p = lh_memory_tree_alloc_child(root, 100);
    lh_test_check_eq(test, lh_memory_tree_get_size(root), 0u);
    lh_test_check_eq(test, lh_memory_tree_get_size(p), 100u);
    // The headers are multiples of 16, so data keeps the alignment of a block.
    lh_test_check_eq(test, (uintptr_t)p % _Alignof(lh_sllong_t), 0u);
    lh_memory_tree_free(root);
}

lh_void
memory_tree_realloc_keeps_place_children_and_destructor(lh_test_t *test)
{
    memory_tree_t self;

    memory_tree_init(&self);
    lh_ptr root = memory_tree_named(&self, lh_null, "R");
    lh_ptr first = memory_tree_named(&self, root, "f");
    lh_ptr mid = memory_tree_named(&self, root, "m");
    lh_ptr last = memory_tree_named(&self, root, "l");
    lh_ptr c1 = memory_tree_named(&self, mid, "1");
    lh_ptr c2 = memory_tree_named(&self, mid, "2");

    // Big enough that the block has to move.
    lh_ptr moved = lh_memory_tree_realloc(mid, 1 << 16);
    lh_test_check_eq(test, lh_memory_tree_get_size(moved), (lh_usize_t)(1 << 16));
    lh_test_check_text_eq(test, (const char *)moved, "m");

    lh_test_check_eq(test, lh_memory_tree_get_parent(moved), root);
    lh_test_check_eq(test, lh_memory_tree_get_first_child(root), first);
    lh_test_check_eq(test, lh_memory_tree_get_next_sibling(first), moved);
    lh_test_check_eq(test, lh_memory_tree_get_next_sibling(moved), last);
    lh_test_check_eq(test, lh_memory_tree_get_first_child(moved), c1);
    lh_test_check_eq(test, lh_memory_tree_get_next_sibling(c1), c2);
    lh_test_check_eq(test, lh_memory_tree_get_parent(c1), moved);
    lh_test_check_eq(test, lh_memory_tree_get_parent(c2), moved);

    lh_memory_tree_free(root);
    lh_test_check_string_eq(test, g_destroyed, "Rfm12l");
    lh_test_check_eq(test, self.heap.live, 0);
}

lh_void
memory_tree_set_parent_moves_ownership(lh_test_t *test)
{
    memory_tree_t self;

    memory_tree_init(&self);
    lh_ptr old_root = lh_memory_tree_alloc(&self.sized, 0);
    lh_ptr new_root = lh_memory_tree_alloc(&self.sized, 0);
    lh_ptr obj = lh_memory_tree_alloc_child(old_root, 8);
    lh_memory_tree_alloc_child(obj, 8);

    lh_memory_tree_set_parent(obj, new_root);
    lh_test_check_eq(test, lh_memory_tree_get_parent(obj), new_root);
    lh_test_check_eq(test, lh_memory_tree_get_first_child(old_root), lh_null);

    lh_memory_tree_free(old_root); // obj survives: it moved out
    lh_test_check_eq(test, self.heap.live, 3);

    lh_memory_tree_set_parent(obj, lh_null); // now a root of its own
    lh_memory_tree_free(new_root);
    lh_test_check_eq(test, self.heap.live, 2);
    lh_memory_tree_free(obj);
    lh_test_check_eq(test, self.heap.live, 0);
}

lh_void
memory_tree_set_parent_refuses_a_cycle(lh_test_t *test)
{
    memory_tree_t self;

    memory_tree_init(&self);
    lh_ptr root = lh_memory_tree_alloc(&self.sized, 0);
    lh_ptr child = lh_memory_tree_alloc_child(root, 0);
    lh_test_check_death_of_assert(test, lh_memory_tree_set_parent(root, child));
    lh_test_check_death_of_assert(test, lh_memory_tree_set_parent(root, root));
    lh_memory_tree_free(root);
}

lh_void
memory_tree_as_runtime_allocator_lh_containers_land_in_the_sandbox(lh_test_t *test)
{
    memory_tree_t self;

    memory_tree_init(&self);
    lh_ptr sandbox = lh_memory_tree_alloc(&self.sized, 0);
    lh_memory_allocator_t tree_allocator;
    lh_memory_tree_allocator_init(&tree_allocator, sandbox);

    lh_memory_allocator_t saved;
    lh_memory_allocator_assign(&saved, lh_runtime_allocator_get());
    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &tree_allocator);

    // A "module" that allocates and forgets to free.
    lh_array_t leaked;
    lh_array_init(&leaked, sizeof(int));
    for (int i = 0; i < 1000; ++i)
    {
        lh_array_push_back(&leaked, &i); // grows: realloc inside the tree
    }

    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &saved);

    lh_test_check_ne(test, lh_memory_tree_get_first_child(sandbox), lh_null);
    lh_test_check_eq(test, lh_memory_tree_get_parent(lh_array_get_data(&leaked)), sandbox);
    lh_test_check_eq(test, *(int *)lh_array_get_ptr(&leaked, 999), 999);

    lh_memory_tree_free(sandbox); // the module unloads
    lh_test_check_eq(test, self.heap.live, 0);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_tree_get_block_size, adds_the_header),
    lh_test_entry_of(memory_tree, allocator_callbacks_put_blocks_under_the_root),
    lh_test_entry_of(memory_tree, freeing_a_block_frees_all_it_owns),
    lh_test_entry_of(memory_tree, destructors_run_parent_first_then_children_oldest_first),
    lh_test_entry_of(memory_tree, freeing_a_child_detaches_it_from_its_parent),
    lh_test_entry_of(memory_tree, size_and_alignment),
    lh_test_entry_of(memory_tree, realloc_keeps_place_children_and_destructor),
    lh_test_entry_of(memory_tree, set_parent_moves_ownership),
    lh_test_entry_of(memory_tree, set_parent_refuses_a_cycle),
    lh_test_entry_of(memory_tree, as_runtime_allocator_lh_containers_land_in_the_sandbox),
};

const lh_test_list_t lh_core_memory_tree_tests = lh_test_list_initializer(entries);
