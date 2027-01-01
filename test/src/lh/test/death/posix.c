#include <lh/test/death/child.h>

#include <errno.h>
#include <stdio.h>

#include <fcntl.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

lh_void
lh_test_death_child_prepare(lh_void)
{
}

lh_bool_t
lh_test_death_child_start(lh_test_death_child_t *self, const lh_test_entry_t *entry,
                          lh_uint_t index)
{
    int ends[2];

    (lh_void) entry;
    (lh_void) index;
    if (pipe(ends) != 0)
    {
        return lh_bool_false;
    }
    /* What is still in the buffers would be written by both. */
    fflush(NULL);

    const pid_t child = fork();

    if (child < 0)
    {
        close(ends[0]);
        close(ends[1]);
        return lh_bool_false;
    }
    if (child == 0)
    {
        const struct rlimit no_core = {0, 0};
        const int nowhere = open("/dev/null", O_WRONLY);

        setrlimit(RLIMIT_CORE, &no_core);
        dup2(nowhere, STDOUT_FILENO);
        dup2(ends[1], STDERR_FILENO);
        close(nowhere);
        close(ends[0]);
        close(ends[1]);
        return lh_bool_true;
    }
    close(ends[1]);
    for (;;)
    {
        char part[512];
        const ssize_t size = read(ends[0], part, sizeof(part));

        if (size > 0)
        {
            lh_test_death_child_append(self, part, (lh_usize_t)size);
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
            return lh_bool_false;
        }
    }
    self->started = lh_bool_true;
    self->survived = status == 0 ? lh_bool_true : lh_bool_false;
    return lh_bool_false;
}
