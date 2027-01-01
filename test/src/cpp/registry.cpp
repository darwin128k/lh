#include <lh/test/cpp/registry.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <set>

#include <lh/test/cpp/death.h>
#include <lh/test/cpp/failure.h>
#include <lh/test/main.h>

namespace lh::test
{

namespace
{

struct record
{
    std::string suite;
    std::string name;
    maker make;
};

/* In functions: a test may add itself before the statics of this file are made. */
std::vector<record> &
records()
{
    static std::vector<record> list;
    return list;
}

std::vector<std::function<void()>> &
expansions()
{
    static std::vector<std::function<void()>> list;
    return list;
}

/** The same tests, in the same order, as lh_test reads them. */
std::vector<lh_test_entry_t> entries;

constexpr char death_option[] = "--death=";

lh_ssize_t
write_stdout(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
{
    const char *bytes = static_cast<const char *>(buf);
    const std::size_t written = std::fwrite(bytes, 1u, size, stdout);

    (void)self;
    /* A test may end the process: the lines so far have to be out. */
    if (size != 0u && bytes[size - 1u] == '\n')
    {
        std::fflush(stdout);
    }
    return static_cast<lh_ssize_t>(written);
}

void
unexpected(const char *what)
{
    failed(severity::fatal, "test", 0u, "exception") = message() << what;
}

lh_void
run_record(lh_test_t *test)
{
    const record &chosen =
        records()[static_cast<std::size_t>(lh_test_get_entry(test) - entries.data())];

    set_current_test(test);
    restart_death_index();
    try
    {
        run_test_case(*chosen.make());
    }
    catch (const std::exception &error)
    {
        unexpected(error.what());
    }
    catch (...)
    {
        unexpected("not a std::exception");
    }
    set_current_test(nullptr);
}

/* Two tests of one name cannot be chosen apart. */
bool
names_are_unique()
{
    std::set<std::string> names;
    bool unique = true;

    for (const record &item : records())
    {
        const std::string name = item.suite + "." + item.name;

        if (!names.insert(name).second)
        {
            std::fprintf(stderr, "two tests are called %s\n", name.c_str());
            unique = false;
        }
    }
    return unique;
}

} // namespace

bool
add(std::string suite, std::string name, maker make)
{
    records().push_back({std::move(suite), std::move(name), std::move(make)});
    return true;
}

bool
add_expansion(std::function<void()> expand)
{
    expansions().push_back(std::move(expand));
    return true;
}

std::vector<int>
range(int first, int last)
{
    std::vector<int> numbers;

    for (int i = first; i < last; ++i)
    {
        numbers.push_back(i);
    }
    return numbers;
}

void
run_test_case(test_case &test)
{
    const unsigned before = fatal_failures();

    test.set_up();
    if (fatal_failures() == before && !lh_test_is_skipped(current_test()))
    {
        test.lh_test_body();
    }
    test.tear_down();
}

int
run(int argc, char **argv)
{
    lh_io_writer_t writer;
    const bool is_child =
        argc == 3 && std::strncmp(argv[1], death_option, sizeof(death_option) - 1u) == 0;

    prepare_process();
    for (const auto &expand : expansions())
    {
        expand();
    }
    if (!names_are_unique())
    {
        return LH_TEST_MAIN_FAILED;
    }
    for (const record &item : records())
    {
        entries.push_back({item.suite.c_str(), item.name.c_str(), run_record});
    }
    lh_io_writer_init(&writer, write_stdout, nullptr);
    if (is_child)
    {
        char *arguments[] = {argv[0], argv[2]};

        set_child_index(
            static_cast<unsigned>(std::strtoul(argv[1] + sizeof(death_option) - 1u, nullptr, 10)));
        (void)lh_test_main(2, arguments, entries.data(), entries.size(), &writer);
        /* The statement that should have died was not even reached. */
        return 0;
    }
    return lh_test_main(argc, argv, entries.data(), entries.size(), &writer);
}

} // namespace lh::test
