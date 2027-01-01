#include <lh/core/util/wchar.h>
#include <lh/core/util/wstr/case/map.h>
#include <lh/core/util/wstr/ptr.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
wchar_case_map_ascii_lower_upper_roundtrip(lh_test_t *test)
{
    lh_test_check_eq(test, lh_wchar_to_lower(L'A'), L'a');
    lh_test_check_eq(test, lh_wchar_to_lower(L'z'), L'z');
    lh_test_check_eq(test, lh_wchar_to_upper(L'a'), L'A');
    lh_test_check_eq(test, lh_wchar_to_upper(L'9'), L'9');
    lh_test_check_eq(test, lh_wchar_to_upper(lh_wchar_to_lower(L'M')), L'M');
}

lh_void
wchar_case_map_cyrillic_simple_mapping(lh_test_t *test)
{
    const lh_wchar_t cap = (lh_wchar_t)0x0410;
    const lh_wchar_t low = (lh_wchar_t)0x0430;
    lh_test_check_eq(test, lh_wchar_to_lower(cap), low);
    lh_test_check_eq(test, lh_wchar_to_upper(low), cap);
}

lh_void
wchar_case_map_greek_simple_mapping(lh_test_t *test)
{
    const lh_wchar_t cap = (lh_wchar_t)0x0391; // Α GREEK CAPITAL LETTER ALPHA
    const lh_wchar_t low = (lh_wchar_t)0x03B1; // α GREEK SMALL LETTER ALPHA
    lh_test_check_eq(test, lh_wchar_to_lower(cap), low);
    lh_test_check_eq(test, lh_wchar_to_upper(low), cap);
}

lh_void
wchar_case_map_armenian_simple_mapping(lh_test_t *test)
{
    const lh_wchar_t cap = (lh_wchar_t)0x0531; // Ա ARMENIAN CAPITAL LETTER AYB
    const lh_wchar_t low = (lh_wchar_t)0x0561; // ա ARMENIAN SMALL LETTER AYB
    lh_test_check_eq(test, lh_wchar_to_lower(cap), low);
    lh_test_check_eq(test, lh_wchar_to_upper(low), cap);
}

lh_void
wchar_case_map_no_mapping_is_identity(lh_test_t *test)
{
    // EURO SIGN — no case mapping anywhere in the UCD; also exercises a block with no
    // data at all (the two-level table's "no block" sentinel path).
    const lh_wchar_t euro = (lh_wchar_t)0x20AC;
    lh_test_check_eq(test, lh_wchar_to_lower(euro), euro);
    lh_test_check_eq(test, lh_wchar_to_upper(euro), euro);
}

lh_void
wchar_case_map_block_boundary_neighbors(lh_test_t *test)
{
    // The two-level table indexes by 256-code-point block (c >> 8); exercise a mapped
    // pair on each side of a real block boundary. 0x01FE is the last mapped pair in
    // block 1 (0x0100..0x01FF); 0x0200 is the first mapped pair in block 2 (0x0200..).
    lh_test_check_eq(test, lh_wchar_to_lower((lh_wchar_t)0x01FE), (lh_wchar_t)0x01FF);
    lh_test_check_eq(test, lh_wchar_to_lower((lh_wchar_t)0x0200), (lh_wchar_t)0x0201);
}

lh_void
wstr_raw_to_lower_maps_prefix_in_place(lh_test_t *test)
{
    lh_wchar_t buf[] = {L'H', L'i', L'!', L'\0'};
    lh_wstr_cptr end = lh_wstr_ptr_to_lower(buf, 3);
    lh_test_check_eq(test, end, buf + 3);
    lh_test_check_eq(test, buf[0], L'h');
    lh_test_check_eq(test, buf[1], L'i');
    lh_test_check_eq(test, buf[2], L'!');
}

lh_void
wstr_raw_to_upper_maps_prefix_in_place(lh_test_t *test)
{
    lh_wchar_t buf[] = {L'a', L'B', L'\0'};
    lh_wstr_cptr end = lh_wstr_ptr_to_upper(buf, 2);
    lh_test_check_eq(test, end, buf + 2);
    lh_test_check_eq(test, buf[0], L'A');
    lh_test_check_eq(test, buf[1], L'B');
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(wchar_case_map, ascii_lower_upper_roundtrip),
    lh_test_entry_of(wchar_case_map, cyrillic_simple_mapping),
    lh_test_entry_of(wchar_case_map, greek_simple_mapping),
    lh_test_entry_of(wchar_case_map, armenian_simple_mapping),
    lh_test_entry_of(wchar_case_map, no_mapping_is_identity),
    lh_test_entry_of(wchar_case_map, block_boundary_neighbors),
    lh_test_entry_of(wstr_raw_to_lower, maps_prefix_in_place),
    lh_test_entry_of(wstr_raw_to_upper, maps_prefix_in_place),
};

const lh_test_list_t lh_core_util_wstr_case_map_tests = lh_test_list_initializer(entries);
