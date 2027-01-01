#include <lh/core/memory/std.h>
#include <lh/os/memory.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/pages.h>

lh_void
os_memory_protect_changes_and_restores_access(lh_test_t *test)
{
    lh_test_pages_t page;

    lh_test_pages_init(&page, 1U);
    lh_test_require_ne(test, page.begin, lh_null);
    const lh_usize_t size = lh_test_pages_get_size(&page);

    lh_test_require(test, lh_os_memory_protect(page.begin, size, lh_os_memory_access_read));
    lh_test_check_eq(test, page.begin[0], 0U);
    /* Data pages need read/write access, not executable access. The OS may
       forbid write and execute together. */
    lh_test_require(test,
                    lh_os_memory_protect(page.begin, size,
                                         lh_os_memory_access_read | lh_os_memory_access_write));
    lh_memory_std_set(page.begin, 0x5A, 16);
    lh_test_check_eq(test, page.begin[15], 0x5AU);
    lh_test_pages_deinit(&page);
}

lh_void
os_memory_protect_execute_follows_native_policy(lh_test_t *test)
{
    lh_test_pages_t reference;
    lh_test_pages_t page;

    lh_test_pages_init(&reference, 1U);
    lh_test_require_ne(test, reference.begin, lh_null);
    lh_test_pages_init(&page, 1U);
    lh_test_require_ne(test, page.begin, lh_null);
    const lh_usize_t size = lh_test_pages_get_size(&page);
    const lh_bool_t is_allowed = lh_test_pages_make_executable(&reference);

    lh_test_check_eq(test,
                     lh_os_memory_protect(page.begin, size,
                                          lh_os_memory_access_read | lh_os_memory_access_execute),
                     is_allowed);
    lh_test_require(test,
                    lh_os_memory_protect(page.begin, size,
                                         lh_os_memory_access_read | lh_os_memory_access_write));
    page.begin[0] = 1U;
    lh_test_check_eq(test, page.begin[0], 1U);
    lh_test_pages_deinit(&page);
    lh_test_pages_deinit(&reference);
}

lh_void
os_memory_protect_widens_an_unaligned_range_to_its_pages(lh_test_t *test)
{
    lh_test_pages_t pages;

    lh_test_pages_init(&pages, 2U);
    lh_test_require_ne(test, pages.begin, lh_null);
    const lh_usize_t size = lh_test_pages_get_size(&pages);

    lh_test_require(test, lh_os_memory_protect(pages.begin, size, lh_os_memory_access_read));
    /* An unaligned range straddles the boundary. Both complete pages must
       become writable, including bytes outside the requested range. */
    lh_test_require(test,
                    lh_os_memory_protect(pages.begin + pages.page_size - 3U, 5U,
                                         lh_os_memory_access_read | lh_os_memory_access_write));
    pages.begin[0] = 1U;
    pages.begin[size - 1U] = 2U;
    lh_test_check_eq(test, pages.begin[0], 1U);
    lh_test_check_eq(test, pages.begin[size - 1U], 2U);
    lh_test_pages_deinit(&pages);
}

lh_void
os_memory_protect_rejects_an_empty_range(lh_test_t *test)
{
    lh_test_pages_t page;

    lh_test_pages_init(&page, 1U);
    lh_test_require_ne(test, page.begin, lh_null);
    lh_test_check(test, !lh_os_memory_protect(lh_null, 16U, lh_os_memory_access_read));
    lh_test_check(test, !lh_os_memory_protect(page.begin, 0U, lh_os_memory_access_read));
    lh_test_pages_deinit(&page);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_memory, protect_changes_and_restores_access),
    lh_test_entry_of(os_memory, protect_execute_follows_native_policy),
    lh_test_entry_of(os_memory, protect_widens_an_unaligned_range_to_its_pages),
    lh_test_entry_of(os_memory, protect_rejects_an_empty_range),
};

const lh_test_list_t lh_os_memory_tests = lh_test_list_initializer(entries);
