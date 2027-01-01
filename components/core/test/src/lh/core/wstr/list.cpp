#include <lh/test/cpp.h>

#include <lh/expect/death.h>
#include <lh/core/wstr/list.h>
#include <lh/test/out.h>

#include <cwchar>
#include <string>

namespace
{

TEST(wstr_list_contract, delegated_check_rejects_null_output)
{
    lh_wstr_list_t list;
    lh_wstr_list_init(&list);
    lh_wstr_list_push_back(&list, lh_wstr_view_lit(L"only"));
    LH_EXPECT_DEATH(lh_wstr_list_get(&list, 0U, lh_null));
    lh_wstr_list_deinit(&list);
}

std::wstring
as_wstring(lh_wstr_view_t view)
{
    if (lh_wstr_view_is_empty(&view))
    {
        return std::wstring();
    }
    return std::wstring(lh_wstr_view_get_data(&view), lh_wstr_view_get_size(&view));
}

class wstr_list : public lh::test::test_case
{
protected:
    void
    set_up() override
    {
        lh_wstr_list_init(&list);
    }

    void
    tear_down() override
    {
        lh_wstr_list_deinit(&list);
    }

    lh_wstr_list_t list;
};

TEST_F(wstr_list, elements_are_wide_characters_not_bytes)
{
    lh_wstr_list_push_back(&list, lh_wstr_view_lit(L"alpha"));
    lh_wstr_list_push_back(&list, lh_wstr_view_lit(L""));
    lh_wstr_list_push_back(&list, lh_wstr_view_lit(L"\x0436\x0443\x043a"));

    ASSERT_EQ(lh_wstr_list_get_size(&list), 3u);
    EXPECT_EQ(as_wstring(lh::test::out(lh_wstr_list_get, &list, 0)), L"alpha");
    EXPECT_EQ(as_wstring(lh::test::out(lh_wstr_list_get, &list, 1)), L"");
    EXPECT_EQ(as_wstring(lh::test::out(lh_wstr_list_get, &list, 2)), L"\x0436\x0443\x043a");
    EXPECT_EQ(std::wcscmp(lh_wstr_list_get_data(&list, 2), L"\x0436\x0443\x043a"), 0);
    EXPECT_EQ(std::wcscmp(lh_wstr_list_get_data(&list, 1), L""), 0);
}

TEST_F(wstr_list, join_assign_append_self)
{
    lh_wstr_list_push_back(&list, lh_wstr_view_lit(L"a"));
    lh_wstr_list_push_back(&list, lh_wstr_view_lit(L"bc"));
    lh_wstr_t out;
    lh_wstr_init(&out);
    lh_wstr_list_join(&list, &out, L'|');
    EXPECT_EQ(std::wcscmp(lh_wstr_get_data(&out), L"a|bc"), 0);

    lh_wstr_list_t copy;
    lh_wstr_list_init(&copy);
    lh_wstr_list_assign(&copy, &list);
    lh_wstr_list_append(&copy, &copy);
    ASSERT_EQ(lh_wstr_list_get_size(&copy), 4u);
    EXPECT_EQ(std::wcscmp(lh_wstr_list_get_data(&copy, 3), L"bc"), 0);

    lh_wstr_list_deinit(&copy);
    lh_wstr_deinit(&out);
}

#if LH_TEST_EXPECT_DEATH_ENABLED
TEST_F(wstr_list, get_out_of_range_dies)
{
    LH_EXPECT_DEATH((void)lh::test::out(lh_wstr_list_get, &list, 0));
}
#endif

} // namespace
