/**
 * @file registry.h
 * @brief The list of tests of a program, filled before `main`.
 *
 * C writes the list down (`lh/test/entry.h`); C++ can let every test add itself. The
 * registry hands the finished list to ::lh_test_main.
 */

#ifndef LH_TEST_CPP_REGISTRY_H
#define LH_TEST_CPP_REGISTRY_H

#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <lh/test/cpp/case.h>

namespace lh::test
{

using maker = std::function<std::unique_ptr<test_case>()>;

/** @brief ::maker of the class @p T. */
template <typename T>
std::unique_ptr<test_case>
make_new()
{
    return std::unique_ptr<test_case>(new T);
}

/** @brief Add the test @p suite.@p name. The result only lets a `static` be written. */
bool
add(std::string suite, std::string name, maker make);

/** @brief Call @p expand when all tests and lists of values are known. */
bool
add_expansion(std::function<void()> expand);

/** @brief Run what the command line asks for; the exit code of the program. */
int
run(int argc, char **argv);

/** @brief The `TEST_P` of the fixture @p F. */
template <typename F>
std::vector<std::pair<std::string, maker>> &
param_tests()
{
    static std::vector<std::pair<std::string, maker>> tests;
    return tests;
}

template <typename F>
bool
add_param(const char *name, maker make)
{
    param_tests<F>().emplace_back(name, std::move(make));
    return true;
}

/** @brief Name a run by its place in the list. */
template <typename T>
std::string
name_by_index(const param_info<T> &info)
{
    return std::to_string(info.index);
}

/** @brief Run the `TEST_P` of @p F for @p params, as `prefix/suite.name/run`. */
template <typename F, typename N = std::string (*)(const param_info<typename F::param_type> &)>
bool
instantiate(const char *prefix, const char *suite, std::vector<typename F::param_type> params,
            N name_run = name_by_index<typename F::param_type>)
{
    /* Not a vector: one of bool has no elements to point to. */
    const auto values =
        std::make_shared<const std::deque<typename F::param_type>>(params.begin(), params.end());

    return add_expansion(
        [=]
        {
            for (const auto &test : param_tests<F>())
            {
                for (std::size_t i = 0; i < values->size(); ++i)
                {
                    const param_info<typename F::param_type> info{(*values)[i], i};

                    add(std::string(prefix) + "/" + suite, test.first + "/" + name_run(info),
                        [values, i, make = test.second]
                        {
                            F::set_param(&(*values)[i]);
                            return make();
                        });
                }
            }
        });
}

/** @brief A list of values. */
template <typename T, typename... Rest>
std::vector<T>
values(T first, Rest... rest)
{
    return {first, static_cast<T>(rest)...};
}

/** @brief The numbers from @p first up to and without @p last. */
std::vector<int>
range(int first, int last);

} // namespace lh::test

#endif /* LH_TEST_CPP_REGISTRY_H */
