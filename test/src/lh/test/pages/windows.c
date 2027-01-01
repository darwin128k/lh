#include <lh/test/pages.h>

#include <lh/core/null.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

lh_void
lh_test_pages_init(lh_test_pages_t *self, lh_usize_t count)
{
    SYSTEM_INFO info;

    GetSystemInfo(&info);
    self->count = count;
    self->page_size = info.dwPageSize;
    self->begin = VirtualAlloc(lh_null, lh_test_pages_get_size(self), MEM_RESERVE | MEM_COMMIT,
                               PAGE_READWRITE);
}

lh_void
lh_test_pages_deinit(lh_test_pages_t *self)
{
    if (self->begin != lh_null)
    {
        VirtualFree(self->begin, 0, MEM_RELEASE);
        self->begin = lh_null;
    }
}

lh_usize_t
lh_test_pages_get_size(const lh_test_pages_t *self)
{
    return self->count * self->page_size;
}

lh_bool_t
lh_test_pages_protect(lh_test_pages_t *self, lh_usize_t index)
{
    DWORD old;

    return self->begin != lh_null && index < self->count &&
           VirtualProtect(self->begin + index * self->page_size, self->page_size, PAGE_NOACCESS,
                          &old) != 0;
}

lh_bool_t
lh_test_pages_make_executable(lh_test_pages_t *self)
{
    DWORD old;

    return self->begin != lh_null &&
           VirtualProtect(self->begin, lh_test_pages_get_size(self), PAGE_EXECUTE_READ, &old) != 0;
}
