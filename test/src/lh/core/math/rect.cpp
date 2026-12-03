#include <gtest/gtest.h>

#include <lh/core/math/rect.h>
#include <lh/core/util/addr.h>
#include <lh/test/out.h>
#include <lh/core/math/rect/initializer.h>

namespace
{

TEST(math_rect, contains_is_half_open)
{
    lh_math_rect_t r;

    lh_math_rect_init(lh_addr_of(r), 10, 20, 5, 3);
    EXPECT_TRUE(lh_math_rect_contains_point(&r, ([&]() { lh_math_point_t _v; lh_math_point_init(lh_addr_of(_v), 10, 20); return _v; })()));
    EXPECT_TRUE(lh_math_rect_contains_point(&r, ([&]() { lh_math_point_t _v; lh_math_point_init(lh_addr_of(_v), 14, 22); return _v; })()));
    EXPECT_FALSE(lh_math_rect_contains_point(&r, ([&]() { lh_math_point_t _v; lh_math_point_init(lh_addr_of(_v), 15, 20); return _v; })()));
    EXPECT_FALSE(lh_math_rect_contains_point(&r, ([&]() { lh_math_point_t _v; lh_math_point_init(lh_addr_of(_v), 10, 23); return _v; })()));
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
    const lh_math_point_t far = lh_test::out(lh_math_rect_far, &r);
    EXPECT_EQ(lh_math_point_get_x(&far), 15);
    EXPECT_EQ(lh_math_point_get_y(&far), 23);

    lh_math_point_t min;


    lh_math_point_init(lh_addr_of(min), 10, 20);
    const lh_math_rect_t from_extent = lh_test::out(lh_math_rect_from_extent, &min, &far);
    EXPECT_TRUE(lh_math_rect_eq(&from_extent, &r));

    lh_math_point_t inverted;


    lh_math_point_init(lh_addr_of(inverted), 0, 0);
    const lh_math_rect_t empty = lh_test::out(lh_math_rect_from_extent, &far, &inverted);
    EXPECT_TRUE(lh_math_rect_is_empty(&empty));
}

TEST(math_rect, init_origin_size_fills_self)
{
    lh_math_rect_t r;
    lh_math_rect_init_origin_size(&r, ([&]() { lh_math_point_t _v; lh_math_point_init(lh_addr_of(_v), 1, 2); return _v; })(), ([&]() { lh_math_size_t _v; lh_math_size_init(lh_addr_of(_v), 3, 4); return _v; })());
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
    const lh_math_rect_t i = lh_test::out(lh_math_rect_intersection, &a, &b);
    lh_math_rect_t expected_i;

    lh_math_rect_init(lh_addr_of(expected_i), 5, 5, 5, 5);
    EXPECT_TRUE(lh_math_rect_eq(&i, &expected_i));
    EXPECT_TRUE(lh_math_rect_intersects(&a, &b));

    const lh_math_rect_t u = lh_test::out(lh_math_rect_union, &a, &b);
    lh_math_rect_t expected_u;

    lh_math_rect_init(lh_addr_of(expected_u), 0, 0, 15, 15);
    EXPECT_TRUE(lh_math_rect_eq(&u, &expected_u));

    lh_math_rect_t far;


    lh_math_rect_init(lh_addr_of(far), 100, 100, 1, 1);
    EXPECT_FALSE(lh_math_rect_intersects(&a, &far));
    const lh_math_rect_t none = lh_test::out(lh_math_rect_intersection, &a, &far);
    EXPECT_TRUE(lh_math_rect_is_empty(&none));
}

TEST(math_rect, offset_and_inset)
{
    lh_math_rect_t r;

    lh_math_rect_init(lh_addr_of(r), 0, 0, 10, 8);
    const lh_math_rect_t moved = lh_test::out(lh_math_rect_offset, &r, 3, -2);
    EXPECT_EQ(lh_math_point_get_x(lh_math_rect_get_origin(&moved)), 3);
    EXPECT_EQ(lh_math_point_get_y(lh_math_rect_get_origin(&moved)), -2);
    EXPECT_EQ(lh_math_size_get_width(lh_math_rect_get_size(&moved)), 10);

    const lh_math_rect_t inner = lh_test::out(lh_math_rect_inset, &r, 1, 2);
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
    const lh_math_rect_t rect = lh_math_rect_initializer(lh_initializer(10, 20), lh_initializer(640, 480));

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

} // namespace
