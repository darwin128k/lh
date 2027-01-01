#include <stddef.h>

#include <lh/core/list.h>
#include <lh/test/check.h>
#include <lh/test/items.h>
#include <lh/test/list.h>

#define LIST_VALUES_CAPACITY 8U
#define LIST_KEYS 10
#define LIST_SORT_MAX 1000

struct item
{
    int value;
    lh_list_node_t node;
};

typedef struct item item_t;

lh_void
item_init(item_t *self, int v)
{
    const item_t zero = {0};

    *self = zero;
    self->value = v;

    lh_list_node_init(&self->node);
}

/* The values of a list, as they come. */
struct list_values
{
    int items[LIST_VALUES_CAPACITY];
    lh_usize_t count;
};

typedef struct list_values list_values_t;

list_values_t
values_forward(const lh_list_t *list)
{
    list_values_t out;

    out.count = 0U;
    for (lh_list_node_t *n = lh_list_get_first(list); n && out.count < LIST_VALUES_CAPACITY;
         n = lh_list_get_next(list, n))
    {
        out.items[out.count++] = lh_list_entry(item_t, node, n)->value;
    }
    return out;
}

list_values_t
values_backward(const lh_list_t *list)
{
    list_values_t out;

    out.count = 0U;
    for (lh_list_node_t *n = lh_list_get_last(list); n && out.count < LIST_VALUES_CAPACITY;
         n = lh_list_get_prev(list, n))
    {
        out.items[out.count++] = lh_list_entry(item_t, node, n)->value;
    }
    return out;
}

lh_void
list_init_is_empty(lh_test_t *test)
{
    lh_list_t list;
    lh_list_init(&list);

    lh_test_check(test, lh_list_is_empty(&list));
    lh_test_check_eq(test, lh_list_get_size(&list), 0u);
    lh_test_check_eq(test, lh_list_get_first(&list), lh_null);
    lh_test_check_eq(test, lh_list_get_last(&list), lh_null);
    lh_test_check_eq(test, lh_list_pop_front(&list), lh_null);
    lh_test_check_eq(test, lh_list_pop_back(&list), lh_null);
}

lh_void
list_node_init_is_unlinked(lh_test_t *test)
{
    item_t a;

    item_init(&a, 1);

    lh_test_check(test, !lh_list_node_is_linked(&a.node));
    lh_list_node_unlink(&a.node); /* no-op */
    lh_test_check(test, !lh_list_node_is_linked(&a.node));
}

lh_void
list_push_keeps_order_both_ways(lh_test_t *test)
{
    item_t a;

    item_init(&a, 1);
    item_t b;

    item_init(&b, 2);
    item_t c;

    item_init(&c, 3);

    lh_list_t list;
    lh_list_init(&list);
    lh_list_push_back(&list, &b.node);
    lh_list_push_back(&list, &c.node);
    lh_list_push_front(&list, &a.node);

    lh_test_check(test, !lh_list_is_empty(&list));
    lh_test_check_eq(test, lh_list_get_size(&list), 3u);
    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 1, 2, 3);
    }
    {
        const list_values_t row = values_backward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 3, 2, 1);
    }
    lh_test_check(test, lh_list_node_is_linked(&b.node));
}

lh_void
list_node_unlink_removes_from_the_middle(lh_test_t *test)
{
    item_t a;

    item_init(&a, 1);
    item_t b;

    item_init(&b, 2);
    item_t c;

    item_init(&c, 3);

    lh_list_t list;
    lh_list_init(&list);
    lh_list_push_back(&list, &a.node);
    lh_list_push_back(&list, &b.node);
    lh_list_push_back(&list, &c.node);

    lh_list_node_unlink(&b.node);
    lh_test_check(test, !lh_list_node_is_linked(&b.node));
    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 1, 3);
    }
    {
        const list_values_t row = values_backward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 3, 1);
    }

    /* An unlinked node can go into a list again. */
    lh_list_push_front(&list, &b.node);
    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 2, 1, 3);
    }
}

lh_void
list_node_insert_after_and_before_an_element(lh_test_t *test)
{
    item_t a;

    item_init(&a, 1);
    item_t b;

    item_init(&b, 2);
    item_t c;

    item_init(&c, 3);
    item_t d;

    item_init(&d, 4);

    lh_list_t list;
    lh_list_init(&list);
    lh_list_push_back(&list, &a.node);
    lh_list_push_back(&list, &d.node);
    lh_list_node_insert_after(&b.node, &a.node);
    lh_list_node_insert_before(&c.node, &d.node);

    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 1, 2, 3, 4);
    }
}

lh_void
list_pop_takes_from_either_end(lh_test_t *test)
{
    item_t a;

    item_init(&a, 1);
    item_t b;

    item_init(&b, 2);
    item_t c;

    item_init(&c, 3);

    lh_list_t list;
    lh_list_init(&list);
    lh_list_push_back(&list, &a.node);
    lh_list_push_back(&list, &b.node);
    lh_list_push_back(&list, &c.node);

    lh_test_check_eq(test, lh_list_entry(item_t, node, lh_list_pop_back(&list))->value, 3);
    lh_test_check_eq(test, lh_list_entry(item_t, node, lh_list_pop_front(&list))->value, 1);
    lh_test_check(test, !lh_list_node_is_linked(&a.node));
    lh_test_check(test, !lh_list_node_is_linked(&c.node));
    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 2);
    }

    lh_test_check_eq(test, lh_list_pop_back(&list), &b.node);
    lh_test_check(test, lh_list_is_empty(&list));
}

lh_void
list_get_at_counts_from_the_front(lh_test_t *test)
{
    item_t a;

    item_init(&a, 1);
    item_t b;

    item_init(&b, 2);
    item_t c;

    item_init(&c, 3);

    lh_list_t list;
    lh_list_init(&list);
    lh_test_check_eq(test, lh_list_get_at(&list, 0), lh_null);

    lh_list_push_back(&list, &a.node);
    lh_list_push_back(&list, &b.node);
    lh_list_push_back(&list, &c.node);

    lh_test_check_eq(test, lh_list_get_at(&list, 0), &a.node);
    lh_test_check_eq(test, lh_list_get_at(&list, 1), &b.node);
    lh_test_check_eq(test, lh_list_get_at(&list, 2), &c.node);
    lh_test_check_eq(test, lh_list_get_at(&list, 3), lh_null);
    lh_test_check_eq(test, lh_list_get_at(&list, 1000), lh_null);
}

lh_void
list_index_of_finds_position_or_invalid(lh_test_t *test)
{
    item_t a;

    item_init(&a, 1);
    item_t b;

    item_init(&b, 2);
    item_t c;

    item_init(&c, 3);
    item_t stranger;

    item_init(&stranger, 9);

    lh_list_t list;
    lh_list_init(&list);
    lh_list_push_back(&list, &a.node);
    lh_list_push_back(&list, &b.node);
    lh_list_push_back(&list, &c.node);

    lh_test_check_eq(test, lh_list_index_of(&list, &a.node), 0u);
    lh_test_check_eq(test, lh_list_index_of(&list, &c.node), 2u);
    lh_test_check_eq(test, lh_list_index_of(&list, &stranger.node), LH_LIST_INVALID);
    lh_test_check(test, lh_list_contains(&list, &b.node));
    lh_test_check(test, !lh_list_contains(&list, &stranger.node));
}

lh_void
list_node_move_within_and_across_lists(lh_test_t *test)
{
    lh_list_t list;
    lh_list_t other;
    item_t a;

    item_init(&a, 1);
    item_t b;

    item_init(&b, 2);
    item_t c;

    item_init(&c, 3);
    item_t d;

    item_init(&d, 4);

    lh_list_init(&list);
    lh_list_init(&other);
    lh_list_push_back(&list, &a.node);
    lh_list_push_back(&list, &b.node);
    lh_list_push_back(&list, &c.node);
    lh_list_push_back(&other, &d.node);

    lh_list_node_move_after(&a.node, &c.node); /* 2 3 1 */
    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 2, 3, 1);
    }
    lh_list_node_move_before(&a.node, &b.node); /* 1 2 3 */
    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 1, 2, 3);
    }
    lh_list_node_move_after(&b.node, &b.node); /* no-op */
    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 1, 2, 3);
    }

    lh_list_node_move_before(&d.node, &b.node); /* from the other list */
    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 1, 4, 2, 3);
    }
    lh_test_check(test, lh_list_is_empty(&other));
}

lh_void
list_splice_joins_in_order_and_empties_the_other(lh_test_t *test)
{
    lh_list_t list;
    lh_list_t back;
    lh_list_t front;
    lh_list_t empty;
    item_t a;

    item_init(&a, 1);
    item_t b;

    item_init(&b, 2);
    item_t c;

    item_init(&c, 3);
    item_t d;

    item_init(&d, 4);
    item_t e;

    item_init(&e, 5);

    lh_list_init(&list);
    lh_list_init(&back);
    lh_list_init(&front);
    lh_list_init(&empty);
    lh_list_push_back(&list, &c.node);
    lh_list_push_back(&back, &d.node);
    lh_list_push_back(&back, &e.node);
    lh_list_push_back(&front, &a.node);
    lh_list_push_back(&front, &b.node);

    lh_list_splice_back(&list, &back);
    lh_list_splice_front(&list, &front);
    lh_list_splice_back(&list, &empty);

    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 1, 2, 3, 4, 5);
    }
    {
        const list_values_t row = values_backward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 5, 4, 3, 2, 1);
    }
    lh_test_check(test, lh_list_is_empty(&back));
    lh_test_check(test, lh_list_is_empty(&front));
}

lh_void
list_clear_unlinks_every_node(lh_test_t *test)
{
    item_t a;

    item_init(&a, 1);
    item_t b;

    item_init(&b, 2);

    lh_list_t list;
    lh_list_init(&list);
    lh_list_push_back(&list, &a.node);
    lh_list_push_back(&list, &b.node);
    lh_list_clear(&list);

    lh_test_check(test, lh_list_is_empty(&list));
    lh_test_check(test, !lh_list_node_is_linked(&a.node));
    lh_test_check(test, !lh_list_node_is_linked(&b.node));
}

struct keyed
{
    int key;
    lh_list_node_t node;
};

typedef struct keyed keyed_t;

lh_int_t
by_key(const lh_list_node_t *a, const lh_list_node_t *b, lh_ptr context)
{
    (lh_void) context;
    /* Not `const Keyed`: offsetof over a const-qualified type is an internal
       compiler error in MSVC (C1001). The entry is only read either way. */
    const int ka = lh_list_entry(keyed_t, node, a)->key;
    const int kb = lh_list_entry(keyed_t, node, b)->key;
    return ka < kb ? -1 : ka > kb ? 1 : 0;
}

lh_int_t
all_equal(const lh_list_node_t *a, const lh_list_node_t *b, lh_ptr context)
{
    (lh_void) a;
    (lh_void) b;
    (lh_void) context;
    return 0;
}

/* The list holds exactly these, in this order, and its links agree both ways. */
lh_void
check_keyed(lh_test_t *test, const lh_list_t *list, const keyed_t *const *expected, int count)
{
    lh_list_node_t *n = lh_list_get_first(list);

    for (int i = 0; i < count; ++i, n = lh_list_get_next(list, n))
    {
        lh_test_at(test, i);
        lh_test_require_eq(test, n, &expected[i]->node);
    }
    lh_test_check_eq(test, n, lh_null);
    n = lh_list_get_last(list);
    for (int i = count; i > 0; --i, n = lh_list_get_prev(list, n))
    {
        lh_test_at(test, i);
        lh_test_require_eq(test, n, &expected[i - 1]->node);
    }
    lh_test_check_eq(test, n, lh_null);
}

lh_void
list_sort_empty_and_single(lh_test_t *test)
{
    item_t a;

    item_init(&a, 1);

    lh_list_t list;
    lh_list_init(&list);
    lh_list_sort(&list, by_key, lh_null);
    lh_test_check(test, lh_list_is_empty(&list));

    lh_list_push_back(&list, &a.node);
    lh_list_sort(&list, all_equal, lh_null);
    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 1);
    }
}

lh_void
list_insert_sorted_stable_by_key(lh_test_t *test)
{
    const int keys[] = {2, 1, 2, 0, 1};
    keyed_t items[5];
    const keyed_t *const expected[] = {&items[3], &items[1], &items[4], &items[0], &items[2]};
    lh_list_t list;

    lh_list_init(&list);
    for (int i = 0; i < 5; ++i)
    {
        items[i].key = keys[i];
        lh_list_node_init(&items[i].node);
        lh_list_insert_sorted(&list, &items[i].node, by_key, lh_null);
    }
    check_keyed(test, &list, expected, 5);
}

lh_void
list_sort_matches_stable_sort_for_many_sizes(lh_test_t *test)
{
    const int sizes[] = {2, 3, 5, 8, 17, 100, LIST_SORT_MAX};
    unsigned seed = 12345u;
    static keyed_t items[LIST_SORT_MAX];
    static const keyed_t *expected[LIST_SORT_MAX];

    for (lh_usize_t i_size = 0; i_size < sizeof(sizes) / sizeof(sizes[0]); ++i_size)
    {
        const int size = sizes[i_size];

        lh_list_t list;
        int count = 0;

        lh_list_init(&list);
        for (int i = 0; i < size; ++i)
        {
            seed = seed * 1103515245u + 12345u;
            items[i].key = (int)((seed >> 16) % (unsigned)LIST_KEYS); /* many ties */
            lh_list_node_init(&items[i].node);
            lh_list_push_back(&list, &items[i].node);
        }
        /* Key after key, each in the order of insertion. */
        for (int key = 0; key < LIST_KEYS; ++key)
        {
            for (int i = 0; i < size; ++i)
            {
                if (items[i].key == key)
                {
                    expected[count++] = &items[i];
                }
            }
        }
        lh_list_sort(&list, by_key, lh_null);
        lh_test_at(test, size);
        check_keyed(test, &list, expected, count);
    }
}

lh_void
list_entry_null_node_gives_null(lh_test_t *test)
{
    lh_list_t list;
    lh_list_init(&list);

    lh_test_check_eq(test, lh_list_entry(item_t, node, lh_list_get_first(&list)), lh_null);
}

lh_void
list_walk_removing_while_walking_with_next_read_first(lh_test_t *test)
{
    item_t a;

    item_init(&a, 1);
    item_t b;

    item_init(&b, 2);
    item_t c;

    item_init(&c, 3);
    item_t d;

    item_init(&d, 4);

    lh_list_t list;
    lh_list_init(&list);
    item_t *const all[] = {&a, &b, &c, &d};
    for (lh_usize_t i_item = 0; i_item < sizeof(all) / sizeof(all[0]); ++i_item)
    {
        item_t *item = all[i_item];

        lh_list_push_back(&list, &item->node);
    }
    /* Drop the even values. */
    for (lh_list_node_t *n = lh_list_get_first(&list), *next; n; n = next)
    {
        next = lh_list_get_next(&list, n);
        if (lh_list_entry(item_t, node, n)->value % 2 == 0)
        {
            lh_list_node_unlink(n);
        }
    }
    {
        const list_values_t row = values_forward(&list);

        lh_test_check_items_eq(test, row.items, row.count, int, 1, 3);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(list_init, is_empty),
    lh_test_entry_of(list_node_init, is_unlinked),
    lh_test_entry_of(list_push, keeps_order_both_ways),
    lh_test_entry_of(list_node_unlink, removes_from_the_middle),
    lh_test_entry_of(list_node_insert, after_and_before_an_element),
    lh_test_entry_of(list_pop, takes_from_either_end),
    lh_test_entry_of(list_get_at, counts_from_the_front),
    lh_test_entry_of(list_index_of, finds_position_or_invalid),
    lh_test_entry_of(list_node_move, within_and_across_lists),
    lh_test_entry_of(list_splice, joins_in_order_and_empties_the_other),
    lh_test_entry_of(list_clear, unlinks_every_node),
    lh_test_entry_of(list_sort, empty_and_single),
    lh_test_entry_of(list_insert_sorted, stable_by_key),
    lh_test_entry_of(list_sort, matches_stable_sort_for_many_sizes),
    lh_test_entry_of(list_entry, null_node_gives_null),
    lh_test_entry_of(list_walk, removing_while_walking_with_next_read_first),
};

const lh_test_list_t lh_core_list_tests = lh_test_list_initializer(entries);
