#include <lh/test/pages.h>

#include <lh/core/null.h>

#include <sys/mman.h>
#include <unistd.h>

lh_void
lh_test_pages_init(lh_test_pages_t *self, lh_usize_t count)
{
    const long page = sysconf(_SC_PAGESIZE);

    self->begin = lh_null;
    self->count = count;
    self->page_size = page > 0 ? (lh_usize_t)page : 0u;
    if (self->page_size != 0u)
    {
        lh_void *begin = mmap(lh_null, lh_test_pages_get_size(self), PROT_READ | PROT_WRITE,
                              MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

        self->begin = begin == MAP_FAILED ? lh_null : begin;
    }
}

lh_void
lh_test_pages_deinit(lh_test_pages_t *self)
{
    if (self->begin != lh_null)
    {
        munmap(self->begin, lh_test_pages_get_size(self));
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
    return self->begin != lh_null && index < self->count &&
           mprotect(self->begin + index * self->page_size, self->page_size, PROT_NONE) == 0;
}

lh_bool_t
lh_test_pages_make_executable(lh_test_pages_t *self)
{
    return self->begin != lh_null &&
           mprotect(self->begin, lh_test_pages_get_size(self), PROT_READ | PROT_EXEC) == 0;
}
