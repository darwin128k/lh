#include <lh/test/cpp/failure.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <vector>

namespace lh::test
{

namespace
{

std::atomic<lh_test_t *> the_test{nullptr};

/* lh_test_t belongs to one thread; the checks of several come one after the other. */
std::mutex the_lock;

thread_local unsigned the_fatal_failures = 0;

thread_local std::vector<std::string> the_traces;

/* A check between two tests has nobody to tell: in a static, or in a forgotten thread. */
lh_test_t *
test_or_abort(const char *where)
{
    lh_test_t *test = current_test();

    if (test == nullptr)
    {
        std::fprintf(stderr, "%s: a check outside of a test\n", where);
        std::abort();
    }
    return test;
}

} // namespace

lh_test_t *
current_test()
{
    return the_test.load();
}

void
set_current_test(lh_test_t *test)
{
    the_test.store(test);
}

unsigned
fatal_failures()
{
    return the_fatal_failures;
}

void
failed::operator=(const message &note) const
{
    const verdict::details *details = m_result == nullptr ? nullptr : m_result->why();
    std::string text = details == nullptr ? std::string() : details->note.str();

    const std::string added = note.str();

    text += (text.empty() || added.empty() ? "" : "\n") + added;
    for (const std::string &part : the_traces)
    {
        text += (text.empty() ? "at " : "\nat ") + part;
    }

    lh_test_failure_t failure;
    lh_test_value_t left;
    lh_test_value_t right;
    const bool compared = details != nullptr && details->compared;

    if (compared)
    {
        left = lh_test_value_from_other(details->left.c_str());
        right = lh_test_value_from_other(details->right.c_str());
    }
    lh_test_failure_init(&failure, m_file, m_line, m_expression, compared ? &left : nullptr,
                         compared ? &right : nullptr);
    if (!text.empty())
    {
        lh_test_failure_set_note(&failure, text.c_str());
    }
    if (m_kind == severity::fatal)
    {
        ++the_fatal_failures;
    }

    const std::lock_guard<std::mutex> guard(the_lock);

    lh_test_fail(test_or_abort(m_file), &failure);
}

void
skipped::operator=(const message &reason) const
{
    const std::string text = reason.str();
    const std::lock_guard<std::mutex> guard(the_lock);

    lh_test_skip(test_or_abort("skip"), text.empty() ? nullptr : text.c_str());
}

trace::trace(const message &text)
{
    the_traces.push_back(text.str());
}

trace::~trace()
{
    the_traces.pop_back();
}

} // namespace lh::test
