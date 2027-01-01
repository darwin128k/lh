/**
 * @file show.cpp
 * @brief How a failed check writes a value of any type.
 */

#include <lh/test/cpp.h>

#include <array>
#include <map>
#include <string>
#include <vector>

using lh::test::show;

namespace
{

enum class color : unsigned char
{
    red = 7
};

struct opaque
{
    int numbers[3];
};

} // namespace

TEST(test_cpp_show, numbers)
{
    EXPECT_EQ(show(-5), "-5");
    EXPECT_EQ(show(~0ull), "18446744073709551615");
    EXPECT_EQ(show(static_cast<unsigned char>(200)), "200");
    EXPECT_EQ(show('a'), "97");
    EXPECT_EQ(show(color::red), "7");
    EXPECT_EQ(show(true), "true");
    EXPECT_EQ(show(0.5), "0.5");
    EXPECT_EQ(show(0.1f), "0.100000001");
}

TEST(test_cpp_show, texts)
{
    const char *none = nullptr;

    EXPECT_EQ(show("a\nb\x01\"\\"), "\"a\\nb\\x01\\\"\\\\\"");
    EXPECT_EQ(show(std::string("text")), "\"text\"");
    EXPECT_EQ(show(none), "nullptr");
    EXPECT_EQ(show(L"a\x436"), "L\"a\\x0436\"");
}

TEST(test_cpp_show, addresses)
{
    const int *none = nullptr;
    const int number = 0;

    EXPECT_EQ(show(none), "nullptr");
    EXPECT_EQ(show(nullptr), "nullptr");
    EXPECT_EQ(show(&number).substr(0, 2), "0x");
}

TEST(test_cpp_show, what_holds_values)
{
    EXPECT_EQ(show(std::vector<int>{1, 2}), "{1, 2}");
    EXPECT_EQ(show(std::vector<bool>{true}), "{true}");
    EXPECT_EQ(show(std::array<int, 0>{}), "{}");
    EXPECT_EQ(show(std::map<int, std::string>{{1, "a"}}), "{{1, \"a\"}}");
}

TEST(test_cpp_show, the_rest_by_its_size)
{
    EXPECT_EQ(show(opaque{}), "(" + std::to_string(sizeof(opaque)) + " bytes)");
}
