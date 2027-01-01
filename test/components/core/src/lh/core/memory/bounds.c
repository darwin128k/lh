#include <lh/core/memory.h>
#include <lh/core/memory/bounds.h>
#include <lh/core/memory/bounds/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

/* The tests name a range by its two ends; the API takes begin and size. */
lh_usize_t
bounds_span_size(const lh_void *begin, const lh_void *end)
{
    return (lh_usize_t)((const char *)end - (const char *)begin);
}

lh_memory_bounds_t
bounds_span(lh_void *begin, lh_void *end)
{
    lh_memory_bounds_t out;
    lh_memory_bounds_set(&out, begin, bounds_span_size(begin, end));
    return out;
}

lh_bool_t
bounds_is_span(const lh_memory_bounds_t *self, const lh_void *begin, const lh_void *end)
{
    const lh_memory_bounds_t other = bounds_span((lh_void *)begin, (lh_void *)end);
    return lh_memory_bounds_equals(self, &other);
}

lh_bool_t
bounds_contains_span(const lh_memory_bounds_t *self, const lh_void *begin, const lh_void *end)
{
    const lh_memory_bounds_t other = bounds_span((lh_void *)begin, (lh_void *)end);
    return lh_memory_bounds_contains(self, &other);
}

lh_bool_t
bounds_overlaps_span(const lh_memory_bounds_t *self, const lh_void *begin, const lh_void *end)
{
    const lh_memory_bounds_t other = bounds_span((lh_void *)begin, (lh_void *)end);
    return lh_memory_bounds_overlaps(self, &other);
}

lh_ptr
bounds_p(unsigned char *ptr)
{
    return lh_cast_static(lh_ptr, ptr);
}

lh_memory_bounds_t
bounds(lh_ptr begin, lh_ptr end)
{
    /* Any end, backward or null included: begin + size gives it back. */
    return (lh_memory_bounds_t){begin, lh_ptr_udiff(end, begin)};
}

lh_void
memory_bounds_getters_return_stored_endpoints(lh_test_t *test)
{
    unsigned char buf[4];
    lh_memory_bounds_t b = bounds(bounds_p(buf + 1), bounds_p(buf + 4));

    lh_test_check_eq(test, lh_memory_bounds_get_begin(&b), bounds_p(buf + 1));
    lh_test_check_eq(test, lh_memory_bounds_get_end(&b), bounds_p(buf + 4));
}

lh_void
memory_bounds_fields_read_and_write_through_getters_and_setters(lh_test_t *test)
{
    unsigned char buf[4] = {0};
    lh_memory_bounds_t b;
    lh_memory_bounds_init_empty(&b);

    lh_memory_bounds_set_begin(&b, bounds_p(buf + 1));
    lh_memory_bounds_set_size(&b, 2);
    lh_test_check_eq(test, lh_memory_bounds_get_begin(&b), bounds_p(buf + 1));
    lh_test_check_eq(test, lh_memory_bounds_get_size(&b), 2u);
    lh_test_check_eq(test, lh_memory_bounds_get_end(&b), bounds_p(buf + 3));
    lh_test_check_eq(test, lh_memory_bounds_get_size_v(&b), 2u);
}

lh_void
memory_bounds_by_size_copies_moves_and_finds(lh_test_t *test)
{
    unsigned char dst[4] = {0};
    const unsigned char src[3] = {7, 8, 9};
    lh_memory_bounds_t b = bounds(bounds_p(dst), bounds_p(dst + 4));

    lh_memory_bounds_copy_by_size(&b, lh_cast_static(lh_ptr, (unsigned char *)src), 3);
    lh_test_check_eq(test, dst[0], 7);
    lh_test_check_eq(test, dst[2], 9);
    lh_test_check_eq(test, dst[3], 0);

    lh_memory_bounds_move_by_size(&b, bounds_p(dst + 1), 2);
    lh_test_check_eq(test, dst[0], 8);
    lh_test_check_eq(test, dst[1], 9);

    lh_test_check_eq(test, lh_memory_bounds_find_by_size(&b, bounds_p(dst + 2), 1),
                     bounds_p(dst + 1));
    lh_test_check_eq(test, lh_memory_bounds_compare_by_size(&b, bounds_p(dst), 4), lh_null);
}

lh_void
memory_bounds_classification_distinguishes_states(lh_test_t *test)
{
    lh_memory_bounds_t empty = bounds(lh_null, lh_null);
    lh_test_check(test, lh_memory_bounds_is_uninitialized(&empty));
    lh_test_check(test, lh_memory_bounds_is_valid(&empty)); /* empty at null */
    lh_test_check(test, lh_memory_bounds_is_empty(&empty));

    // A null end leaves begin + size wrapping: set, but not valid.
    unsigned char buf[4];
    lh_memory_bounds_t null_end = bounds(bounds_p(buf), lh_null);
    lh_test_check(test, !lh_memory_bounds_is_uninitialized(&null_end));
    lh_test_check(test, !lh_memory_bounds_is_valid(&null_end));

    lh_memory_bounds_t forward = bounds(bounds_p(buf), bounds_p(buf + 4));
    lh_test_check(test, !lh_memory_bounds_is_uninitialized(&forward));
    lh_test_check(test, lh_memory_bounds_is_valid(&forward));

    // [x, x) is the empty range - valid, not a reversed/corrupted state.
    lh_memory_bounds_t equal = bounds(bounds_p(buf), bounds_p(buf));
    lh_test_check(test, lh_memory_bounds_is_valid(&equal));
    lh_test_check(test, lh_memory_bounds_is_empty(&equal));

    // An end before begin leaves begin + size wrapping too.
    lh_memory_bounds_t backward = bounds(bounds_p(buf + 4), bounds_p(buf));
    lh_test_check(test, !lh_memory_bounds_is_uninitialized(&backward));
    lh_test_check(test, !lh_memory_bounds_is_valid(&backward));
}

lh_void
memory_bounds_validated_access_returns_endpoints_and_size(lh_test_t *test)
{
    unsigned char buf[8];
    lh_memory_bounds_t b = bounds(bounds_p(buf + 1), bounds_p(buf + 5));

    lh_test_check_eq(test, lh_memory_bounds_get_begin_v(&b), bounds_p(buf + 1));
    lh_test_check_eq(test, lh_memory_bounds_get_end_v(&b), bounds_p(buf + 5));
    lh_test_check_eq(test, lh_memory_bounds_get_size(&b), 4u);
}

lh_void
memory_bounds_offsets_validate_half_open_offsets(lh_test_t *test)
{
    unsigned char buf[6];
    lh_memory_bounds_t b = bounds(bounds_p(buf + 1), bounds_p(buf + 5));

    lh_test_check(test, lh_memory_bounds_is_valid_offset(&b, 0));
    lh_test_check(test, lh_memory_bounds_is_valid_offset(&b, 3));
    lh_test_check(test, !lh_memory_bounds_is_valid_offset(&b, 4));

    lh_test_check_eq(test, lh_memory_bounds_get_offset_from_begin(&b, bounds_p(buf + 1)), 0u);
    lh_test_check_eq(test, lh_memory_bounds_get_offset_from_begin(&b, bounds_p(buf + 4)), 3u);
    lh_test_check_eq(test, lh_memory_bounds_get_offset_from_end(&b, bounds_p(buf + 4)), 0u);
    lh_test_check_eq(test, lh_memory_bounds_get_offset_from_end(&b, bounds_p(buf + 1)), 3u);
}

lh_void
memory_bounds_contains_uses_half_open_ranges(lh_test_t *test)
{
    unsigned char buf[8];
    lh_memory_bounds_t outer = bounds(bounds_p(buf + 1), bounds_p(buf + 6));
    lh_memory_bounds_t inner = bounds(bounds_p(buf + 2), bounds_p(buf + 5));

    lh_test_check(test, lh_memory_bounds_contains_ptr(&outer, bounds_p(buf + 1)));
    lh_test_check(test, lh_memory_bounds_contains_ptr(&outer, bounds_p(buf + 5)));
    lh_test_check(test, !lh_memory_bounds_contains_ptr(&outer, bounds_p(buf + 6)));

    lh_test_check(test, bounds_contains_span(&outer, bounds_p(buf + 2), bounds_p(buf + 5)));
    lh_test_check(test, !bounds_contains_span(&outer, bounds_p(buf), bounds_p(buf + 5)));
    lh_test_check(test, lh_memory_bounds_contains(&outer, &inner));
}

lh_void
memory_bounds_pointer_access_supports_offsets_from_both_ends(lh_test_t *test)
{
    unsigned char buf[5] = {10, 20, 30, 40, 50};
    lh_memory_bounds_t b = bounds(bounds_p(buf + 1), bounds_p(buf + 5));

    lh_test_check_eq(test, lh_memory_bounds_get_ptr_from_begin(&b, 0), bounds_p(buf + 1));
    lh_test_check_eq(test, lh_memory_bounds_get_ptr_from_begin(&b, 3), bounds_p(buf + 4));
    lh_test_check_eq(test, lh_memory_bounds_get_ptr_from_end(&b, 0), bounds_p(buf + 4));
    lh_test_check_eq(test, lh_memory_bounds_get_ptr_from_end(&b, 1), bounds_p(buf + 3));
    lh_test_check_eq(test, lh_memory_bounds_get_ptr(&b, 2), bounds_p(buf + 3));
    lh_test_check_eq(test, lh_memory_bounds_get_ptr(&b, -1), bounds_p(buf + 4));

    lh_test_check_eq(test, lh_memory_bounds_get_value_from_begin(&b, 0), 20);
    lh_test_check_eq(test, lh_memory_bounds_get_value_from_end(&b, 0), 50);
    lh_test_check_eq(test, lh_memory_bounds_get_value(&b, -2), 40);
    lh_test_check_eq(test, lh_memory_bounds_get_first_value(&b), 20);
    lh_test_check_eq(test, lh_memory_bounds_get_last_value(&b), 50);
}

lh_void
memory_bounds_set_value_writes_from_begin_offset(lh_test_t *test)
{
    unsigned char buf[4] = {1, 2, 3, 4};
    lh_memory_bounds_t b = bounds(bounds_p(buf), bounds_p(buf + 4));

    lh_memory_bounds_set_value(&b, 2, 99);

    lh_test_check_eq(test, buf[2], 99);
}

lh_void
memory_bounds_seek_supports_absolute_and_relative_offsets(lh_test_t *test)
{
    unsigned char buf[6] = {10, 20, 30, 40, 50, 60};
    lh_memory_bounds_t b = bounds(bounds_p(buf + 1), bounds_p(buf + 5));

    lh_test_check_eq(test, lh_memory_bounds_get_offset_from_ptr(&b, lh_null, 0), 0u);
    lh_test_check_eq(test, lh_memory_bounds_get_offset_from_ptr(&b, lh_null, -1), 3u);
    lh_test_check_eq(test, lh_memory_bounds_get_offset_from_ptr(&b, bounds_p(buf + 2), 2), 3u);
    lh_test_check_eq(test, lh_memory_bounds_get_offset_from_ptr(&b, bounds_p(buf + 3), -2), 0u);

    lh_test_check_eq(test, lh_memory_bounds_seek_ptr(&b, lh_null, 0), bounds_p(buf + 1));
    lh_test_check_eq(test, lh_memory_bounds_seek_ptr(&b, bounds_p(buf + 2), 2), bounds_p(buf + 4));
    lh_test_check_eq(test, lh_memory_bounds_seek_ptr(&b, bounds_p(buf + 4), 1), lh_null);
    lh_test_check_eq(test, lh_memory_bounds_next_ptr(&b, bounds_p(buf + 2)), bounds_p(buf + 3));
    lh_test_check_eq(test, lh_memory_bounds_prev_ptr(&b, bounds_p(buf + 2)), bounds_p(buf + 1));

    lh_test_check_eq(test, lh_memory_bounds_seek_value(&b, bounds_p(buf + 2)), 30);
    lh_test_check_eq(test, lh_memory_bounds_next_value(&b, bounds_p(buf + 2)), 40);
    lh_test_check_eq(test, lh_memory_bounds_prev_value(&b, bounds_p(buf + 2)), 20);
}

lh_void
memory_bounds_overlap_alignment_and_equality_reports_expected_values(lh_test_t *test)
{
    _Alignas(16) unsigned char buf[32];
    lh_memory_bounds_t left = bounds(bounds_p(buf), bounds_p(buf + 8));
    lh_memory_bounds_t touching = bounds(bounds_p(buf + 8), bounds_p(buf + 12));
    lh_memory_bounds_t overlapping = bounds(bounds_p(buf + 7), bounds_p(buf + 12));

    lh_test_check(test, bounds_overlaps_span(&left, bounds_p(buf + 7), bounds_p(buf + 9)));
    lh_test_check(test, !bounds_overlaps_span(&left, bounds_p(buf + 8), bounds_p(buf + 12)));
    lh_test_check(test, !lh_memory_bounds_overlaps(&left, &touching));
    lh_test_check(test, lh_memory_bounds_overlaps_v(&left, &overlapping));

    lh_test_check(test, lh_memory_bounds_is_multiple_of(&left, 8));
    lh_test_check(test, lh_memory_bounds_is_begin_aligned(&left, 16));
    lh_test_check(test, !lh_memory_bounds_is_aligned(&left, 16));

    lh_test_check(test, bounds_is_span(&left, bounds_p(buf), bounds_p(buf + 8)));
    lh_test_check(test, bounds_is_span(&left, bounds_p(buf), bounds_p(buf + 8)));
    lh_test_check(test, !lh_memory_bounds_equals(&left, &overlapping));
}

lh_void
memory_bounds_raw_copy_and_move_delegate_to_raw_operations(lh_test_t *test)
{
    unsigned char dst[4] = {0};
    unsigned char src[] = {1, 2, 3, 4, 5};
    lh_memory_bounds_t dst_bounds = bounds(bounds_p(dst), bounds_p(dst + 4));
    lh_memory_bounds_t src_bounds = bounds(bounds_p(src), bounds_p(src + 5));

    lh_test_check_eq(
        test,
        lh_memory_bounds_copy_by_size(&dst_bounds, bounds_p(src),
                                      bounds_span_size(bounds_p(src), bounds_p(src + 5))),
        bounds_p(dst + 4));
    lh_test_check_eq(test, dst[0], 1);
    lh_test_check_eq(test, dst[3], 4);

    unsigned char moved[4] = {0};
    lh_memory_bounds_t moved_bounds = bounds(bounds_p(moved), bounds_p(moved + 4));
    lh_test_check_eq(test, lh_memory_bounds_move(&moved_bounds, &src_bounds), bounds_p(moved + 4));
    lh_test_check_eq(test, moved[0], 1);
    lh_test_check_eq(test, moved[3], 4);

    unsigned char moved_range[2] = {0};
    lh_memory_bounds_t moved_range_bounds =
        bounds(bounds_p(moved_range), bounds_p(moved_range + 2));
    lh_test_check_eq(
        test,
        lh_memory_bounds_move_by_size(&moved_range_bounds, bounds_p(src + 1),
                                      bounds_span_size(bounds_p(src + 1), bounds_p(src + 4))),
        bounds_p(moved_range + 2));
    lh_test_check_eq(test, moved_range[0], 2);
    lh_test_check_eq(test, moved_range[1], 3);
}

lh_void
memory_bounds_raw_search_and_compare_delegate_to_raw_operations(lh_test_t *test)
{
    unsigned char hay[] = {'a', 'b', 'a', 'b', 'c'};
    unsigned char needle[] = {'a', 'b'};
    unsigned char mismatch[] = {'a', 'x'};
    lh_memory_bounds_t hay_bounds = bounds(bounds_p(hay), bounds_p(hay + 5));
    lh_memory_bounds_t needle_bounds = bounds(bounds_p(needle), bounds_p(needle + 2));
    lh_memory_bounds_t mismatch_bounds = bounds(bounds_p(mismatch), bounds_p(mismatch + 2));

    lh_test_check_eq(
        test,
        lh_memory_bounds_find_by_size(&hay_bounds, bounds_p(needle),
                                      bounds_span_size(bounds_p(needle), bounds_p(needle + 2))),
        bounds_p(hay));
    lh_test_check_eq(test, lh_memory_bounds_find(&hay_bounds, &needle_bounds), bounds_p(hay));
    lh_test_check_eq(
        test,
        lh_memory_bounds_rfind_by_size(&hay_bounds, bounds_p(needle),
                                       bounds_span_size(bounds_p(needle), bounds_p(needle + 2))),
        bounds_p(hay + 2));
    lh_test_check_eq(test, lh_memory_bounds_rfind(&hay_bounds, &needle_bounds), bounds_p(hay + 2));

    lh_test_check_eq(
        test,
        lh_memory_bounds_compare_by_size(&hay_bounds, bounds_p(needle),
                                         bounds_span_size(bounds_p(needle), bounds_p(needle + 2))),
        lh_null);
    lh_test_check_eq(test, lh_memory_bounds_compare(&hay_bounds, &mismatch_bounds),
                     bounds_p(hay + 1));
    lh_test_check_eq(
        test,
        lh_memory_bounds_rcompare_by_size(&hay_bounds, bounds_p(needle),
                                          bounds_span_size(bounds_p(needle), bounds_p(needle + 2))),
        bounds_p(hay + 4));
    lh_test_check_eq(test, lh_memory_bounds_rcompare(&hay_bounds, &needle_bounds),
                     bounds_p(hay + 4));
}

lh_void
memory_bounds_raw_fill_fills_with_value_and_pattern(lh_test_t *test)
{
    unsigned char dst[5] = {0};
    unsigned char pattern[] = {1, 2};
    lh_memory_bounds_t dst_bounds = bounds(bounds_p(dst), bounds_p(dst + 5));
    lh_memory_bounds_t pattern_bounds = bounds(bounds_p(pattern), bounds_p(pattern + 2));

    lh_test_check_eq(test, lh_memory_bounds_fill(&dst_bounds, 0x7E), bounds_p(dst + 5));
    lh_test_check_eq(test, dst[0], 0x7E);
    lh_test_check_eq(test, dst[4], 0x7E);

    lh_test_check_eq(
        test,
        lh_memory_set_pattern(lh_memory_bounds_get_begin(&dst_bounds),
                              lh_memory_bounds_get_size(&dst_bounds), bounds_p(pattern),
                              bounds_span_size(bounds_p(pattern), bounds_p(pattern + 2))),
        bounds_p(dst + 5));
    lh_test_check_eq(test, dst[0], 1);
    lh_test_check_eq(test, dst[1], 2);
    lh_test_check_eq(test, dst[2], 1);

    lh_test_check_eq(test, lh_memory_bounds_fill_pattern(&dst_bounds, &pattern_bounds),
                     bounds_p(dst + 5));
    lh_test_check_eq(test, dst[3], 2);
    lh_test_check_eq(test, dst[4], 1);
}

lh_void
memory_bounds_mutation_clears_assigns_sets_and_initializes(lh_test_t *test)
{
    lh_memory_bounds_t b = bounds(lh_null, lh_null);
    unsigned char buf[8];
    lh_memory_bounds_t other = bounds(bounds_p(buf + 1), bounds_p(buf + 5));

    lh_memory_bounds_assign_v(&b, &other);
    lh_test_check(test, lh_memory_bounds_equals(&b, &other));

    lh_memory_bounds_clear(&b);
    lh_test_check(test, bounds_is_span(&b, lh_null, lh_null));

    lh_memory_bounds_set_v(&b, bounds_p(buf), bounds_span_size(bounds_p(buf), bounds_p(buf + 4)));
    lh_test_check(test, bounds_is_span(&b, bounds_p(buf), bounds_p(buf + 4)));

    lh_memory_bounds_set(&b, bounds_p(buf + 2), 3);
    lh_test_check(test, bounds_is_span(&b, bounds_p(buf + 2), bounds_p(buf + 5)));

    lh_memory_bounds_init(&b, bounds_p(buf), bounds_span_size(bounds_p(buf), bounds_p(buf + 2)));
    lh_test_check(test, bounds_is_span(&b, bounds_p(buf), bounds_p(buf + 2)));

    lh_memory_bounds_init(&b, bounds_p(buf + 1), 2);
    lh_test_check(test, bounds_is_span(&b, bounds_p(buf + 1), bounds_p(buf + 3)));

    lh_memory_bounds_init_empty(&b);
    lh_test_check(test, lh_memory_bounds_is_uninitialized(&b));

    lh_memory_bounds_init_by_other(&b, &other);
    lh_test_check(test, lh_memory_bounds_equals(&b, &other));
}

lh_void
memory_bounds_assign_copies_state_without_validation(lh_test_t *test)
{
    unsigned char buf[8];
    lh_memory_bounds_t b = bounds(bounds_p(buf), bounds_p(buf + 4));
    lh_memory_bounds_t empty = lh_memory_bounds_empty_initializer();

    lh_memory_bounds_assign(&b, &empty);
    lh_test_check(test, lh_memory_bounds_is_uninitialized(&b));
}

lh_void
memory_bounds_make_returns_validated_values(lh_test_t *test)
{
    unsigned char buf[8];

    lh_memory_bounds_t by_end;
    lh_memory_bounds_init(lh_addr_of(by_end), bounds_p(buf),
                          bounds_span_size(bounds_p(buf), bounds_p(buf + 4)));
    lh_test_check(test, bounds_is_span(&by_end, bounds_p(buf), bounds_p(buf + 4)));

    lh_memory_bounds_t by_size;
    lh_memory_bounds_init(lh_addr_of(by_size), bounds_p(buf + 1), 3);
    lh_test_check(test, bounds_is_span(&by_size, bounds_p(buf + 1), bounds_p(buf + 4)));

    lh_memory_bounds_t empty;

    lh_memory_bounds_init_empty(lh_addr_of(empty));
    lh_test_check(test, bounds_is_span(&empty, lh_null, lh_null));
}

lh_void
memory_bounds_swap_swaps_and_clears(lh_test_t *test)
{
    unsigned char buf[8];
    lh_memory_bounds_t a = bounds(bounds_p(buf), bounds_p(buf + 2));
    lh_memory_bounds_t b = bounds(bounds_p(buf + 4), bounds_p(buf + 8));

    lh_memory_bounds_swap_v(&a, &b);
    lh_test_check(test, bounds_is_span(&a, bounds_p(buf + 4), bounds_p(buf + 8)));
    lh_test_check(test, bounds_is_span(&b, bounds_p(buf), bounds_p(buf + 2)));

    lh_memory_bounds_swap_and_clear(&a, &b);
    lh_test_check(test, bounds_is_span(&a, bounds_p(buf), bounds_p(buf + 2)));
    lh_test_check(test, bounds_is_span(&b, lh_null, lh_null));
}

lh_void
memory_bounds_get_begin_v_accepts_empty_at_null(lh_test_t *test)
{
    lh_memory_bounds_t v = bounds(lh_null, lh_null);

    lh_test_check_eq(test, lh_memory_bounds_get_begin_v(&v), lh_null);
}

lh_void
memory_bounds_make_v_rejects_invalid_range_death(lh_test_t *test)
{
    lh_memory_bounds_t v;

    lh_test_check_death_of_assert(test, lh_memory_bounds_init(lh_addr_of(v), lh_null, 4));
}

lh_void
memory_bounds_init_rejects_null_with_bytes_death(lh_test_t *test)
{
    lh_memory_bounds_t v;

    lh_test_check_death_of_assert(test, lh_memory_bounds_init(lh_addr_of(v), lh_null, 4));
}

lh_void
memory_bounds_init_accepts_empty(lh_test_t *test)
{
    unsigned char buf[1] = {0};
    lh_memory_bounds_t v;

    lh_memory_bounds_init(lh_addr_of(v), bounds_p(buf), 0);
    lh_test_check(test, lh_memory_bounds_is_empty(&v));
    lh_memory_bounds_init(lh_addr_of(v), lh_null, 0);
    lh_test_check(test, lh_memory_bounds_is_empty(&v));
}

lh_void
memory_bounds_make_by_size_rejects_null_begin_death(lh_test_t *test)
{
    lh_memory_bounds_t v;

    lh_test_check_death_of_assert(test, lh_memory_bounds_init(lh_addr_of(v), lh_null, 1));
}

lh_void
memory_bounds_next_value_rejects_end_boundary_death(lh_test_t *test)
{
    unsigned char buf[2] = {1, 2};
    lh_memory_bounds_t b = bounds(bounds_p(buf), bounds_p(buf + 2));

    lh_test_check_death_of_assert(test,
                                  (lh_void)lh_memory_bounds_next_value(&b, bounds_p(buf + 1)));
}

lh_void
memory_bounds_as_view_same_memory_read_only(lh_test_t *test)
{
    lh_byte_t buf[16] = {7};
    lh_memory_bounds_t b;
    lh_memory_bounds_init(lh_addr_of(b), buf, sizeof(buf));
    lh_memory_view_t v;

    lh_memory_bounds_as_view(&b, &v);

    lh_test_check_eq(test, lh_memory_view_get_begin(&v), (const lh_void *)buf);
    lh_test_check_eq(test, lh_memory_view_get_end(&v), (const lh_void *)(buf + 16));
    lh_test_check_eq(test, lh_memory_view_get_size(&v), 16u);
    lh_test_check_eq(test, lh_memory_view_get_value_from_begin(&v, 0), 7);
}

lh_void
memory_bounds_as_view_empty_stays_empty(lh_test_t *test)
{
    lh_memory_bounds_t b;

    lh_memory_bounds_init_empty(lh_addr_of(b));
    lh_memory_view_t v;

    lh_memory_bounds_as_view(&b, &v);

    lh_test_check(test, lh_memory_view_is_empty(&v));
}

lh_void
memory_bounds_as_view_death_null_self(lh_test_t *test)
{
    lh_memory_view_t as_view;

    lh_test_check_death_of_assert(test, lh_memory_bounds_as_view(lh_null, &as_view));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_bounds_getters, return_stored_endpoints),
    lh_test_entry_of(memory_bounds_fields, read_and_write_through_getters_and_setters),
    lh_test_entry_of(memory_bounds_by_size, copies_moves_and_finds),
    lh_test_entry_of(memory_bounds_classification, distinguishes_states),
    lh_test_entry_of(memory_bounds_validated_access, returns_endpoints_and_size),
    lh_test_entry_of(memory_bounds_offsets, validate_half_open_offsets),
    lh_test_entry_of(memory_bounds_contains, uses_half_open_ranges),
    lh_test_entry_of(memory_bounds_pointer_access, supports_offsets_from_both_ends),
    lh_test_entry_of(memory_bounds_set_value, writes_from_begin_offset),
    lh_test_entry_of(memory_bounds_seek, supports_absolute_and_relative_offsets),
    lh_test_entry_of(memory_bounds_overlap_alignment_and_equality, reports_expected_values),
    lh_test_entry_of(memory_bounds_raw_copy_and_move, delegate_to_raw_operations),
    lh_test_entry_of(memory_bounds_raw_search_and_compare, delegate_to_raw_operations),
    lh_test_entry_of(memory_bounds_raw_fill, fills_with_value_and_pattern),
    lh_test_entry_of(memory_bounds_mutation, clears_assigns_sets_and_initializes),
    lh_test_entry_of(memory_bounds_assign, copies_state_without_validation),
    lh_test_entry_of(memory_bounds_make, returns_validated_values),
    lh_test_entry_of(memory_bounds_swap, swaps_and_clears),
    lh_test_entry_of(memory_bounds_get_begin_v, accepts_empty_at_null),
    lh_test_entry_of(memory_bounds_make_v, rejects_invalid_range_death),
    lh_test_entry_of(memory_bounds_init, rejects_null_with_bytes_death),
    lh_test_entry_of(memory_bounds_init, accepts_empty),
    lh_test_entry_of(memory_bounds_make_by_size, rejects_null_begin_death),
    lh_test_entry_of(memory_bounds_next_value, rejects_end_boundary_death),
    lh_test_entry_of(memory_bounds_as_view, same_memory_read_only),
    lh_test_entry_of(memory_bounds_as_view, empty_stays_empty),
    lh_test_entry_of(memory_bounds_as_view_death, null_self),
};

const lh_test_list_t lh_core_memory_bounds_tests = lh_test_list_initializer(entries);
