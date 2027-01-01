/**
 * @file mapped_pages.h
 * @brief Scoped native pages for tests that change memory protection.
 *
 * The mapping owns whole pages of the actual system page size, so protecting
 * it cannot affect the allocator, neighbouring globals or other tests.
 */

#ifndef LH_TEST_MAPPED_PAGES_H
#define LH_TEST_MAPPED_PAGES_H

#include <cstddef>

#if defined(_WIN32)
#    define WIN32_LEAN_AND_MEAN
#    include <windows.h>
#else
#    include <sys/mman.h>
#    include <unistd.h>
#endif

namespace lh::test
{

class mapped_pages
{
public:
    explicit mapped_pages(std::size_t count) : m_count(count)
    {
#if defined(_WIN32)
        SYSTEM_INFO info;
        GetSystemInfo(&info);
        m_page = static_cast<std::size_t>(info.dwPageSize);
        m_base = static_cast<unsigned char *>(
            VirtualAlloc(nullptr, size(), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
#else
        const long page = sysconf(_SC_PAGESIZE);
        if (page <= 0)
        {
            return;
        }
        m_page = static_cast<std::size_t>(page);
        void *base = mmap(nullptr, size(), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        m_base = base == MAP_FAILED ? nullptr : static_cast<unsigned char *>(base);
#endif
    }

    ~mapped_pages()
    {
        if (m_base == nullptr)
        {
            return;
        }
#if defined(_WIN32)
        VirtualFree(m_base, 0, MEM_RELEASE);
#else
        munmap(m_base, size());
#endif
    }

    mapped_pages(const mapped_pages &) = delete;
    mapped_pages &operator=(const mapped_pages &) = delete;

    unsigned char *data() const { return m_base; }

    std::size_t page_size() const { return m_page; }

    std::size_t size() const { return m_count * m_page; }

    bool protect_none(std::size_t index) const
    {
        if (m_base == nullptr || index >= m_count)
        {
            return false;
        }
        // Native protection is intentional: the core scan tests must also
        // run with the LH OS library disabled.
#if defined(_WIN32)
        DWORD old;
        return VirtualProtect(m_base + index * m_page, m_page, PAGE_NOACCESS, &old) != 0;
#else
        return mprotect(m_base + index * m_page, m_page, PROT_NONE) == 0;
#endif
    }

    // Ask the native OS whether a read/execute transition is permitted.
    // The test compares LH's result to this policy, without running code.
    bool protect_read_execute() const
    {
        if (m_base == nullptr)
        {
            return false;
        }
#if defined(_WIN32)
        DWORD old;
        return VirtualProtect(m_base, size(), PAGE_EXECUTE_READ, &old) != 0;
#else
        return mprotect(m_base, size(), PROT_READ | PROT_EXEC) == 0;
#endif
    }

private:
    unsigned char *m_base = nullptr;
    std::size_t m_page = 0;
    std::size_t m_count;
};

} // namespace lh::test

#endif /* LH_TEST_MAPPED_PAGES_H */
