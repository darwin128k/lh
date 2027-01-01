#include <lh/test/cpp.h>

#include <lh/core/memory.h>

#include <lh/test/mapped_pages.h>

namespace
{

// Two pages, the second one inaccessible: a scan that reads past the
// terminator into it faults. lh_memory_scan has no haystack length, so block
// reads must stay within the page the terminator is on.
class GuardedPage
{
public:
    bool ok() const { return m_ok; }

    // Start of the last @p n bytes of the accessible page.
    unsigned char *tail(std::size_t n) { return m_pages.data() + m_pages.page_size() - n; }

private:
    lh::test::mapped_pages m_pages{2};
    bool m_ok = m_pages.protect_none(1);
};

TEST(memory_scan_page, byte_scan_stops_before_guard_page)
{
    GuardedPage page;
    ASSERT_TRUE(page.ok());

    // Every terminator position within the last block, including the very
    // last byte of the page.
    for (std::size_t len = 1; len <= 40; ++len)
    {
        unsigned char *s = page.tail(len);
        for (std::size_t i = 0; i + 1 < len; ++i)
        {
            s[i] = 'a';
        }
        s[len - 1] = 0;

        const lh_byte_t nul = 0;
        EXPECT_EQ(lh_memory_scan(s, &nul, 1), static_cast<const lh_ptr>(s + len - 1)) << len;
    }
}

TEST(memory_scan_page, wide_scan_stops_before_guard_page)
{
    GuardedPage page;
    ASSERT_TRUE(page.ok());

    const lh_byte_t nul2[2] = {0, 0};
    for (std::size_t units = 1; units <= 20; ++units)
    {
        unsigned char *s = page.tail(2 * units);
        for (std::size_t i = 0; i + 2 < 2 * units; i += 2)
        {
            s[i] = 'a';
            s[i + 1] = 0;
        }
        s[2 * units - 2] = 0;
        s[2 * units - 1] = 0;

        EXPECT_EQ(lh_memory_scan_step(s, nul2, 2, 2),
                  static_cast<const lh_ptr>(s + 2 * units - 2))
            << units;
    }
}

} // namespace
