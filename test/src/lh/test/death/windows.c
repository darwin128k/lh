#include <lh/test/death/child.h>

#include <stdio.h>
#include <stdlib.h>

#ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#    define NOMINMAX
#endif
#include <windows.h>

/** The longest path and command line of Windows, in characters. */
#define LH_TEST_DEATH_CHILD_PATH_MAX 32768U

lh_void
lh_test_death_child_prepare(lh_void)
{
    /* Children inherit it. */
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
#if defined(_MSC_VER) || defined(_UCRT)
    _set_abort_behavior(0u, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
}

lh_bool_t
lh_test_death_child_start(lh_test_death_child_t *self, const lh_test_entry_t *entry,
                          lh_uint_t index)
{
    static wchar_t path[LH_TEST_DEATH_CHILD_PATH_MAX];
    static wchar_t command[LH_TEST_DEATH_CHILD_PATH_MAX + 512U];
    lh_char_t name[256];
    wchar_t wide_name[256];
    lh_usize_t length = 0u;

    while (length < sizeof(name) - 1u && lh_test_entry_get_char(entry, length) != '\0')
    {
        name[length] = lh_test_entry_get_char(entry, length);
        /* Names of tests are identifiers: no quotes and no letters beyond ASCII. */
        wide_name[length] = (wchar_t)name[length];
        ++length;
    }
    wide_name[length] = L'\0';
    GetModuleFileNameW(NULL, path, LH_TEST_DEATH_CHILD_PATH_MAX);
    _snwprintf(command, sizeof(command) / sizeof(command[0]), L"\"%ls\" --death=%u \"%ls\"", path,
               index, wide_name);

    SECURITY_ATTRIBUTES inherited = {sizeof(inherited), NULL, TRUE};
    HANDLE reader = NULL;
    HANDLE writer = NULL;

    if (!CreatePipe(&reader, &writer, &inherited, 0u))
    {
        return lh_bool_false;
    }
    SetHandleInformation(reader, HANDLE_FLAG_INHERIT, 0u);

    const HANDLE nowhere =
        CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    &inherited, OPEN_EXISTING, 0u, NULL);
    STARTUPINFOW startup = {0};
    PROCESS_INFORMATION process = {0};

    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = nowhere;
    startup.hStdOutput = nowhere;
    startup.hStdError = writer;

    const BOOL started =
        CreateProcessW(NULL, command, NULL, NULL, TRUE, 0u, NULL, NULL, &startup, &process);

    CloseHandle(nowhere);
    CloseHandle(writer);
    if (started)
    {
        char part[512];
        DWORD size = 0u;
        DWORD status = 0u;

        while (ReadFile(reader, part, sizeof(part), &size, NULL) && size != 0u)
        {
            lh_test_death_child_append(self, part, size);
        }
        WaitForSingleObject(process.hProcess, INFINITE);
        self->started =
            GetExitCodeProcess(process.hProcess, &status) ? lh_bool_true : lh_bool_false;
        self->survived = status == 0u ? lh_bool_true : lh_bool_false;
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    CloseHandle(reader);
    return lh_bool_false;
}
