#include <lh/test/cpp.h>

#include <lh/expect/death.h>
#include <lh/core/str/list.h>
#include <lh/test/alloc_counter.h>
#include <lh/test/out.h>

#include <cstring>
#include <string>

namespace
{

TEST(str_list_contract, delegated_check_rejects_null_output)
{
    lh_str_list_t list;
    lh_str_list_init(&list);
    lh_str_list_push_back(&list, lh_str_view_lit("only"));
    LH_EXPECT_DEATH(lh_str_list_get(&list, 0U, lh_null));
    lh_str_list_deinit(&list);
}

std::string
as_string(lh_str_view_t view)
{
    if (lh_str_view_is_empty(&view))
    {
        return std::string();
    }
    return std::string(lh_str_view_get_data(&view), lh_str_view_get_size(&view));
}

class str_list : public lh::test::test_case
{
protected:
    void
    set_up() override
    {
        lh_str_list_init(&list);
    }

    void
    tear_down() override
    {
        lh_str_list_deinit(&list);
    }

    lh_str_list_t list;
};

TEST_F(str_list, get_span_locates_each_element_in_the_shared_buffer)
{
    lh_str_list_push_back(&list, lh_str_view_lit("ab"));
    lh_str_list_push_back(&list, lh_str_view_lit("cde"));

    lh_str_list_span_t span;
    lh_str_list_get_span(&list, 1, &span);
    EXPECT_EQ(span.offset, 3u); // "ab" and its NUL come first
    EXPECT_EQ(span.size, 3u);
    EXPECT_EQ(lh_array_get_size(lh_str_list_get_spans(&list)), 2u);
    EXPECT_EQ(std::strcmp(lh_str_get_data(lh_str_list_get_chars(&list)) + span.offset, "cde"), 0);
}

TEST_F(str_list, starts_empty_without_allocating)
{
    lh_str_list_t fresh;
    lh::test::alloc_counter counter;

    lh_str_list_init(&fresh);
    EXPECT_TRUE(lh_str_list_is_empty(&fresh));
    EXPECT_EQ(lh_str_list_get_size(&fresh), 0u);
    EXPECT_EQ(counter.count(), 0);
    lh_str_list_deinit(&fresh);
}

TEST_F(str_list, push_back_returns_indices_and_keeps_empty_elements)
{
    EXPECT_EQ(lh_str_list_push_back(&list, lh_str_view_lit("one")), 0u);
    EXPECT_EQ(lh_str_list_push_back(&list, lh_str_view_lit("")), 1u);
    EXPECT_EQ(lh_str_list_push_back(&list, lh_str_view_lit("three")), 2u);

    ASSERT_EQ(lh_str_list_get_size(&list), 3u);
    EXPECT_EQ(as_string(lh::test::out(lh_str_list_get, &list, 0)), "one");
    EXPECT_EQ(as_string(lh::test::out(lh_str_list_get, &list, 1)), "");
    EXPECT_EQ(as_string(lh::test::out(lh_str_list_get, &list, 2)), "three");
}

TEST_F(str_list, get_data_is_nul_terminated_per_element)
{
    lh_str_list_push_back(&list, lh_str_view_lit("alpha"));
    lh_str_list_push_back(&list, lh_str_view_lit(""));
    lh_str_list_push_back(&list, lh_str_view_lit("beta"));

    EXPECT_STREQ(lh_str_list_get_data(&list, 0), "alpha");
    EXPECT_STREQ(lh_str_list_get_data(&list, 1), "");
    EXPECT_STREQ(lh_str_list_get_data(&list, 2), "beta");
}

TEST_F(str_list, push_back_str_copies_the_string)
{
    lh_str_t s;

    lh_str_init(&s);
    lh_str_append(&s, "copy", 4);
    lh_str_list_push_back_str(&list, &s);
    lh_str_clear(&s);
    lh_str_append(&s, "changed", 7);
    EXPECT_EQ(as_string(lh::test::out(lh_str_list_get, &list, 0)), "copy");
    lh_str_deinit(&s);
}

TEST_F(str_list, growth_keeps_earlier_elements)
{
    lh_str_list_push_back(&list, lh_str_view_lit("first"));
    for (int i = 0; i < 1000; ++i)
    {
        lh_str_list_push_back(&list, lh_str_view_lit("grow"));
    }
    ASSERT_EQ(lh_str_list_get_size(&list), 1001u);
    EXPECT_STREQ(lh_str_list_get_data(&list, 0), "first");
    EXPECT_STREQ(lh_str_list_get_data(&list, 1000), "grow");
}

TEST_F(str_list, clear_keeps_buffers_for_reuse)
{
    lh_str_list_split_of(&list, lh_str_view_lit("a/b/c/d"), "/", 1);
    lh_str_list_clear(&list);
    EXPECT_TRUE(lh_str_list_is_empty(&list));

    lh::test::alloc_counter counter;
    lh_str_list_split_of(&list, lh_str_view_lit("w/x/y/z"), "/", 1);
    EXPECT_EQ(counter.count(), 0);
    EXPECT_EQ(as_string(lh::test::out(lh_str_list_get, &list, 3)), "z");
}

TEST_F(str_list, join_glues_with_separator)
{
    lh_str_list_push_back(&list, lh_str_view_lit("one"));
    lh_str_list_push_back(&list, lh_str_view_lit(""));
    lh_str_list_push_back(&list, lh_str_view_lit("three"));
    lh_str_t out;
    lh_str_init(&out);
    lh_str_list_join(&list, &out, ',');
    EXPECT_STREQ(lh_str_get_data(&out), "one,,three");
    lh_str_deinit(&out);
}

TEST_F(str_list, assign_copies_every_element)
{
    lh_str_list_push_back(&list, lh_str_view_lit("x"));
    lh_str_list_push_back(&list, lh_str_view_lit("yy"));
    lh_str_list_t copy;
    lh_str_list_init(&copy);
    lh_str_list_push_back(&copy, lh_str_view_lit("old"));
    lh_str_list_assign(&copy, &list);
    ASSERT_EQ(lh_str_list_get_size(&copy), 2u);
    EXPECT_STREQ(lh_str_list_get_data(&copy, 1), "yy");
    lh_str_list_assign(&copy, &copy);
    EXPECT_EQ(lh_str_list_get_size(&copy), 2u);
    lh_str_list_deinit(&copy);
}

TEST_F(str_list, append_other_and_self)
{
    lh_str_list_push_back(&list, lh_str_view_lit("a"));
    lh_str_list_t other;
    lh_str_list_init(&other);
    lh_str_list_push_back(&other, lh_str_view_lit("b"));
    lh_str_list_push_back(&other, lh_str_view_lit("c"));
    lh_str_list_append(&list, &other);
    ASSERT_EQ(lh_str_list_get_size(&list), 3u);
    EXPECT_STREQ(lh_str_list_get_data(&list, 2), "c");

    lh_str_list_append(&list, &list);
    ASSERT_EQ(lh_str_list_get_size(&list), 6u);
    EXPECT_STREQ(lh_str_list_get_data(&list, 3), "a");
    EXPECT_STREQ(lh_str_list_get_data(&list, 5), "c");
    lh_str_list_deinit(&other);
}

TEST_F(str_list, split_of_skips_empty_pieces)
{
    static const lh_char_t seps[] = {'/', '\\'};

    lh_str_list_split_of(&list, lh_str_view_lit("//C:\\Users/x\\\\"), seps, 2);
    ASSERT_EQ(lh_str_list_get_size(&list), 3u);
    EXPECT_EQ(as_string(lh::test::out(lh_str_list_get, &list, 0)), "C:");
    EXPECT_EQ(as_string(lh::test::out(lh_str_list_get, &list, 1)), "Users");
    EXPECT_EQ(as_string(lh::test::out(lh_str_list_get, &list, 2)), "x");
}

#if LH_TEST_EXPECT_DEATH_ENABLED
TEST_F(str_list, get_out_of_range_dies)
{
    lh_str_list_push_back(&list, lh_str_view_lit("only"));
    LH_EXPECT_DEATH((void)lh::test::out(lh_str_list_get, &list, 1));
    LH_EXPECT_DEATH((void)lh_str_list_get_data(&list, 1));
}
#endif

} // namespace
