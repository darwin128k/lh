#include <lh/core/memory/view.h>
#include <lh/core/memory/view/initializer.h>
#include <lh/core/offset/limits.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

/* The tests name a range by its two ends; the API takes begin and size. */
lh_usize_t
view_span_size(const lh_void *begin, const lh_void *end)
{
    return (lh_usize_t)((const char *)end - (const char *)begin);
}

lh_memory_view_t
view_span(const lh_void *begin, const lh_void *end)
{
    lh_memory_view_t out;
    lh_memory_view_set(&out, begin, view_span_size(begin, end));
    return out;
}

lh_bool_t
view_is_span(const lh_memory_view_t *self, const lh_void *begin, const lh_void *end)
{
    const lh_memory_view_t other = view_span((const lh_void *)begin, (const lh_void *)end);
    return lh_memory_view_equals(self, &other);
}

lh_bool_t
view_contains_span(const lh_memory_view_t *self, const lh_void *begin, const lh_void *end)
{
    const lh_memory_view_t other = view_span((const lh_void *)begin, (const lh_void *)end);
    return lh_memory_view_contains(self, &other);
}

lh_bool_t
view_overlaps_span(const lh_memory_view_t *self, const lh_void *begin, const lh_void *end)
{
    const lh_memory_view_t other = view_span((const lh_void *)begin, (const lh_void *)end);
    return lh_memory_view_overlaps(self, &other);
}

lh_void
take_first_span(const lh_void *begin, const lh_void *end, lh_usize_t n, lh_memory_view_t *out)
{
    const lh_memory_view_t whole = view_span(begin, end);
    lh_memory_view_from_begin(&whole, n, out);
}

lh_void
take_last_span(const lh_void *begin, const lh_void *end, lh_usize_t n, lh_memory_view_t *out)
{
    const lh_memory_view_t whole = view_span(begin, end);
    lh_memory_view_from_end(&whole, n, out);
}

const lh_ptr
view_p(const unsigned char *ptr)
{
    return lh_cast_static(const lh_ptr, ptr);
}

lh_memory_view_t
view_view(const lh_ptr begin, const lh_ptr end)
{
    /* Any end, backward or null included: begin + size gives it back. */
    return (lh_memory_view_t){begin, lh_ptr_udiff(end, begin)};
}

lh_void
memory_view_getters_return_stored_endpoints(lh_test_t *test)
{
    const unsigned char buf[4] = {0};
    lh_memory_view_t v = view_view(view_p(buf + 1), view_p(buf + 4));

    lh_test_check_eq(test, lh_memory_view_get_begin(&v), view_p(buf + 1));
    lh_test_check_eq(test, lh_memory_view_get_end(&v), view_p(buf + 4));
}

lh_void
memory_view_classification_distinguishes_states(lh_test_t *test)
{
    const unsigned char buf[4] = {0};

    lh_memory_view_t empty = view_view(lh_null, lh_null);
    lh_test_check(test, lh_memory_view_is_uninitialized(&empty));
    lh_test_check(test, lh_memory_view_is_valid(&empty)); /* empty at null */
    lh_test_check(test, lh_memory_view_is_empty(&empty));

    // A null end leaves begin + size wrapping: set, but not valid.
    lh_memory_view_t null_end = view_view(view_p(buf), lh_null);
    lh_test_check(test, !lh_memory_view_is_uninitialized(&null_end));
    lh_test_check(test, !lh_memory_view_is_valid(&null_end));

    lh_memory_view_t forward = view_view(view_p(buf), view_p(buf + 4));
    lh_test_check(test, !lh_memory_view_is_uninitialized(&forward));
    lh_test_check(test, lh_memory_view_is_valid(&forward));

    // [x, x) is the empty range - valid, not a reversed/corrupted state.
    lh_memory_view_t equal = view_view(view_p(buf), view_p(buf));
    lh_test_check(test, lh_memory_view_is_valid(&equal));
    lh_test_check(test, lh_memory_view_is_empty(&equal));

    // An end before begin leaves begin + size wrapping too.
    lh_memory_view_t backward = view_view(view_p(buf + 4), view_p(buf));
    lh_test_check(test, !lh_memory_view_is_uninitialized(&backward));
    lh_test_check(test, !lh_memory_view_is_valid(&backward));
}

lh_void
memory_view_validated_access_returns_endpoints_and_size(lh_test_t *test)
{
    const unsigned char buf[8] = {0};
    lh_memory_view_t v = view_view(view_p(buf + 1), view_p(buf + 5));

    lh_test_check_eq(test, lh_memory_view_get_begin_v(&v), view_p(buf + 1));
    lh_test_check_eq(test, lh_memory_view_get_end_v(&v), view_p(buf + 5));
    lh_test_check_eq(test, lh_memory_view_get_size(&v), 4u);
}

lh_void
memory_view_offsets_validate_half_open_offsets(lh_test_t *test)
{
    const unsigned char buf[6] = {0};
    lh_memory_view_t v = view_view(view_p(buf + 1), view_p(buf + 5));

    lh_test_check(test, lh_memory_view_is_valid_offset(&v, 0));
    lh_test_check(test, lh_memory_view_is_valid_offset(&v, 3));
    lh_test_check(test, !lh_memory_view_is_valid_offset(&v, 4));

    lh_test_check_eq(test, lh_memory_view_get_offset_from_begin(&v, view_p(buf + 1)), 0u);
    lh_test_check_eq(test, lh_memory_view_get_offset_from_begin(&v, view_p(buf + 4)), 3u);
    lh_test_check_eq(test, lh_memory_view_get_offset_from_end(&v, view_p(buf + 4)), 0u);
    lh_test_check_eq(test, lh_memory_view_get_offset_from_end(&v, view_p(buf + 1)), 3u);
}

lh_void
memory_view_contains_uses_half_open_ranges(lh_test_t *test)
{
    const unsigned char buf[8] = {0};
    lh_memory_view_t outer = view_view(view_p(buf + 1), view_p(buf + 6));
    lh_memory_view_t inner = view_view(view_p(buf + 2), view_p(buf + 5));

    lh_test_check(test, lh_memory_view_contains_ptr(&outer, view_p(buf + 1)));
    lh_test_check(test, lh_memory_view_contains_ptr(&outer, view_p(buf + 5)));
    lh_test_check(test, !lh_memory_view_contains_ptr(&outer, view_p(buf + 6)));

    lh_test_check(test, view_contains_span(&outer, view_p(buf + 2), view_p(buf + 5)));
    lh_test_check(test, !view_contains_span(&outer, view_p(buf), view_p(buf + 5)));
    lh_test_check(test, lh_memory_view_contains(&outer, &inner));
}

lh_void
memory_view_pointer_access_supports_offsets_from_both_ends(lh_test_t *test)
{
    const unsigned char buf[5] = {10, 20, 30, 40, 50};
    lh_memory_view_t v = view_view(view_p(buf + 1), view_p(buf + 5));

    lh_test_check_eq(test, lh_memory_view_get_ptr_from_begin(&v, 0), view_p(buf + 1));
    lh_test_check_eq(test, lh_memory_view_get_ptr_from_begin(&v, 3), view_p(buf + 4));
    lh_test_check_eq(test, lh_memory_view_get_ptr_from_end(&v, 0), view_p(buf + 4));
    lh_test_check_eq(test, lh_memory_view_get_ptr_from_end(&v, 1), view_p(buf + 3));
    lh_test_check_eq(test, lh_memory_view_get_ptr(&v, 2), view_p(buf + 3));
    lh_test_check_eq(test, lh_memory_view_get_ptr(&v, -1), view_p(buf + 4));

    lh_test_check_eq(test, lh_memory_view_get_value_from_begin(&v, 0), 20);
    lh_test_check_eq(test, lh_memory_view_get_value_from_end(&v, 0), 50);
    lh_test_check_eq(test, lh_memory_view_get_value(&v, -2), 40);
    lh_test_check_eq(test, lh_memory_view_get_first_value(&v), 20);
    lh_test_check_eq(test, lh_memory_view_get_last_value(&v), 50);
}

lh_void
memory_view_seek_supports_absolute_and_relative_offsets(lh_test_t *test)
{
    const unsigned char buf[6] = {10, 20, 30, 40, 50, 60};
    lh_memory_view_t v = view_view(view_p(buf + 1), view_p(buf + 5));

    lh_test_check_eq(test, lh_memory_view_get_offset_from_ptr(&v, lh_null, 0), 0u);
    lh_test_check_eq(test, lh_memory_view_get_offset_from_ptr(&v, lh_null, -1), 3u);
    lh_test_check_eq(test, lh_memory_view_get_offset_from_ptr(&v, view_p(buf + 2), 2), 3u);
    lh_test_check_eq(test, lh_memory_view_get_offset_from_ptr(&v, view_p(buf + 3), -2), 0u);

    lh_test_check_eq(test, lh_memory_view_seek_ptr(&v, lh_null, 0), view_p(buf + 1));
    lh_test_check_eq(test, lh_memory_view_seek_ptr(&v, view_p(buf + 2), 2), view_p(buf + 4));
    lh_test_check_eq(test, lh_memory_view_seek_ptr(&v, view_p(buf + 4), 1), lh_null);
    lh_test_check_eq(test, lh_memory_view_next_ptr(&v, view_p(buf + 2)), view_p(buf + 3));
    lh_test_check_eq(test, lh_memory_view_prev_ptr(&v, view_p(buf + 2)), view_p(buf + 1));

    lh_test_check_eq(test, lh_memory_view_seek_value(&v, view_p(buf + 2)), 30);
    lh_test_check_eq(test, lh_memory_view_next_value(&v, view_p(buf + 2)), 40);
    lh_test_check_eq(test, lh_memory_view_prev_value(&v, view_p(buf + 2)), 20);
}

lh_void
memory_view_overlap_alignment_and_equality_reports_expected_values(lh_test_t *test)
{
    _Alignas(16) const unsigned char buf[32] = {0};
    lh_memory_view_t left = view_view(view_p(buf), view_p(buf + 8));
    lh_memory_view_t touching = view_view(view_p(buf + 8), view_p(buf + 12));
    lh_memory_view_t overlapping = view_view(view_p(buf + 7), view_p(buf + 12));

    lh_test_check(test, view_overlaps_span(&left, view_p(buf + 7), view_p(buf + 9)));
    lh_test_check(test, !view_overlaps_span(&left, view_p(buf + 8), view_p(buf + 12)));
    lh_test_check(test, !lh_memory_view_overlaps(&left, &touching));
    lh_test_check(test, lh_memory_view_overlaps_v(&left, &overlapping));

    lh_test_check(test, lh_memory_view_is_multiple_of(&left, 4));
    lh_test_check(test, lh_memory_view_is_multiple_of(&left, 8));
    lh_test_check(test, lh_memory_view_is_begin_aligned(&left, 16));
    lh_test_check(test, !lh_memory_view_is_aligned(&left, 16));

    lh_test_check(test, view_is_span(&left, view_p(buf), view_p(buf + 8)));
    lh_test_check(test, view_is_span(&left, view_p(buf), view_p(buf + 8)));
    lh_test_check(test, !lh_memory_view_equals(&left, &overlapping));
}

lh_void
memory_view_raw_search_and_compare_delegate_to_raw_operations(lh_test_t *test)
{
    const unsigned char hay[] = {'a', 'b', 'a', 'b', 'c'};
    const unsigned char needle[] = {'a', 'b'};
    const unsigned char mismatch[] = {'a', 'x'};
    lh_memory_view_t hay_view = view_view(view_p(hay), view_p(hay + 5));
    lh_memory_view_t needle_view = view_view(view_p(needle), view_p(needle + 2));
    lh_memory_view_t mismatch_view = view_view(view_p(mismatch), view_p(mismatch + 2));

    lh_test_check_eq(
        test,
        lh_memory_view_find_by_size(&hay_view, view_p(needle),
                                    view_span_size(view_p(needle), view_p(needle + 2))),
        view_p(hay));
    lh_test_check_eq(test, lh_memory_view_find(&hay_view, &needle_view), view_p(hay));
    lh_test_check_eq(
        test,
        lh_memory_view_rfind_by_size(&hay_view, view_p(needle),
                                     view_span_size(view_p(needle), view_p(needle + 2))),
        view_p(hay + 2));
    lh_test_check_eq(test, lh_memory_view_rfind(&hay_view, &needle_view), view_p(hay + 2));

    lh_test_check_eq(
        test,
        lh_memory_view_compare_by_size(&hay_view, view_p(needle),
                                       view_span_size(view_p(needle), view_p(needle + 2))),
        lh_null);
    lh_test_check_eq(test, lh_memory_view_compare(&hay_view, &mismatch_view), view_p(hay + 1));
    lh_test_check_eq(
        test,
        lh_memory_view_rcompare_by_size(&hay_view, view_p(needle),
                                        view_span_size(view_p(needle), view_p(needle + 2))),
        view_p(hay + 4));
    lh_test_check_eq(test, lh_memory_view_rcompare(&hay_view, &needle_view), view_p(hay + 4));
}

lh_void
memory_view_empty_operands_answer_instead_of_dying(lh_test_t *test)
{
    const unsigned char buf[4] = {1, 2, 3, 4};
    lh_memory_view_t empty;
    lh_memory_view_t hay = view_view(view_p(buf), view_p(buf + 4));
    lh_memory_view_t needle = view_view(view_p(buf), view_p(buf + 2));

    /* The uninitialized empty view: a null begin and no bytes. */
    lh_memory_view_init_empty(lh_addr_of(empty));

    /* Search: an empty haystack holds no non-empty needle. */
    lh_test_check_eq(test, lh_memory_view_find(&empty, &needle), lh_null);
    lh_test_check_eq(test, lh_memory_view_rfind(&empty, &needle), lh_null);
    lh_test_check_eq(test, lh_memory_view_find_by_size(&empty, view_p(buf), 2), lh_null);
    lh_test_check_eq(test, lh_memory_view_rfind_by_size(&empty, view_p(buf), 2), lh_null);

    /* An empty needle matches at offset 0 of any haystack, the empty one included —
     * there the answer is the haystack's own null begin. */
    lh_test_check_eq(test, lh_memory_view_find(&hay, &empty), view_p(buf));
    lh_test_check_eq(test, lh_memory_view_rfind(&hay, &empty), view_p(buf));
    lh_test_check_eq(test, lh_memory_view_find_by_size(&hay, lh_null, 0), view_p(buf));
    lh_test_check_eq(test, lh_memory_view_rfind_by_size(&hay, lh_null, 0), view_p(buf));
    lh_test_check_eq(test, lh_memory_view_find(&empty, &empty), lh_null);
    lh_test_check_eq(test, lh_memory_view_rfind(&empty, &empty), lh_null);

    /* Compare: nothing to read, so equal whatever the begins are. */
    lh_test_check_eq(test, lh_memory_view_compare(&empty, &empty), lh_null);
    lh_test_check_eq(test, lh_memory_view_rcompare(&empty, &empty), lh_null);
    lh_test_check_eq(test, lh_memory_view_compare(&empty, &needle), lh_null);
    lh_test_check_eq(test, lh_memory_view_rcompare(&empty, &needle), lh_null);
    lh_test_check_eq(test, lh_memory_view_compare(&hay, &empty), lh_null);
    lh_test_check_eq(test, lh_memory_view_rcompare(&hay, &empty), lh_null);
    lh_test_check_eq(test, lh_memory_view_compare_by_size(&hay, lh_null, 0), lh_null);
    lh_test_check_eq(test, lh_memory_view_rcompare_by_size(&hay, lh_null, 0), lh_null);
}

lh_void
memory_view_mutation_clears_assigns_sets_and_initializes(lh_test_t *test)
{
    const unsigned char buf[8] = {0};
    lh_memory_view_t v = view_view(lh_null, lh_null);
    lh_memory_view_t other = view_view(view_p(buf + 1), view_p(buf + 5));

    lh_memory_view_assign_v(&v, &other);
    lh_test_check(test, lh_memory_view_equals(&v, &other));

    lh_memory_view_clear(&v);
    lh_test_check(test, view_is_span(&v, lh_null, lh_null));

    lh_memory_view_set_v(&v, view_p(buf), view_span_size(view_p(buf), view_p(buf + 4)));
    lh_test_check(test, view_is_span(&v, view_p(buf), view_p(buf + 4)));

    lh_memory_view_set(&v, view_p(buf + 2), 3);
    lh_test_check(test, view_is_span(&v, view_p(buf + 2), view_p(buf + 5)));

    lh_memory_view_init(&v, view_p(buf), view_span_size(view_p(buf), view_p(buf + 2)));
    lh_test_check(test, view_is_span(&v, view_p(buf), view_p(buf + 2)));

    lh_memory_view_init(&v, view_p(buf + 1), 2);
    lh_test_check(test, view_is_span(&v, view_p(buf + 1), view_p(buf + 3)));

    lh_memory_view_init_empty(&v);
    lh_test_check(test, lh_memory_view_is_uninitialized(&v));

    lh_memory_view_init_by_other(&v, &other);
    lh_test_check(test, lh_memory_view_equals(&v, &other));
}

lh_void
memory_view_make_returns_validated_values(lh_test_t *test)
{
    const unsigned char buf[8] = {0};

    lh_memory_view_t by_end;
    lh_memory_view_init(lh_addr_of(by_end), view_p(buf),
                        view_span_size(view_p(buf), view_p(buf + 4)));
    lh_test_check(test, view_is_span(&by_end, view_p(buf), view_p(buf + 4)));

    lh_memory_view_t by_size;
    lh_memory_view_init(lh_addr_of(by_size), view_p(buf + 1), 3);
    lh_test_check(test, view_is_span(&by_size, view_p(buf + 1), view_p(buf + 4)));

    lh_memory_view_t empty;

    lh_memory_view_init_empty(lh_addr_of(empty));
    lh_test_check(test, view_is_span(&empty, lh_null, lh_null));
}

lh_void
memory_view_empty_range_reports_zero_size_and_no_containment(lh_test_t *test)
{
    const unsigned char buf[4] = {1, 2, 3, 4};
    lh_memory_view_t empty = view_view(view_p(buf), view_p(buf));
    lh_memory_view_t other = view_view(view_p(buf), view_p(buf + 2));

    lh_test_check(test, lh_memory_view_is_valid(&empty));
    lh_test_check_eq(test, lh_memory_view_get_size(&empty), 0u);
    lh_test_check(test, lh_memory_view_is_empty(&empty));
    lh_test_check(test, !lh_memory_view_is_valid_offset(&empty, 0));
    lh_test_check(test, !lh_memory_view_contains_ptr(&empty, view_p(buf)));
    lh_test_check(test, view_contains_span(&empty, view_p(buf), view_p(buf)));
    lh_test_check(test, !lh_memory_view_contains(&empty, &other));
    lh_test_check(test, !lh_memory_view_overlaps(&empty, &other));
    lh_test_check(test, !view_overlaps_span(&empty, view_p(buf), view_p(buf + 1)));
    lh_test_check(test, lh_memory_view_is_multiple_of(&empty, 4));
    lh_test_check_eq(test,
                     lh_memory_view_find_by_size(&empty, view_p(buf),
                                                 view_span_size(view_p(buf), view_p(buf + 1))),
                     lh_null);
    /* An empty needle matches at offset 0: the answer is the begin of the haystack,
     * `other` here — not the needle pointer. */
    lh_test_check_eq(test,
                     lh_memory_view_find_by_size(&other, view_p(buf + 1),
                                                 view_span_size(view_p(buf + 1), view_p(buf + 1))),
                     view_p(buf));
    lh_test_check_eq(test,
                     lh_memory_view_rfind_by_size(&other, view_p(buf + 1),
                                                  view_span_size(view_p(buf + 1), view_p(buf + 1))),
                     view_p(buf));

    lh_memory_view_t taken;

    take_first_span(view_p(buf), view_p(buf), 0, &taken);
    lh_test_check(test, view_is_span(&taken, view_p(buf), view_p(buf)));
    lh_memory_view_t dropped;

    lh_memory_view_drop_first(&empty, 0, &dropped);
    lh_test_check(test, view_is_span(&dropped, view_p(buf), view_p(buf)));
}

lh_void
memory_view_one_byte_shifts_end_offsets_by_one(lh_test_t *test)
{
    _Alignas(16) const unsigned char buf[16] = {9, 8, 7};
    lh_memory_view_t byte = view_view(view_p(buf), view_p(buf + 1));

    lh_test_check_eq(test, lh_memory_view_get_size(&byte), 1u);
    lh_test_check_eq(test, lh_memory_view_get_ptr_from_end(&byte, 0), view_p(buf));
    lh_test_check_eq(test, lh_memory_view_get_offset_from_end(&byte, view_p(buf)), 0u);
    lh_test_check_eq(test, lh_memory_view_get_last_value(&byte), 9);
    lh_test_check(test, lh_memory_view_contains_ptr(&byte, view_p(buf)));
    lh_test_check(test, !lh_memory_view_contains_ptr(&byte, view_p(buf + 1)));
    lh_test_check(test, lh_memory_view_is_begin_aligned(&byte, 16));
    lh_test_check(test, !lh_memory_view_is_aligned(&byte, 16));

    lh_memory_view_t empty = view_view(view_p(buf), view_p(buf));
    lh_test_check(test, lh_memory_view_is_aligned(&empty, 16));
}

lh_void
memory_view_seek_returns_null_past_either_end(lh_test_t *test)
{
    const unsigned char buf[4] = {10, 20, 30, 40};
    lh_memory_view_t v = view_view(view_p(buf), view_p(buf + 4));

    lh_test_check_eq(test, lh_memory_view_seek_ptr(&v, lh_null, -1), view_p(buf + 3));
    lh_test_check_eq(test, lh_memory_view_next_ptr(&v, view_p(buf + 3)), lh_null);
    lh_test_check_eq(test, lh_memory_view_prev_ptr(&v, view_p(buf)), lh_null);
}

lh_void
memory_view_sub_range_takes_and_drops_bytes(lh_test_t *test)
{
    const unsigned char buf[6] = {10, 20, 30, 40, 50, 60};
    lh_memory_view_t v = view_view(view_p(buf), view_p(buf + 6));

    lh_memory_view_t offset;

    lh_memory_view_from_offset(&v, 2, 3, &offset);
    lh_test_check(test, view_is_span(&offset, view_p(buf + 2), view_p(buf + 5)));

    lh_memory_view_t first;

    lh_memory_view_from_begin(&v, 2, &first);
    lh_test_check(test, view_is_span(&first, view_p(buf), view_p(buf + 2)));

    lh_memory_view_t last;

    lh_memory_view_from_end(&v, 2, &last);
    lh_test_check(test, view_is_span(&last, view_p(buf + 4), view_p(buf + 6)));

    lh_memory_view_t dropped;

    lh_memory_view_drop_last(&v, 2, &dropped);
    lh_test_check(test, view_is_span(&dropped, view_p(buf), view_p(buf + 4)));

    lh_memory_view_t trimmed;

    lh_memory_view_trim(&v, 1, 2, &trimmed);
    lh_test_check(test, view_is_span(&trimmed, view_p(buf + 1), view_p(buf + 4)));
}

lh_void
memory_view_empty_result_stays_where_it_was_taken(lh_test_t *test)
{
    const unsigned char buf[3] = {10, 20, 30};
    lh_memory_view_t v = view_view(view_p(buf), view_p(buf + 3));

    lh_memory_view_t first;

    take_first_span(view_p(buf), view_p(buf + 3), 0, &first);
    lh_test_check(test, view_is_span(&first, view_p(buf), view_p(buf)));

    lh_memory_view_t last;

    take_last_span(view_p(buf), view_p(buf + 3), 0, &last);
    lh_test_check(test, view_is_span(&last, view_p(buf + 3), view_p(buf + 3)));

    lh_memory_view_t middle;

    lh_memory_view_from_offset(&v, 1, 0, &middle);
    lh_test_check(test, view_is_span(&middle, view_p(buf + 1), view_p(buf + 1)));

    lh_memory_view_t at_end;

    lh_memory_view_from_offset(&v, 3, 0, &at_end);
    lh_test_check(test, view_is_span(&at_end, view_p(buf + 3), view_p(buf + 3)));

    lh_memory_view_t dropped_first;

    lh_memory_view_drop_first(&v, 3, &dropped_first);
    lh_test_check(test, view_is_span(&dropped_first, view_p(buf + 3), view_p(buf + 3)));

    lh_memory_view_t dropped_last;

    lh_memory_view_drop_last(&v, 3, &dropped_last);
    lh_test_check(test, view_is_span(&dropped_last, view_p(buf), view_p(buf)));

    lh_memory_view_t trimmed;

    lh_memory_view_trim(&v, 2, 1, &trimmed);
    lh_test_check(test, view_is_span(&trimmed, view_p(buf + 2), view_p(buf + 2)));
    lh_test_check(test, lh_memory_view_is_empty(&trimmed));
    lh_test_check(test, !lh_memory_view_is_uninitialized(&trimmed));
}

lh_void
memory_view_fields_read_and_write_through_getters_and_setters(lh_test_t *test)
{
    const unsigned char buf[4] = {0};
    lh_memory_view_t v;
    lh_memory_view_init_empty(&v);

    lh_memory_view_set_begin(&v, view_p(buf + 1));
    lh_memory_view_set_size(&v, 2);
    lh_test_check_eq(test, lh_memory_view_get_begin(&v), view_p(buf + 1));
    lh_test_check_eq(test, lh_memory_view_get_size(&v), 2u);
    lh_test_check_eq(test, lh_memory_view_get_end(&v), view_p(buf + 3));
    lh_test_check_eq(test, lh_memory_view_get_size_v(&v), 2u);

    // The raw getter hands out what is stored, valid or not.
    lh_memory_view_t backward = view_view(view_p(buf + 3), view_p(buf + 1));
    lh_test_check(test, !lh_memory_view_is_valid(&backward));
    lh_test_check_eq(test, lh_memory_view_get_size(&backward),
                     lh_ptr_udiff(view_p(buf + 1), view_p(buf + 3)));
}

lh_void
memory_view_by_size_matches_range_and_view_forms(lh_test_t *test)
{
    const unsigned char buf[6] = {1, 2, 3, 1, 2, 3};
    lh_memory_view_t v = view_view(view_p(buf), view_p(buf + 6));
    lh_memory_view_t needle = view_view(view_p(buf + 1), view_p(buf + 3));

    lh_test_check_eq(test, lh_memory_view_find_by_size(&v, view_p(buf + 1), 2), view_p(buf + 1));
    lh_test_check_eq(test, lh_memory_view_find_by_size(&v, view_p(buf + 1), 2),
                     lh_memory_view_find(&v, &needle));
    lh_test_check_eq(test, lh_memory_view_rfind_by_size(&v, view_p(buf + 1), 2), view_p(buf + 4));
    lh_test_check_eq(test, lh_memory_view_rfind_by_size(&v, view_p(buf + 1), 2),
                     lh_memory_view_rfind_by_size(
                         &v, view_p(buf + 1), view_span_size(view_p(buf + 1), view_p(buf + 3))));
    lh_test_check_eq(test, lh_memory_view_compare_by_size(&v, view_p(buf + 3), 3), lh_null);
    lh_test_check_eq(test, lh_memory_view_compare_by_size(&v, view_p(buf + 1), 2), view_p(buf));
    lh_test_check_eq(test, lh_memory_view_rcompare_by_size(&v, view_p(buf), 3), lh_null);
}

lh_void
memory_view_uninitialized_is_a_valid_empty_view(lh_test_t *test)
{
    lh_memory_view_t v = view_view(lh_null, lh_null);

    lh_test_check(test, lh_memory_view_is_uninitialized(&v));
    lh_test_check(test, lh_memory_view_is_valid(&v));
    lh_test_check(test, lh_memory_view_is_empty(&v));
    lh_test_check_eq(test, lh_memory_view_get_end_v(&v), lh_null);
    lh_test_check(test, !lh_memory_view_is_valid_offset(&v, 0));
}

lh_void
memory_view_get_begin_v_accepts_empty_at_null(lh_test_t *test)
{
    lh_memory_view_t v = view_view(lh_null, lh_null);

    lh_test_check_eq(test, lh_memory_view_get_begin_v(&v), lh_null);
}

lh_void
memory_view_make_v_rejects_invalid_range_death(lh_test_t *test)
{
    lh_memory_view_t v;

    lh_test_check_death_of_assert(test, lh_memory_view_init(lh_addr_of(v), lh_null, 4));
}

lh_void
memory_view_init_rejects_null_with_bytes_death(lh_test_t *test)
{
    lh_memory_view_t v;

    lh_test_check_death_of_assert(test, lh_memory_view_init(lh_addr_of(v), lh_null, 4));
}

lh_void
memory_view_init_accepts_empty(lh_test_t *test)
{
    unsigned char buf[1] = {0};
    lh_memory_view_t v;

    lh_memory_view_init(lh_addr_of(v), view_p(buf), 0);
    lh_test_check(test, lh_memory_view_is_empty(&v));
    lh_memory_view_init(lh_addr_of(v), lh_null, 0);
    lh_test_check(test, lh_memory_view_is_empty(&v));
}

lh_void
memory_view_make_by_size_rejects_null_begin_death(lh_test_t *test)
{
    lh_memory_view_t v;

    lh_test_check_death_of_assert(test, lh_memory_view_init(lh_addr_of(v), lh_null, 1));
}

lh_void
memory_view_get_ptr_from_begin_rejects_offset_at_size_death(lh_test_t *test)
{
    const unsigned char buf[2] = {10, 20};
    lh_memory_view_t v = view_view(view_p(buf), view_p(buf + 2));

    lh_test_check_death_of_assert(test, (lh_void)lh_memory_view_get_ptr_from_begin(&v, 2));
}

lh_void
memory_view_get_ptr_rejects_soffset_min_death(lh_test_t *test)
{
    const unsigned char buf[2] = {10, 20};
    lh_memory_view_t v = view_view(view_p(buf), view_p(buf + 2));

    lh_test_check_death_of_assert(test, (lh_void)lh_memory_view_get_ptr(&v, LH_SOFFSET_T_MIN));
}

lh_void
memory_view_get_offset_from_begin_rejects_ptr_at_end_death(lh_test_t *test)
{
    const unsigned char buf[4] = {10, 20, 30, 40};
    lh_memory_view_t v = view_view(view_p(buf), view_p(buf + 4));

    lh_test_check_death_of_assert(
        test, (lh_void)lh_memory_view_get_offset_from_begin(&v, view_p(buf + 4)));
}

lh_void
memory_view_next_value_rejects_end_boundary_death(lh_test_t *test)
{
    const unsigned char buf[2] = {1, 2};
    lh_memory_view_t v = view_view(view_p(buf), view_p(buf + 2));

    lh_test_check_death_of_assert(test, (lh_void)lh_memory_view_next_value(&v, view_p(buf + 1)));
}

lh_void
memory_view_empty_range_rejects_indexed_access_death(lh_test_t *test)
{
    const unsigned char buf[1] = {1};
    lh_memory_view_t empty = view_view(view_p(buf), view_p(buf));

    lh_test_check_death_of_assert(test, (lh_void)lh_memory_view_get_ptr_from_end(&empty, 0));
    lh_test_check_death_of_assert(test,
                                  (lh_void)lh_memory_view_get_offset_from_end(&empty, view_p(buf)));
    lh_memory_view_t first_span;

    lh_test_check_death_of_assert(test, take_first_span(view_p(buf), view_p(buf), 1, &first_span));
}

lh_void
memory_view_get_size_v_rejects_backward_death(lh_test_t *test)
{
    const unsigned char buf[2] = {0};
    lh_memory_view_t backward = view_view(view_p(buf + 1), view_p(buf));

    lh_test_check_death_of_assert(test, (lh_void)lh_memory_view_get_size_v(&backward));
}

lh_void
memory_view_get_size_v_accepts_empty_at_null(lh_test_t *test)
{
    lh_memory_view_t v = view_view(lh_null, lh_null);

    lh_test_check_eq(test, lh_memory_view_get_size_v(&v), 0u);
}

lh_void
memory_view_is_multiple_of_holds_for_empty_at_null(lh_test_t *test)
{
    lh_memory_view_t v = view_view(lh_null, lh_null);

    lh_test_check(test, lh_memory_view_is_multiple_of(&v, 4));
}

lh_void
memory_view_is_multiple_of_rejects_zero_alignment_death(lh_test_t *test)
{
    const unsigned char buf[4] = {0};
    lh_memory_view_t v = view_view(view_p(buf), view_p(buf + 4));

    lh_test_check_death_of_assert(test, (lh_void)lh_memory_view_is_multiple_of(&v, 0));
}

lh_void
memory_view_uninitialized_rejects_element_access_death(lh_test_t *test)
{
    lh_memory_view_t v = view_view(lh_null, lh_null);

    /* An empty view has no element: asking for one is an error. */
    lh_test_check_death_of_assert(test, (lh_void)lh_memory_view_get_first_ptr(&v));
    lh_test_check_death_of_assert(test, (lh_void)lh_memory_view_get_last_ptr(&v));
    lh_test_check_death_of_assert(test, (lh_void)lh_memory_view_get_value(&v, 0));
    lh_memory_view_t from_offset;

    lh_test_check_death_of_assert(test, lh_memory_view_from_offset(&v, 0, 1, &from_offset));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_view_getters, return_stored_endpoints),
    lh_test_entry_of(memory_view_classification, distinguishes_states),
    lh_test_entry_of(memory_view_validated_access, returns_endpoints_and_size),
    lh_test_entry_of(memory_view_offsets, validate_half_open_offsets),
    lh_test_entry_of(memory_view_contains, uses_half_open_ranges),
    lh_test_entry_of(memory_view_pointer_access, supports_offsets_from_both_ends),
    lh_test_entry_of(memory_view_seek, supports_absolute_and_relative_offsets),
    lh_test_entry_of(memory_view_overlap_alignment_and_equality, reports_expected_values),
    lh_test_entry_of(memory_view_raw_search_and_compare, delegate_to_raw_operations),
    lh_test_entry_of(memory_view_empty_operands, answer_instead_of_dying),
    lh_test_entry_of(memory_view_mutation, clears_assigns_sets_and_initializes),
    lh_test_entry_of(memory_view_make, returns_validated_values),
    lh_test_entry_of(memory_view_empty_range, reports_zero_size_and_no_containment),
    lh_test_entry_of(memory_view_one_byte, shifts_end_offsets_by_one),
    lh_test_entry_of(memory_view_seek, returns_null_past_either_end),
    lh_test_entry_of(memory_view_sub_range, takes_and_drops_bytes),
    lh_test_entry_of(memory_view_empty_result, stays_where_it_was_taken),
    lh_test_entry_of(memory_view_fields, read_and_write_through_getters_and_setters),
    lh_test_entry_of(memory_view_by_size, matches_range_and_view_forms),
    lh_test_entry_of(memory_view_uninitialized, is_a_valid_empty_view),
    lh_test_entry_of(memory_view_get_begin_v, accepts_empty_at_null),
    lh_test_entry_of(memory_view_make_v, rejects_invalid_range_death),
    lh_test_entry_of(memory_view_init, rejects_null_with_bytes_death),
    lh_test_entry_of(memory_view_init, accepts_empty),
    lh_test_entry_of(memory_view_make_by_size, rejects_null_begin_death),
    lh_test_entry_of(memory_view_get_ptr_from_begin, rejects_offset_at_size_death),
    lh_test_entry_of(memory_view_get_ptr, rejects_soffset_min_death),
    lh_test_entry_of(memory_view_get_offset_from_begin, rejects_ptr_at_end_death),
    lh_test_entry_of(memory_view_next_value, rejects_end_boundary_death),
    lh_test_entry_of(memory_view_empty_range, rejects_indexed_access_death),
    lh_test_entry_of(memory_view_get_size_v, rejects_backward_death),
    lh_test_entry_of(memory_view_get_size_v, accepts_empty_at_null),
    lh_test_entry_of(memory_view_is_multiple_of, holds_for_empty_at_null),
    lh_test_entry_of(memory_view_is_multiple_of, rejects_zero_alignment_death),
    lh_test_entry_of(memory_view_uninitialized, rejects_element_access_death),
};

const lh_test_list_t lh_core_memory_view_tests = lh_test_list_initializer(entries);
