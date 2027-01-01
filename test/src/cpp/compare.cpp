#include <lh/test/cpp/compare.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace lh::test
{

std::string
show_address(std::uintptr_t address)
{
    char text[2u + 2u * sizeof(address) + 1u];

    if (address == 0u)
    {
        return "nullptr";
    }
    std::snprintf(text, sizeof(text), "0x%llx", static_cast<unsigned long long>(address));
    return text;
}

std::string
show_real(double value, int digits)
{
    char text[64];

    std::snprintf(text, sizeof(text), "%.*g", digits, value);
    return text;
}

std::string
show_text(std::string_view text)
{
    std::string shown = "\"";

    for (const char ch : text)
    {
        const unsigned code = static_cast<unsigned char>(ch);

        if (ch == '\n')
        {
            shown += "\\n";
        }
        else if (ch == '"' || ch == '\\')
        {
            shown += '\\';
            shown += ch;
        }
        else if (code < 0x20u || code == 0x7fu)
        {
            char escape[5];

            std::snprintf(escape, sizeof(escape), "\\x%02x", code);
            shown += escape;
        }
        else
        {
            shown += ch;
        }
    }
    return shown + "\"";
}

std::string
show_text(std::wstring_view text)
{
    std::string shown = "L\"";

    for (const wchar_t ch : text)
    {
        if (ch >= L' ' && ch < 0x7f && ch != L'"' && ch != L'\\')
        {
            shown += static_cast<char>(ch);
        }
        else
        {
            char escape[16];

            std::snprintf(escape, sizeof(escape), "\\x%04lx", static_cast<unsigned long>(ch));
            shown += escape;
        }
    }
    return shown + "\"";
}

verdict
check_text_eq(const wchar_t *left, const wchar_t *right)
{
    const bool equal =
        left == nullptr || right == nullptr ? left == right : std::wcscmp(left, right) == 0;

    return judge(equal, left, right);
}

verdict
check_text_eq(const char *left, const char *right)
{
    const bool equal =
        left == nullptr || right == nullptr ? left == right : std::strcmp(left, right) == 0;

    return judge(equal, left, right);
}

namespace
{

/* The bits of a float as a number that grows with it, so that the distance of two is the
   number of floats between them. Both zeros are in the middle. */
std::int64_t
float_position(float value)
{
    std::uint32_t bits;

    std::memcpy(&bits, &value, sizeof(bits));

    const std::int64_t size = bits & 0x7fffffffu;

    return (bits >> 31u) != 0u ? -size : size;
}

constexpr std::int64_t float_steps = 4;

} // namespace

verdict
check_float_eq(float left, float right)
{
    const std::int64_t distance = float_position(left) - float_position(right);

    return judge(!std::isnan(left) && !std::isnan(right) && distance <= float_steps &&
                     distance >= -float_steps,
                 left, right);
}

verdict
check_near(double left, double right, double distance)
{
    return judge(left == right || std::fabs(left - right) <= distance, left, right);
}

} // namespace lh::test
