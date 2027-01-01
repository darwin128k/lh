#include <lh/test/os/net/flags.h>

#if defined(_WIN32)
#    include <windows.h>
#else
#    include <fcntl.h>
#endif

lh_void
lh_test_os_net_check_flags(lh_test_t *test, lh_os_system_net_socket_handle_t handle)
{
#if defined(_WIN32)
    DWORD flags = 0;

    lh_test_require(test, GetHandleInformation((HANDLE)handle, &flags));
    lh_test_check_eq(test, flags & HANDLE_FLAG_INHERIT, 0u);
#else
    const int flags = fcntl((int)handle, F_GETFD, 0);
    const int status = fcntl((int)handle, F_GETFL, 0);

    lh_test_require_ge(test, flags, 0);
    lh_test_require_ge(test, status, 0);
    lh_test_check_ne(test, flags & FD_CLOEXEC, 0);
    lh_test_check_ne(test, status & O_NONBLOCK, 0);
#endif
}
