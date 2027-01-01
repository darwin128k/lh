#include <lh/test/cpp.h>

#include <string>

#include <lh/core/str/format/text.h>
#include <lh/core/util/str/ptr.h>

namespace
{

std::string
format(lh_str_cptr fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    lh_char_t buf[128];
    lh_usize_t written = lh_str_ptr_format_text_v(buf, sizeof(buf), fmt, args);
    va_end(args);
    return std::string(buf, written);
}

TEST(str_ptr_format_text, copies_plain_text)
{
    EXPECT_EQ(format("hello"), "hello");
}

TEST(str_ptr_format_text, formats_percent_literal)
{
    EXPECT_EQ(format("100%%"), "100%");
}

TEST(str_ptr_format_text, formats_char)
{
    EXPECT_EQ(format("[%c]", 'x'), "[x]");
}

TEST(str_ptr_format_text, formats_string)
{
    EXPECT_EQ(format("hi %s!", "there"), "hi there!");
}

TEST(str_ptr_format_text, formats_string_with_precision)
{
    EXPECT_EQ(format("%.3s", "abcdef"), "abc");
}

TEST(str_ptr_format_text, formats_unsigned)
{
    EXPECT_EQ(format("%u", 27015U), "27015");
}

TEST(str_ptr_format_text, formats_signed_negative)
{
    EXPECT_EQ(format("%d", -42), "-42");
}

TEST(str_ptr_format_text, formats_hex_lower_and_upper)
{
    EXPECT_EQ(format("%x %X", 0xABu, 0xABu), "ab AB");
}

TEST(str_ptr_format_text, zero_pads_width)
{
    EXPECT_EQ(format("%05u", 42U), "00042");
}

TEST(str_ptr_format_text, zero_pads_negative_keeps_sign_first)
{
    EXPECT_EQ(format("%05d", -42), "-0042");
}

TEST(str_ptr_format_text, left_justifies_with_spaces)
{
    EXPECT_EQ(format("[%-5d]", 42), "[42   ]");
}

TEST(str_ptr_format_text, right_justifies_with_spaces_by_default)
{
    EXPECT_EQ(format("[%5d]", 42), "[   42]");
}

TEST(str_ptr_format_text, combines_multiple_conversions)
{
    EXPECT_EQ(format("%s:%u (0x%X)", "192.168.0.1", 27015U, 27015U), "192.168.0.1:27015 (0x6987)");
}

TEST(str_ptr_format_text, returns_zero_on_buffer_too_small)
{
    lh_char_t buf[3];
    lh_usize_t written = lh_str_ptr_format_text(buf, sizeof(buf), "%u", 12345U);
    EXPECT_EQ(written, 0U);
}

TEST(str_ptr_format_text, returns_zero_on_width_overflow)
{
    lh_char_t buf[64];
    lh_usize_t written =
        lh_str_ptr_format_text(buf, sizeof(buf), "%99999999999999999999d", 1);
    EXPECT_EQ(written, 0U);
}

TEST(str_ptr_format_text, returns_zero_on_precision_overflow)
{
    lh_char_t buf[64];
    lh_usize_t written =
        lh_str_ptr_format_text(buf, sizeof(buf), "%.99999999999999999999s", "hi");
    EXPECT_EQ(written, 0U);
}

TEST(str_ptr_format_text, returns_zero_on_unknown_conversion)
{
    lh_char_t buf[16];
    lh_usize_t written = lh_str_ptr_format_text(buf, sizeof(buf), "%q", 1);
    EXPECT_EQ(written, 0U);
}

TEST(str_ptr_format_text, variadic_wrapper_matches_v)
{
    lh_char_t buf[32];
    lh_usize_t written = lh_str_ptr_format_text(buf, sizeof(buf), "%s-%u", "id", 7U);
    ASSERT_EQ(written, 4U);
    EXPECT_EQ(std::string(buf, written), "id-7");
}

TEST(str_ptr_format_text_size, counts_without_writing)
{
    EXPECT_EQ(lh_str_ptr_format_text_size("%s-%u", "id", 7U), 4U);
    EXPECT_EQ(lh_str_ptr_format_text_size(""), 0U);
    EXPECT_EQ(lh_str_ptr_format_text_size("%q", 1), LH_STR_PTR_INVALID);
}

} // namespace

TEST(str_format_cstr, writes_the_text_and_its_nul)
{
    char text[16] = "xxxxxxxxxxxxxxx";

    EXPECT_EQ(lh_str_ptr_format_cstr(text, sizeof(text), "%s=%d", "a", 42), 4U);
    EXPECT_STREQ(text, "a=42");
}

TEST(str_format_cstr, a_result_that_does_not_fit_leaves_it_empty)
{
    char text[5] = "xxxx";

    /* Five characters need six bytes with the NUL. */
    EXPECT_EQ(lh_str_ptr_format_cstr(text, sizeof(text), "%s", "hello"), 0U);
    EXPECT_STREQ(text, "");
    EXPECT_EQ(lh_str_ptr_format_cstr(text, sizeof(text), "%s", "hell"), 4U);
    EXPECT_STREQ(text, "hell");
}

TEST(str_ptr_format_text, formats_length_modifiers)
{
    EXPECT_EQ(format("%ld|%lu", -5L, 7UL), "-5|7");
    EXPECT_EQ(format("%lld|%llu", -9000000000LL, 18000000000ULL), "-9000000000|18000000000");
    EXPECT_EQ(format("%llx|%llX", 0x1ffffffffULL, 0xabcdef0123ULL), "1ffffffff|ABCDEF0123");
    EXPECT_EQ(format("%hd|%hhu", -1, 300), "-1|44");
    EXPECT_EQ(format("%zu|%jd", static_cast<lh_usize_t>(42), static_cast<long long>(-3)), "42|-3");
    EXPECT_EQ(format("%5ld|%-4lu|", 12L, 3UL), "   12|3   |");
}

TEST(str_ptr_format_text, formats_fixed_reals_and_pointers)
{
    EXPECT_EQ(format("%f", 1.5), "1.500000");
    EXPECT_EQ(format("%.2f|%.0F", 3.14159, 2.5), "3.14|3");
    EXPECT_EQ(format("%8.3f", -1.25), "  -1.250");
    EXPECT_EQ(format("%p", reinterpret_cast<void *>(0x1234)), "0x1234");
}

std::string
format_cut(lh_usize_t room, lh_str_cptr fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    lh_char_t buf[32];
    const lh_usize_t written = lh_str_ptr_format_text_cut_v(buf, room, fmt, args);
    va_end(args);
    return std::string(buf, written);
}

std::string
format_cstr_cut(lh_usize_t room, lh_str_cptr fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    lh_char_t buf[32];
    const lh_usize_t written = lh_str_ptr_format_cstr_cut_v(buf, room, fmt, args);
    va_end(args);
    EXPECT_EQ(buf[written], '\0');
    return std::string(buf);
}

TEST(str_ptr_format_text_cut, writes_a_result_that_fits_whole)
{
    EXPECT_EQ(format_cut(32U, "id=%d %s", 42, "ok"), "id=42 ok");
}

TEST(str_ptr_format_text_cut, cuts_literals_values_and_padding_at_the_room)
{
    EXPECT_EQ(format_cut(5U, "hello world"), "hello");
    EXPECT_EQ(format_cut(6U, "id=%d!", 123456), "id=123");
    EXPECT_EQ(format_cut(4U, "[%5s]", "ab"), "[   ");
    EXPECT_EQ(format_cut(4U, "[%-5s]", "ab"), "[ab ");
    EXPECT_EQ(format_cut(3U, "%05d", -42), "-00");
    EXPECT_EQ(format_cut(0U, "x"), "");
}

TEST(str_ptr_format_text_cut, a_malformed_mask_writes_nothing)
{
    EXPECT_EQ(format_cut(32U, "bad %y"), "");
}

TEST(str_ptr_format_cstr_cut, keeps_the_nul_after_the_cut)
{
    EXPECT_EQ(format_cstr_cut(6U, "id=%d", 123456), "id=12");
    EXPECT_EQ(format_cstr_cut(32U, "%s", "whole"), "whole");
    EXPECT_EQ(format_cstr_cut(1U, "%s", "gone"), "");
}
