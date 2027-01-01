#include <lh/test/cpp/death.h>

#include <cerrno>
#include <cstdio>

#include <fcntl.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

namespace lh::test
{

void
prepare_process()
{
}

void
start_child(unsigned index, bool &is_child, ending &end)
{
    int ends[2];

    (void)index;
    if (pipe(ends) != 0)
    {
        return;
    }
    /* What is still in the buffers would be written by both. */
    std::fflush(nullptr);

    const pid_t child = fork();

    if (child < 0)
    {
        close(ends[0]);
        close(ends[1]);
        return;
    }
    if (child == 0)
    {
        const rlimit no_core = {0, 0};
        const int nowhere = open("/dev/null", O_WRONLY);

        setrlimit(RLIMIT_CORE, &no_core);
        dup2(nowhere, STDOUT_FILENO);
        dup2(ends[1], STDERR_FILENO);
        close(nowhere);
        close(ends[0]);
        close(ends[1]);
        is_child = true;
        return;
    }
    close(ends[1]);
    for (;;)
    {
        char part[512];
        const ssize_t size = read(ends[0], part, sizeof(part));

        if (size > 0)
        {
            end.output.append(part, static_cast<std::size_t>(size));
        }
        else if (size == 0 || errno != EINTR)
        {
            break;
        }
    }
    close(ends[0]);

    int status = 0;

    while (waitpid(child, &status, 0) < 0)
    {
        if (errno != EINTR)
        {
            return;
        }
    }
    end.started = true;
    end.status = status;
}

} // namespace lh::test
