#include <lh/test/cpp/death.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include <lh/test/cpp/failure.h>

#ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#    define NOMINMAX
#endif
#include <windows.h>

namespace lh::test
{

void
prepare_process()
{
    /* Children inherit it. */
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
#if defined(_MSC_VER) || defined(_UCRT)
    _set_abort_behavior(0u, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
}

namespace
{

std::wstring
program_path()
{
    std::vector<wchar_t> path(32768u);

    return std::wstring(path.data(),
                        GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size())));
}

} // namespace

void
start_child(unsigned index, bool &is_child, ending &end)
{
    const lh_test_entry_t *entry = lh_test_get_entry(current_test());
    const std::string name =
        std::string(lh_test_entry_get_suite(entry)) + "." + lh_test_entry_get_name(entry);
    /* Names of tests are identifiers: no quotes and no letters beyond ASCII. */
    std::wstring command = L"\"" + program_path() + L"\" --death=" + std::to_wstring(index) +
                           L" \"" + std::wstring(name.begin(), name.end()) + L"\"";
    SECURITY_ATTRIBUTES inherited = {sizeof(inherited), nullptr, TRUE};
    HANDLE reader = nullptr;
    HANDLE writer = nullptr;

    (void)is_child;
    if (!CreatePipe(&reader, &writer, &inherited, 0u))
    {
        return;
    }
    SetHandleInformation(reader, HANDLE_FLAG_INHERIT, 0u);

    const HANDLE nowhere =
        CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    &inherited, OPEN_EXISTING, 0u, nullptr);
    STARTUPINFOW startup = {};
    PROCESS_INFORMATION process = {};

    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = nowhere;
    startup.hStdOutput = nowhere;
    startup.hStdError = writer;

    const BOOL started = CreateProcessW(nullptr, &command[0], nullptr, nullptr, TRUE, 0u, nullptr,
                                        nullptr, &startup, &process);

    CloseHandle(nowhere);
    CloseHandle(writer);
    if (started)
    {
        char part[512];
        DWORD size = 0u;
        DWORD status = 0u;

        while (ReadFile(reader, part, sizeof(part), &size, nullptr) && size != 0u)
        {
            end.output.append(part, size);
        }
        WaitForSingleObject(process.hProcess, INFINITE);
        end.started = GetExitCodeProcess(process.hProcess, &status) != 0;
        end.status = static_cast<long>(status);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    CloseHandle(reader);
}

} // namespace lh::test
