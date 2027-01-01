/**
 * @file show.h
 * @brief Any value as the text a failed check shows.
 *
 * Numbers, texts, addresses, pairs and everything with `begin()` and `end()` are written
 * out. What is left is named by its size: a test that wants more compares a member.
 */

#ifndef LH_TEST_CPP_SHOW_H
#define LH_TEST_CPP_SHOW_H

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace lh::test
{

/** @brief A hexadecimal address; `nullptr` for none. */
std::string
show_address(std::uintptr_t address);

/** @brief Enough digits to tell two numbers of the type apart. */
std::string
show_real(double value, int digits);

/** @brief @p text in quotes, with the characters nobody sees as escapes. */
std::string
show_text(std::string_view text);

template <typename T, typename = void> struct is_range : std::false_type
{
};

template <typename T>
struct is_range<T, std::void_t<decltype(std::begin(std::declval<const T &>())),
                               decltype(std::end(std::declval<const T &>()))>> : std::true_type
{
};

template <typename T> struct is_pair : std::false_type
{
};

template <typename A, typename B> struct is_pair<std::pair<A, B>> : std::true_type
{
};

/** @brief ::show_text of @p text; characters beyond ASCII as `\x`. */
std::string
show_text(std::wstring_view text);

/** @brief @p value as text. */
template <typename T>
std::string
show(const T &value)
{
    if constexpr (std::is_same_v<T, bool>)
    {
        return value ? "true" : "false";
    }
    else if constexpr (std::is_null_pointer_v<T>)
    {
        return "nullptr";
    }
    else if constexpr (std::is_enum_v<T>)
    {
        return show(static_cast<std::underlying_type_t<T>>(value));
    }
    else if constexpr (std::is_integral_v<T> && std::is_signed_v<T>)
    {
        return std::to_string(static_cast<long long>(value));
    }
    else if constexpr (std::is_integral_v<T>)
    {
        return std::to_string(static_cast<unsigned long long>(value));
    }
    else if constexpr (std::is_floating_point_v<T>)
    {
        return show_real(static_cast<double>(value), std::is_same_v<T, float> ? 9 : 17);
    }
    else if constexpr (std::is_function_v<T>)
    {
        return show_address(reinterpret_cast<std::uintptr_t>(&value));
    }
    else if constexpr (std::is_pointer_v<T>)
    {
        using pointee = std::remove_cv_t<std::remove_pointer_t<T>>;

        if constexpr (std::is_same_v<pointee, char> || std::is_same_v<pointee, wchar_t>)
        {
            return value == nullptr ? "nullptr" : show_text(const_cast<const pointee *>(value));
        }
        else
        {
            return show_address(reinterpret_cast<std::uintptr_t>(value));
        }
    }
    else if constexpr (std::is_convertible_v<const T &, std::string_view>)
    {
        return show_text(std::string_view(value));
    }
    else if constexpr (std::is_convertible_v<const T &, std::wstring_view>)
    {
        return show_text(std::wstring_view(value));
    }
    else if constexpr (is_pair<T>::value)
    {
        return "{" + show(value.first) + ", " + show(value.second) + "}";
    }
    else if constexpr (is_range<T>::value)
    {
        /* A range may hand out a stand-in for its item, as std::vector<bool> does. */
        using item_type = typename std::iterator_traits<decltype(std::begin(value))>::value_type;
        std::string text = "{";

        for (const auto &item : value)
        {
            text += (text.size() > 1u ? ", " : "") + show<item_type>(item);
        }
        return text + "}";
    }
    else
    {
        return "(" + std::to_string(sizeof(T)) + " bytes)";
    }
}

} // namespace lh::test

#endif /* LH_TEST_CPP_SHOW_H */
