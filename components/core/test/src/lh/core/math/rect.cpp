#include <lh/test/cpp.h>

#include <lh/core/math/rect.h>
#include <lh/core/util/addr.h>
#include <lh/test/out.h>
#include <lh/core/math/rect/initializer.h>

#include <string>

namespace
{

std::string
text(const lh_math_rect_t *r)
{
    return std::to_string(lh_math_rect_get_x(r)) + "," + std::to_string(lh_math_rect_get_y(r)) +
           "," + std::to_string(lh_math_rect_get_width(r)) + "," +
           std::to_string(lh_math_rect_get_height(r));
}

lh_math_scalar_t
area(const lh_math_rect_t *r)
{
    return lh_math_rect_get_width(r) * lh_math_rect_get_height(r);
}

TEST(math_rect, contains_is_half_open)
{
    lh_math_rect_t r;

    lh_math_rect_init(lh_addr_of(r), 10, 20, 5, 3);
    EXPECT_TRUE(lh_math_rect_contains_point(&r, (
                                                    [&]()
                                                    {
                                                        lh_math_point_t _v;
                                                        lh_math_point_init(lh_addr_of(_v), 10, 20);
                                                        return _v;
                                                    })()));
    EXPECT_TRUE(lh_math_rect_contains_point(&r, (
                                                    [&]()
                                                    {
                                                        lh_math_point_t _v;
                                                        lh_math_point_init(lh_addr_of(_v), 14, 22);
                                                        return _v;
                                                    })()));
    EXPECT_FALSE(lh_math_rect_contains_point(&r, (
                                                     [&]()
                                                     {
                                                         lh_math_point_t _v;
                                                         lh_math_point_init(lh_addr_of(_v), 15, 20);
                                                         return _v;
                                                     })()));
    EXPECT_FALSE(lh_math_rect_contains_point(&r, (
                                                     [&]()
                                                     {
                                                         lh_math_point_t _v;
                                                         lh_math_point_init(lh_addr_of(_v), 10, 23);
                                                         return _v;
                                                     })()));
}

TEST(math_rect, make_origin_size_matches_make_fields)
{
    lh_math_point_t origin;

    lh_math_point_init(lh_addr_of(origin), 10, 20);
    lh_math_size_t size;

    lh_math_size_init(lh_addr_of(size), 5, 3);
    lh_math_rect_t from_parts;

    lh_math_rect_init_origin_size(lh_addr_of(from_parts), origin, size);
    lh_math_rect_t from_fields;

    lh_math_rect_init(lh_addr_of(from_fields), 10, 20, 5, 3);
    EXPECT_TRUE(lh_math_rect_eq(&from_parts, &from_fields));
}

TEST(math_rect, far_and_from_extent)
{
    lh_math_rect_t r;

    lh_math_rect_init(lh_addr_of(r), 10, 20, 5, 3);
    const lh_math_point_t far = lh::test::out(lh_math_rect_far, &r);
    EXPECT_EQ(lh_math_point_get_x(&far), 15);
    EXPECT_EQ(lh_math_point_get_y(&far), 23);

    lh_math_point_t min;

    lh_math_point_init(lh_addr_of(min), 10, 20);
    const lh_math_rect_t from_extent = lh::test::out(lh_math_rect_from_extent, &min, &far);
    EXPECT_TRUE(lh_math_rect_eq(&from_extent, &r));

    lh_math_point_t inverted;

    lh_math_point_init(lh_addr_of(inverted), 0, 0);
    const lh_math_rect_t empty = lh::test::out(lh_math_rect_from_extent, &far, &inverted);
    EXPECT_TRUE(lh_math_rect_is_empty(&empty));
}

TEST(math_rect, init_origin_size_fills_self)
{
    lh_math_rect_t r;
    lh_math_rect_init_origin_size(&r,
                                  (
                                      [&]()
                                      {
                                          lh_math_point_t _v;
                                          lh_math_point_init(lh_addr_of(_v), 1, 2);
                                          return _v;
                                      })(),
                                  (
                                      [&]()
                                      {
                                          lh_math_size_t _v;
                                          lh_math_size_init(lh_addr_of(_v), 3, 4);
                                          return _v;
                                      })());
    EXPECT_EQ(lh_math_point_get_x(lh_math_rect_get_origin(&r)), 1);
    EXPECT_EQ(lh_math_point_get_y(lh_math_rect_get_origin(&r)), 2);
    EXPECT_EQ(lh_math_size_get_width(lh_math_rect_get_size(&r)), 3);
    EXPECT_EQ(lh_math_size_get_height(lh_math_rect_get_size(&r)), 4);
}

TEST(math_rect, intersection_and_union)
{
    lh_math_rect_t a;

    lh_math_rect_init(lh_addr_of(a), 0, 0, 10, 10);
    lh_math_rect_t b;

    lh_math_rect_init(lh_addr_of(b), 5, 5, 10, 10);
    const lh_math_rect_t i = lh::test::out(lh_math_rect_intersection, &a, &b);
    lh_math_rect_t expected_i;

    lh_math_rect_init(lh_addr_of(expected_i), 5, 5, 5, 5);
    EXPECT_TRUE(lh_math_rect_eq(&i, &expected_i));
    EXPECT_TRUE(lh_math_rect_intersects(&a, &b));

    const lh_math_rect_t u = lh::test::out(lh_math_rect_union, &a, &b);
    lh_math_rect_t expected_u;

    lh_math_rect_init(lh_addr_of(expected_u), 0, 0, 15, 15);
    EXPECT_TRUE(lh_math_rect_eq(&u, &expected_u));

    lh_math_rect_t far;

    lh_math_rect_init(lh_addr_of(far), 100, 100, 1, 1);
    EXPECT_FALSE(lh_math_rect_intersects(&a, &far));
    const lh_math_rect_t none = lh::test::out(lh_math_rect_intersection, &a, &far);
    EXPECT_TRUE(lh_math_rect_is_empty(&none));
}

TEST(math_rect, offset_and_inset)
{
    lh_math_rect_t r;

    lh_math_rect_init(lh_addr_of(r), 0, 0, 10, 8);
    const lh_math_rect_t moved = lh::test::out(lh_math_rect_offset, &r, 3, -2);
    EXPECT_EQ(lh_math_point_get_x(lh_math_rect_get_origin(&moved)), 3);
    EXPECT_EQ(lh_math_point_get_y(lh_math_rect_get_origin(&moved)), -2);
    EXPECT_EQ(lh_math_size_get_width(lh_math_rect_get_size(&moved)), 10);

    const lh_math_rect_t inner = lh::test::out(lh_math_rect_inset, &r, 1, 2);
    lh_math_rect_t expected;

    lh_math_rect_init(lh_addr_of(expected), 1, 2, 8, 4);
    EXPECT_TRUE(lh_math_rect_eq(&inner, &expected));
}

TEST(math_rect, compare_suite_origin_then_size)
{
    lh_math_rect_t a;

    lh_math_rect_init(lh_addr_of(a), 0, 0, 10, 10);
    lh_math_rect_t b;
    lh_math_rect_init(lh_addr_of(b), 0, 0, 10, 11);
    lh_math_rect_t c;
    lh_math_rect_init(lh_addr_of(c), 1, 0, 1, 1);

    EXPECT_EQ(lh_math_rect_equals(lh_addr_of(a), lh_addr_of(a)), lh_bool_true);
    EXPECT_EQ(lh_math_rect_is_less(lh_addr_of(a), lh_addr_of(b)), lh_bool_true);
    EXPECT_EQ(lh_math_rect_is_less(lh_addr_of(a), lh_addr_of(c)), lh_bool_true);
    EXPECT_EQ(lh_math_rect_is_greater(lh_addr_of(c), lh_addr_of(a)), lh_bool_true);
    EXPECT_EQ(lh_math_rect_is_at_least(lh_addr_of(b), lh_addr_of(a)), lh_bool_true);
}

TEST(math_rect_initializer, fills_origin_then_size)
{
    const lh_math_rect_t rect =
        lh_math_rect_initializer(lh_initializer(10, 20), lh_initializer(640, 480));

    EXPECT_EQ(lh_math_point_get_x(lh_math_rect_get_origin(lh_addr_of(rect))), 10);
    EXPECT_EQ(lh_math_point_get_y(lh_math_rect_get_origin(lh_addr_of(rect))), 20);
    EXPECT_EQ(lh_math_size_get_width(lh_math_rect_get_size(lh_addr_of(rect))), 640);
    EXPECT_EQ(lh_math_size_get_height(lh_math_rect_get_size(lh_addr_of(rect))), 480);
}

TEST(math_rect, the_edges_and_the_extent_read_and_write_through_origin_and_size)
{
    lh_math_rect_t rect;

    lh_math_rect_init(lh_addr_of(rect), 1, 2, 3, 4);
    EXPECT_EQ(lh_math_rect_get_x(lh_addr_of(rect)), 1);
    EXPECT_EQ(lh_math_rect_get_y(lh_addr_of(rect)), 2);
    EXPECT_EQ(lh_math_rect_get_width(lh_addr_of(rect)), 3);
    EXPECT_EQ(lh_math_rect_get_height(lh_addr_of(rect)), 4);
    lh_math_rect_set_x(lh_addr_of(rect), -5);
    lh_math_rect_set_y(lh_addr_of(rect), 6);
    lh_math_rect_set_width(lh_addr_of(rect), 70000);
    lh_math_rect_set_height(lh_addr_of(rect), 8);
    EXPECT_EQ(lh_math_point_get_x(lh_math_rect_get_origin(lh_addr_of(rect))), -5);
    EXPECT_EQ(lh_math_point_get_y(lh_math_rect_get_origin(lh_addr_of(rect))), 6);
    EXPECT_EQ(lh_math_size_get_width(lh_math_rect_get_size(lh_addr_of(rect))), 70000);
    EXPECT_EQ(lh_math_size_get_height(lh_math_rect_get_size(lh_addr_of(rect))), 8);
}

TEST(math_rect, trying_an_intersection_says_whether_it_holds_anything)
{
    lh_math_rect_t a;
    lh_math_rect_init(lh_addr_of(a), 0, 0, 10, 10);
    lh_math_rect_t b;
    lh_math_rect_init(lh_addr_of(b), 5, 5, 10, 10);
    lh_math_rect_t apart;
    lh_math_rect_init(lh_addr_of(apart), 20, 0, 5, 5);
    lh_math_rect_t out;

    EXPECT_TRUE(lh_math_rect_try_get_intersection(lh_addr_of(a), lh_addr_of(b), lh_addr_of(out)));
    EXPECT_EQ(lh_math_rect_get_x(lh_addr_of(out)), 5);
    EXPECT_EQ(lh_math_rect_get_width(lh_addr_of(out)), 5);
    EXPECT_FALSE(
        lh_math_rect_try_get_intersection(lh_addr_of(a), lh_addr_of(apart), lh_addr_of(out)));
    EXPECT_TRUE(lh_math_rect_is_empty(lh_addr_of(out)));
}

TEST(math_rect, the_difference_of_a_rectangle_and_one_that_misses_it_is_the_rectangle)
{
    lh_math_rect_t a;

    lh_math_rect_init(lh_addr_of(a), 0, 0, 10, 10);
    lh_math_rect_t b;

    lh_math_rect_init(lh_addr_of(b), 20, 20, 5, 5);
    lh_math_rect_t nothing;

    lh_math_rect_init_empty(lh_addr_of(nothing));
    lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];

    EXPECT_EQ(lh_math_rect_get_difference(lh_addr_of(a), lh_addr_of(b), out), 1U);
    EXPECT_TRUE(lh_math_rect_eq(lh_addr_of(out[0]), lh_addr_of(a)));
    EXPECT_EQ(lh_math_rect_get_difference(lh_addr_of(a), lh_addr_of(nothing), out), 1U);
    EXPECT_TRUE(lh_math_rect_eq(lh_addr_of(out[0]), lh_addr_of(a)));
    /* An empty rectangle leaves nothing, whatever is taken out of it. */
    EXPECT_EQ(lh_math_rect_get_difference(lh_addr_of(nothing), lh_addr_of(b), out), 0U);
}

TEST(math_rect, a_rectangle_under_one_that_covers_it_leaves_nothing)
{
    lh_math_rect_t a;

    lh_math_rect_init(lh_addr_of(a), 4, 4, 2, 2);
    lh_math_rect_t bigger;

    lh_math_rect_init(lh_addr_of(bigger), 0, 0, 10, 10);
    lh_math_rect_t same;

    lh_math_rect_init(lh_addr_of(same), 4, 4, 2, 2);
    lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];

    EXPECT_EQ(lh_math_rect_get_difference(lh_addr_of(a), lh_addr_of(bigger), out), 0U);
    EXPECT_EQ(lh_math_rect_get_difference(lh_addr_of(a), lh_addr_of(same), out), 0U);
}

TEST(math_rect, the_difference_is_the_strips_around_the_covered_part_left_right_above_below)
{
    lh_math_rect_t a;

    lh_math_rect_init(lh_addr_of(a), 0, 0, 10, 10);
    lh_math_rect_t b;

    lh_math_rect_init(lh_addr_of(b), 4, 3, 2, 5);
    lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];

    ASSERT_EQ(lh_math_rect_get_difference(lh_addr_of(a), lh_addr_of(b), out), 4U);
    EXPECT_EQ(text(lh_addr_of(out[0])), "0,0,4,10");
    EXPECT_EQ(text(lh_addr_of(out[1])), "6,0,4,10");
    EXPECT_EQ(text(lh_addr_of(out[2])), "4,0,2,3");
    EXPECT_EQ(text(lh_addr_of(out[3])), "4,8,2,2");
}

TEST(math_rect, a_cover_across_the_rectangle_leaves_two_strips_and_one_in_a_corner_leaves_two)
{
    lh_math_rect_t a;

    lh_math_rect_init(lh_addr_of(a), 0, 0, 10, 10);
    lh_math_rect_t band;

    lh_math_rect_init(lh_addr_of(band), 0, 4, 10, 3);
    lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];

    /* As wide as the rectangle: only the strips above and below it are left. */
    ASSERT_EQ(lh_math_rect_get_difference(lh_addr_of(a), lh_addr_of(band), out), 2U);
    EXPECT_EQ(text(lh_addr_of(out[0])), "0,0,10,4");
    EXPECT_EQ(text(lh_addr_of(out[1])), "0,7,10,3");

    lh_math_rect_t column;

    lh_math_rect_init(lh_addr_of(column), 4, 0, 3, 10);
    ASSERT_EQ(lh_math_rect_get_difference(lh_addr_of(a), lh_addr_of(column), out), 2U);
    EXPECT_EQ(text(lh_addr_of(out[0])), "0,0,4,10");
    EXPECT_EQ(text(lh_addr_of(out[1])), "7,0,3,10");

    lh_math_rect_t corner;

    lh_math_rect_init(lh_addr_of(corner), 0, 0, 4, 3);
    ASSERT_EQ(lh_math_rect_get_difference(lh_addr_of(a), lh_addr_of(corner), out), 2U);
    EXPECT_EQ(text(lh_addr_of(out[0])), "4,0,6,10");
    EXPECT_EQ(text(lh_addr_of(out[1])), "0,3,4,7");
}

TEST(math_rect, the_strips_hold_exactly_what_the_cover_leaves)
{
    lh_math_rect_t a;

    lh_math_rect_init(lh_addr_of(a), -7, -3, 40, 24);
    for (lh_math_scalar_t x = -12; x <= 30; x += 6)
    {
        for (lh_math_scalar_t y = -8; y <= 18; y += 5)
        {
            for (lh_math_scalar_t w = 1; w <= 20; w += 7)
            {
                lh_math_rect_t b;

                lh_math_rect_init(lh_addr_of(b), x, y, w, 9);
                lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];
                const lh_usize_t count =
                    lh_math_rect_get_difference(lh_addr_of(a), lh_addr_of(b), out);
                lh_math_rect_t covered;

                lh_math_rect_intersection(lh_addr_of(a), lh_addr_of(b), lh_addr_of(covered));
                lh_math_scalar_t total = area(lh_addr_of(covered));
                for (lh_usize_t i = 0U; i < count; ++i)
                {
                    lh_math_rect_t inside;

                    EXPECT_FALSE(lh_math_rect_is_empty(lh_addr_of(out[i])));
                    /* Every strip lies in the rectangle, so the cut is itself. */
                    lh_math_rect_intersection(lh_addr_of(out[i]), lh_addr_of(a),
                                              lh_addr_of(inside));
                    EXPECT_TRUE(lh_math_rect_eq(lh_addr_of(inside), lh_addr_of(out[i])));
                    total += area(lh_addr_of(out[i]));
                }
                /* The strips and the covered part make the rectangle, with nothing counted twice.
                 */
                EXPECT_EQ(total, area(lh_addr_of(a)));
            }
        }
    }
}

TEST(math_rect, a_copy_carries_the_origin_and_the_size)
{
    lh_math_rect_t from;

    lh_math_rect_init(lh_addr_of(from), -7, 13, 40, 24);
    lh_math_rect_t to;

    lh_math_rect_init(lh_addr_of(to), 1, 2, 3, 4);
    lh_math_rect_copy(lh_addr_of(from), lh_addr_of(to));
    EXPECT_TRUE(lh_math_rect_eq(lh_addr_of(from), lh_addr_of(to)));
    /* Onto itself: the same rectangle, unchanged. */
    lh_math_rect_copy(lh_addr_of(to), lh_addr_of(to));
    EXPECT_TRUE(lh_math_rect_eq(lh_addr_of(from), lh_addr_of(to)));
}

TEST(math_rect, get_difference_allows_out_aliasing_a)
{
    lh_math_rect_t b;
    lh_math_rect_init(lh_addr_of(b), 4, 3, 2, 5);

    lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];
    lh_math_rect_init(lh_addr_of(out[0]), 0, 0, 10, 10);

    const lh_usize_t count = lh_math_rect_get_difference(lh_addr_of(out[0]), lh_addr_of(b), out);
    ASSERT_EQ(count, 4U);
    EXPECT_EQ(lh_math_rect_get_x(lh_addr_of(out[0])), 0);
    EXPECT_EQ(lh_math_rect_get_width(lh_addr_of(out[0])), 4);
    EXPECT_EQ(lh_math_rect_get_x(lh_addr_of(out[1])), 6);
    EXPECT_EQ(lh_math_rect_get_width(lh_addr_of(out[1])), 4);
    EXPECT_EQ(lh_math_rect_get_y(lh_addr_of(out[2])), 0);
    EXPECT_EQ(lh_math_rect_get_height(lh_addr_of(out[2])), 3);
    EXPECT_EQ(lh_math_rect_get_y(lh_addr_of(out[3])), 8);
    EXPECT_EQ(lh_math_rect_get_height(lh_addr_of(out[3])), 2);
}

} // namespace
