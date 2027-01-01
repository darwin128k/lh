#include <lh/core/memory.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/pages.h>

// Two pages, the second one inaccessible: a scan that reads past the
// terminator into it faults. lh_memory_scan has no haystack length, so block
// reads must stay within the page the terminator is on.
// Start of the last @p n bytes of the accessible page.
lh_byte_t *
guarded_page_tail(lh_test_pages_t *pages, lh_usize_t n)
{
    return pages->begin + pages->page_size - n;
}

lh_bool_t
guarded_page_init(lh_test_pages_t *pages)
{
    lh_test_pages_init(pages, 2u);
    return lh_test_pages_protect(pages, 1u);
}

lh_void
memory_scan_page_byte_scan_stops_before_guard_page(lh_test_t *test)
{
    lh_test_pages_t page;

    lh_test_require(test, guarded_page_init(&page));

    // Every terminator position within the last block, including the very
    // last byte of the page.
    for (lh_usize_t len = 1; len <= 40; ++len)
    {
        unsigned char *s = guarded_page_tail(&page, len);
        for (lh_usize_t i = 0; i + 1 < len; ++i)
        {
            s[i] = 'a';
        }
        s[len - 1] = 0;

        const lh_byte_t nul = 0;
        lh_test_at(test, len);
        lh_test_check_eq(test, lh_memory_scan(s, &nul, 1), (const lh_ptr)(s + len - 1));
    }
}

lh_void
memory_scan_page_wide_scan_stops_before_guard_page(lh_test_t *test)
{
    lh_test_pages_t page;

    lh_test_require(test, guarded_page_init(&page));

    const lh_byte_t nul2[2] = {0, 0};
    for (lh_usize_t units = 1; units <= 20; ++units)
    {
        unsigned char *s = guarded_page_tail(&page, 2 * units);
        for (lh_usize_t i = 0; i + 2 < 2 * units; i += 2)
        {
            s[i] = 'a';
            s[i + 1] = 0;
        }
        s[2 * units - 2] = 0;
        s[2 * units - 1] = 0;

        lh_test_at(test, units);
        lh_test_check_eq(test, lh_memory_scan_step(s, nul2, 2, 2),
                         (const lh_ptr)(s + 2 * units - 2));
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_scan_page, byte_scan_stops_before_guard_page),
    lh_test_entry_of(memory_scan_page, wide_scan_stops_before_guard_page),
};

const lh_test_list_t lh_core_memory_scan_page_tests = lh_test_list_initializer(entries);
