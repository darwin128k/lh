#include <lh/test/cpp/death.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <regex>

#include <lh/test/cpp/failure.h>

namespace lh::test
{

namespace
{

/** Number of the next death check in the running test. */
unsigned the_index = 0;

/** A program started as a child runs one check only. */
bool is_child_program = false;
unsigned the_child_index = 0;

bool
contains(const std::string &output, const char *pattern)
{
    return *pattern == '\0' || std::strcmp(pattern, ".*") == 0 ||
           std::regex_search(output, std::regex(pattern));
}

} // namespace

void
restart_death_index()
{
    the_index = 0;
}

void
set_child_index(unsigned index)
{
    is_child_program = true;
    the_child_index = index;
}

death::death(const char *statement, const char *pattern, const char *file, unsigned line)
{
    const unsigned index = the_index++;
    ending end = {false, 0, {}};

    if (is_child_program)
    {
        m_is_child = index == the_child_index;
        return;
    }
    start_child(index, m_is_child, end);
    if (m_is_child)
    {
        return;
    }
    if (!end.started)
    {
        failed(severity::expected, file, line, statement) = message() << "no child process";
    }
    else if (end.status == 0)
    {
        failed(severity::expected, file, line, statement) = message() << "did not die; stderr: "
                                                                      << end.output;
    }
    else if (!contains(end.output, pattern))
    {
        failed(severity::expected, file, line, statement) =
            message() << "died without the text " << pattern << "; stderr: " << end.output;
    }
}

death::~death()
{
    if (m_is_child)
    {
        std::fflush(stderr);
        std::_Exit(0);
    }
}

} // namespace lh::test
