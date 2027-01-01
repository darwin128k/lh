#include <lh/test/cpp.h>

#include <lh/core/memory/std.h>
#include <lh/os/memory.h>
#include <lh/test/mapped_pages.h>

namespace
{

TEST(os_memory, protect_changes_and_restores_access)
{
    lh::test::mapped_pages page(1);
    ASSERT_NE(page.data(), nullptr);

    ASSERT_TRUE(lh_os_memory_protect(page.data(), page.size(), lh_os_memory_access_read));
    EXPECT_EQ(page.data()[0], 0U);
    // Data pages need read/write access, not executable access. The OS may
    // forbid write and execute together.
    ASSERT_TRUE(lh_os_memory_protect(page.data(), page.size(),
                                     lh_os_memory_access_read | lh_os_memory_access_write));
    lh_memory_std_set(page.data(), 0x5A, 16);
    EXPECT_EQ(page.data()[15], 0x5AU);
}

TEST(os_memory, protect_execute_follows_native_policy)
{
    lh::test::mapped_pages reference(1);
    ASSERT_NE(reference.data(), nullptr);

    lh::test::mapped_pages page(1);
    ASSERT_NE(page.data(), nullptr);

    const bool native = reference.protect_read_execute();
    EXPECT_EQ(static_cast<bool>(lh_os_memory_protect(page.data(), page.size(),
                                                     lh_os_memory_access_read | lh_os_memory_access_execute)),
              native);
    ASSERT_TRUE(lh_os_memory_protect(page.data(), page.size(),
                                     lh_os_memory_access_read | lh_os_memory_access_write));
    page.data()[0] = 1U;
    EXPECT_EQ(page.data()[0], 1U);
}

TEST(os_memory, protect_widens_an_unaligned_range_to_its_pages)
{
    lh::test::mapped_pages pages(2);
    ASSERT_NE(pages.data(), nullptr);
    ASSERT_TRUE(lh_os_memory_protect(pages.data(), pages.size(), lh_os_memory_access_read));

    // An unaligned range straddles the boundary. Both complete pages must
    // become writable, including bytes outside the requested range.
    ASSERT_TRUE(lh_os_memory_protect(pages.data() + pages.page_size() - 3U, 5U,
                                     lh_os_memory_access_read | lh_os_memory_access_write));
    pages.data()[0] = 1U;
    pages.data()[pages.size() - 1U] = 2U;
    EXPECT_EQ(pages.data()[0], 1U);
    EXPECT_EQ(pages.data()[pages.size() - 1U], 2U);
}

TEST(os_memory, protect_rejects_an_empty_range)
{
    lh::test::mapped_pages page(1);
    ASSERT_NE(page.data(), nullptr);
    EXPECT_FALSE(lh_os_memory_protect(nullptr, 16U, lh_os_memory_access_read));
    EXPECT_FALSE(lh_os_memory_protect(page.data(), 0U, lh_os_memory_access_read));
}

} // namespace
