#include <lh/test/cpp.h>

#include <lh/expect/death.h>
#include <lh/core/wstr/view.h>
#include <lh/test/out.h>

TEST(wstr_view_lit, uses_sizeof_of_wide_string_literal)
{
    const lh_wstr_view_t v = lh_wstr_view_lit(L"abc");

    EXPECT_EQ(lh_wstr_view_get_size(&v), 3u);
    EXPECT_EQ(lh_wstr_view_get_data(&v)[0], L'a');
    EXPECT_EQ(lh_wstr_view_get_end(&v), lh_wstr_view_get_begin(&v) + 3);
}

TEST(wstr_view_make, empty_string_is_empty)
{
    lh_wstr_view_t a;

    lh_wstr_view_init(lh_addr_of(a), L"");
    lh_wstr_view_t b;

    lh_wstr_view_init(lh_addr_of(b), L"");

    EXPECT_TRUE(lh_wstr_view_is_empty(&a));
    EXPECT_TRUE(lh_wstr_view_is_empty(&b));
}

/* The runtime spelling of L"" must agree with the literal spelling, so "present
   and empty" never depends on which spelling was used. Two L"" literals need not
   share one address, so they agree by value: both present, both empty, no
   characters between the endpoints, and the same terminator at the start. */
TEST(wstr_view_make, empty_string_matches_the_literal_spelling)
{
    const lh_wstr_view_t lit = lh_wstr_view_lit(L"");

    lh_wstr_view_t v;
    lh_wstr_view_init(lh_addr_of(v), L"");

    ASSERT_NE(lh_wstr_view_get_data(&v), lh_null);
    ASSERT_NE(lh_wstr_view_get_data(&lit), lh_null);
    EXPECT_TRUE(lh_wstr_view_is_empty(&v));
    EXPECT_TRUE(lh_wstr_view_is_empty(&lit));
    EXPECT_EQ(lh_wstr_view_get_size(&v), lh_wstr_view_get_size(&lit));
    EXPECT_EQ(lh_wstr_view_get_end(&v) - lh_wstr_view_get_begin(&v),
              lh_wstr_view_get_end(&lit) - lh_wstr_view_get_begin(&lit));
    EXPECT_EQ(lh_wstr_view_get_data(&v)[0], lh_wstr_view_get_data(&lit)[0]);
}

TEST(wstr_view_make, empty_is_explicit)
{
    lh_wstr_view_t v;

    lh_wstr_view_init_empty(lh_addr_of(v));

    EXPECT_TRUE(lh_wstr_view_is_empty(&v));
}

/* -- death tests ----------------------------------------------------------- */

#if LH_TEST_EXPECT_DEATH_ENABLED

/* A null data pointer is a caller error, not an empty view: str_view_init_death
   .null_data pins the same contract on the narrow side. Empty is spelled out with
   init_empty. */
TEST(wstr_view_init_death, null_data)
{
    lh_wstr_view_t v;
    LH_EXPECT_DEATH(lh_wstr_view_init(lh_addr_of(v), lh_null));
}

#endif

TEST(wstr_view_make_from_offset, counts_wide_characters)
{
    const lh_wstr_view_t v = lh_wstr_view_lit(L"key=value");
    const lh_wstr_view_t mid = lh::test::out(lh_wstr_view_from_offset, &v, 3, 1);

    EXPECT_EQ(lh_wstr_view_get_size(&mid), 1u);
    EXPECT_EQ(lh_wstr_view_get_data(&mid)[0], L'=');
    EXPECT_EQ(lh_wstr_view_get_begin(&mid), lh_wstr_view_get_begin(&v) + 3);
}

TEST(wstr_view_make_tail, from_offset_to_end_and_empty_at_size)
{
    const lh_wstr_view_t v = lh_wstr_view_lit(L"key=value");
    const lh_wstr_view_t value = lh::test::out(lh_wstr_view_tail, &v, 4);
    const lh_wstr_view_t at_end = lh::test::out(lh_wstr_view_tail, &v, 9);

    EXPECT_EQ(lh_wstr_view_get_size(&value), 5u);
    EXPECT_EQ(lh_wstr_view_get_data(&value)[0], L'v');
    EXPECT_TRUE(lh_wstr_view_is_empty(&at_end));
}
