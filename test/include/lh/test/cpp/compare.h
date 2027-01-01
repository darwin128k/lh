/**
 * @file compare.h
 * @brief The comparisons of the checks.
 *
 * The operators of the compared types decide. Two integers are compared as numbers
 * whatever their signs, as the C checks do it: -1 is not the largest unsigned number.
 */

#ifndef LH_TEST_CPP_COMPARE_H
#define LH_TEST_CPP_COMPARE_H

#include <type_traits>

#include <lh/test/cpp/show.h>
#include <lh/test/cpp/verdict.h>

namespace lh::test
{

/** @brief Whether @p T and @p U are integers of which exactly one has a sign. */
template <typename T, typename U>
inline constexpr bool is_mixed =
    std::is_integral_v<T> && std::is_integral_v<U> && std::is_signed_v<T> != std::is_signed_v<U>;

template <typename T, typename U>
bool
is_equal(const T &left, const U &right)
{
    if constexpr (is_mixed<T, U>)
    {
        if constexpr (std::is_signed_v<T>)
        {
            return left >= 0 && static_cast<unsigned long long>(left) == right;
        }
        else
        {
            return is_equal(right, left);
        }
    }
    else
    {
        return static_cast<bool>(left == right);
    }
}

template <typename T, typename U>
bool
is_less(const T &left, const U &right)
{
    if constexpr (is_mixed<T, U>)
    {
        if constexpr (std::is_signed_v<T>)
        {
            return left < 0 || static_cast<unsigned long long>(left) < right;
        }
        else
        {
            return right >= 0 && left < static_cast<unsigned long long>(right);
        }
    }
    else
    {
        return static_cast<bool>(left < right);
    }
}

/** @brief The verdict on a comparison that came out as @p holds. */
template <typename T, typename U>
verdict
judge(bool holds, const T &left, const U &right)
{
    return holds ? verdict(true) : verdict::differs(show(left), show(right));
}

template <typename T, typename U>
verdict
check_eq(const T &left, const U &right)
{
    return judge(is_equal(left, right), left, right);
}

template <typename T, typename U>
verdict
check_ne(const T &left, const U &right)
{
    return judge(!is_equal(left, right), left, right);
}

template <typename T, typename U>
verdict
check_lt(const T &left, const U &right)
{
    return judge(is_less(left, right), left, right);
}

/** Written with its own operator and not as `!(right < left)`: a NaN fails every order. */
template <typename T, typename U>
verdict
check_le(const T &left, const U &right)
{
    if constexpr (is_mixed<T, U>)
    {
        return judge(!is_less(right, left), left, right);
    }
    else
    {
        return judge(static_cast<bool>(left <= right), left, right);
    }
}

template <typename T, typename U>
verdict
check_gt(const T &left, const U &right)
{
    return judge(is_less(right, left), left, right);
}

template <typename T, typename U>
verdict
check_ge(const T &left, const U &right)
{
    if constexpr (is_mixed<T, U>)
    {
        return judge(!is_less(left, right), left, right);
    }
    else
    {
        return judge(static_cast<bool>(left >= right), left, right);
    }
}

/** @brief Two NUL-terminated texts have the same characters; none equals only none. */
verdict
check_text_eq(const char *left, const char *right);

/** @brief ::check_text_eq of wide texts. */
verdict
check_text_eq(const wchar_t *left, const wchar_t *right);

/** @brief Two numbers are at most four steps of a `float` apart; a NaN equals nothing. */
verdict
check_float_eq(float left, float right);

/** @brief Two numbers are at most @p distance apart. */
verdict
check_near(double left, double right, double distance);

} // namespace lh::test

#endif /* LH_TEST_CPP_COMPARE_H */
