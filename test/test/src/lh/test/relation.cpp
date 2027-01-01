/**
 * @file relation.cpp
 * @brief The six relations on a smaller, an equal and a greater left side.
 */

#include <lh/test/cpp.h>

#include <lh/test/relation.h>

namespace
{

std::string
holding(lh_test_value_t left, lh_test_value_t right)
{
    std::string result;

    for (const auto relation : {lh_test_relation_eq, lh_test_relation_ne, lh_test_relation_lt,
                                lh_test_relation_le, lh_test_relation_gt, lh_test_relation_ge})
    {
        result += lh_test_relation_holds(relation, &left, &right) ? '1' : '0';
    }
    return result;
}

} // namespace

TEST(test_relation, each_holds_where_its_operator_does)
{
    /* In the order == != < <= > >=. */
    EXPECT_EQ(holding(lh_test_value_from_sint(1), lh_test_value_from_sint(2)), "011100");
    EXPECT_EQ(holding(lh_test_value_from_sint(2), lh_test_value_from_sint(2)), "100101");
    EXPECT_EQ(holding(lh_test_value_from_sint(3), lh_test_value_from_sint(2)), "010011");
}

TEST(test_relation, none_holds_between_different_families)
{
    EXPECT_EQ(holding(lh_test_value_from_uint(0), lh_test_value_from_ptr(nullptr)), "000000");
}
