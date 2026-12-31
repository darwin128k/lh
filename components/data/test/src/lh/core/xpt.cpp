/**
 * @file xpt.cpp
 * @brief Reading a SAS XPORT v5 dataset out of memory: layout, variables, kinds and cells.
 */

#include <gtest/gtest.h>

#include <lh/core/real.h>
#include <lh/core/xpt.h>
#include <lh/core/xpt/header.h>
#include <lh/core/xpt/namestr.h>
#include <lh/core/xpt/text.h>
#include <lh/expect/death.h>

#include <cstdlib>
#include <initializer_list>
#include <string>
#include <vector>

namespace
{

/* ── bytes ───────────────────────────────────────────────────────────────── */

lh_memory_view_t
view_of(const std::string &bytes)
{
    lh_memory_view_t view;
    lh_memory_view_init(&view, bytes.data(), bytes.size());
    return view;
}

std::string
bytes_of_view(const lh_memory_view_t &view)
{
    const lh_usize_t size = lh_memory_view_get_size(&view);
    if (size == 0U)
    {
        return std::string();
    }
    const char *begin = static_cast<const char *>(lh_memory_view_get_begin(&view));

    return std::string(begin, size);
}

std::string
text_of(lh_str_view_t view)
{
    const lh_usize_t size = lh_str_view_get_size(&view);

    return size == 0U ? std::string() : std::string(lh_str_view_get_data(&view), size);
}

std::string
bytes_of(std::initializer_list<int> values)
{
    std::string bytes;

    for (const int value : values)
    {
        bytes.push_back(static_cast<char>(value));
    }
    return bytes;
}

/* ── a synthetic file ────────────────────────────────────────────────────── */

const std::string k_marker = "HEADER RECORD*******";
const std::string k_library_header = "LIBRARY HEADER RECORD!!!!!!!";
const std::string k_namestr_header = "NAMESTR HEADER RECORD!!!!!!!";
const std::string k_obs_header = "OBS     HEADER RECORD!!!!!!!";

struct variable_spec
{
    std::string name;
    lh_usize_t length;
};

void
append_header(std::string &bytes, const std::string &name)
{
    std::string record(LH_XPT_HEADER_RECORD_SIZE, ' ');
    record.replace(0U, k_marker.size(), k_marker);
    record.replace(LH_XPT_HEADER_NAME_OFFSET, name.size(), name);
    bytes += record;
}

void
append_namestr(std::string &bytes, const std::string &name, lh_usize_t length)
{
    std::string record(LH_XPT_NAMESTR_RECORD_SIZE, ' ');
    record[LH_XPT_NAMESTR_LENGTH_OFFSET] = static_cast<char>((length >> 8) & 0xFFU);
    record[LH_XPT_NAMESTR_LENGTH_OFFSET + 1U] = static_cast<char>(length & 0xFFU);

    std::string padded = name;
    padded.resize(LH_XPT_NAMESTR_NAME_SIZE, ' ');
    record.replace(LH_XPT_NAMESTR_NAME_OFFSET, LH_XPT_NAMESTR_NAME_SIZE, padded);

    bytes += record;
}

lh_usize_t
aligned_filler(const std::vector<variable_spec> &variables)
{
    /* Two 80-byte headers, then the records: a well-formed file puts the OBS
       header at the next 80-byte boundary after them. */
    const lh_usize_t count = static_cast<lh_usize_t>(variables.size());
    const lh_usize_t records_end =
        2U * LH_XPT_HEADER_RECORD_SIZE + count * LH_XPT_NAMESTR_RECORD_SIZE;
    const lh_usize_t aligned =
        ((records_end + LH_XPT_HEADER_RECORD_SIZE - 1U) / LH_XPT_HEADER_RECORD_SIZE) *
        LH_XPT_HEADER_RECORD_SIZE;

    return aligned - records_end;
}

/* @p nvars_field is exactly four bytes: it replaces the field, never grows the
   record. @p filler is what sits between the records and the OBS header. */
std::string
build_file(const std::vector<variable_spec> &variables, const std::vector<std::string> &rows,
           const std::string &nvars_field, lh_usize_t filler)
{
    std::string bytes;
    append_header(bytes, k_library_header);

    const lh_usize_t namestr_header = static_cast<lh_usize_t>(bytes.size());
    append_header(bytes, k_namestr_header);
    bytes.replace(namestr_header + LH_XPT_HEADER_NVARS_OFFSET, LH_XPT_HEADER_NVARS_SIZE,
                  nvars_field);

    for (const variable_spec &variable : variables)
    {
        append_namestr(bytes, variable.name, variable.length);
    }
    bytes.append(filler, ' ');

    append_header(bytes, k_obs_header);

    for (const std::string &row : rows)
    {
        bytes += row;
    }
    return bytes;
}

std::string
build_aligned_file(const std::vector<variable_spec> &variables,
                   const std::vector<std::string> &rows, const std::string &nvars_field)
{
    return build_file(variables, rows, nvars_field, aligned_filler(variables));
}

/* A text column (SEX, two bytes) and a numeric one (AGE, eight bytes). The
   first AGE cell is an IBM number whose every byte is printable — exponent 65
   and a mantissa of spaces — so a reader that judged a column by its first row
   would take the whole column for text. */
std::vector<variable_spec>
survey_variables()
{
    return {{"SEX", 2U}, {"AGE", 8U}};
}

std::vector<std::string>
survey_rows()
{
    return {
        std::string("M ") + bytes_of({0x41, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20}),
        std::string("F ") + bytes_of({0x41, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}),
        std::string("  ") + bytes_of({0x2E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}),
    };
}

std::string
survey_file()
{
    return build_aligned_file(survey_variables(), survey_rows(), "   2");
}

/* One eight-byte column of @p rows rows: the cell of row @p odd_row is an IBM
   number, every other cell is printable from end to end. */
std::string
column_file(lh_usize_t rows, lh_usize_t odd_row)
{
    const std::vector<variable_spec> variables = {{"VALUE", 8U}};
    std::vector<std::string> data;

    for (lh_usize_t index = 0U; index < rows; index = index + 1U)
    {
        data.push_back(index == odd_row
                           ? bytes_of({0x41, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00})
                           : bytes_of({0x41, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20}));
    }
    return build_aligned_file(variables, data, "   1");
}

/* A numeric column only four bytes long: shorter than an XPORT numeric cell. */
std::string
short_cell_file()
{
    const std::vector<variable_spec> variables = {{"SHORT", 4U}};
    const std::vector<std::string> rows = {bytes_of({0x41, 0x10, 0x00, 0x00})};

    return build_aligned_file(variables, rows, "   1");
}

/* A text column whose cell holds a NUL before its padding. */
std::string
nul_text_file()
{
    const std::vector<variable_spec> variables = {{"LABEL", 6U}};
    const std::vector<std::string> rows = {std::string("A\0B   ", 6)};

    return build_aligned_file(variables, rows, "   1");
}

/* A column whose name is nothing but the padding the file writes. */
std::string
nameless_file()
{
    const std::vector<variable_spec> variables = {{"", 8U}};
    const std::vector<std::string> rows = {
        bytes_of({0x41, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20})};

    return build_aligned_file(variables, rows, "   1");
}

/* ── allocators ──────────────────────────────────────────────────────────── */

struct counting
{
    int allocs = 0;
    int frees = 0;
    lh_memory_allocator_t allocator{};

    counting()
    {
        lh_memory_allocator_init(&allocator, &counting::alloc, &counting::dealloc);
        lh_memory_allocator_set_context(&allocator, this);
    }

    static lh_ptr
    alloc(lh_self_ptr self, lh_usize_t size)
    {
        ++static_cast<counting *>(self)->allocs;

        return std::malloc(size);
    }

    static lh_void
    dealloc(lh_self_ptr self, lh_ptr ptr)
    {
        ++static_cast<counting *>(self)->frees;
        std::free(ptr);
    }
};

lh_ptr
refuse_alloc(lh_self_ptr, lh_usize_t)
{
    return nullptr;
}

lh_void
refuse_dealloc(lh_self_ptr, lh_ptr)
{
}

/* ── a reader whose bytes and allocator outlive it ───────────────────────── */

struct reader
{
    counting allocator;
    std::string bytes;
    lh_xpt_t xpt{};

    explicit reader(const std::string &file) : bytes(file)
    {
        lh_xpt_clear(&xpt);
    }

    ~reader()
    {
        lh_xpt_deinit(&xpt);
    }

    lh_bool_t
    open()
    {
        return lh_xpt_try_init(&xpt, &allocator.allocator, view_of(bytes));
    }
};

} // namespace

/* ── accessors ───────────────────────────────────────────────────────────── */

TEST(xpt_accessors, start_empty_and_store_what_they_are_given)
{
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);

    EXPECT_EQ(lh_xpt_get_variables(&xpt), nullptr);
    EXPECT_EQ(lh_xpt_get_variable_count(&xpt), 0U);
    EXPECT_EQ(lh_xpt_get_row_size(&xpt), 0U);
    EXPECT_EQ(lh_xpt_get_observation_count(&xpt), 0U);
    EXPECT_EQ(lh_xpt_get_namestr_offset(&xpt), 0U);
    EXPECT_EQ(lh_xpt_get_data_offset(&xpt), 0U);
    EXPECT_EQ(lh_memory_view_get_size(lh_xpt_get_view(&xpt)), 0U);

    const std::string bytes(16, 'x');
    lh_xpt_variable_t block[2];
    counting allocator;

    lh_xpt_set_view(&xpt, view_of(bytes));
    lh_xpt_set_variables(&xpt, block);
    lh_xpt_set_allocator(&xpt, &allocator.allocator);
    lh_xpt_set_variable_count(&xpt, 2U);
    lh_xpt_set_row_size(&xpt, 10U);
    lh_xpt_set_observation_count(&xpt, 7U);
    lh_xpt_set_namestr_offset(&xpt, 160U);
    lh_xpt_set_data_offset(&xpt, 560U);

    EXPECT_EQ(lh_memory_view_get_size(lh_xpt_get_view(&xpt)), 16U);
    EXPECT_EQ(lh_xpt_get_variables(&xpt), block);
    EXPECT_EQ(lh_xpt_get_variables_mut(&xpt), block);
    EXPECT_NE(lh_xpt_get_allocator(&xpt), &allocator.allocator);
    EXPECT_EQ(lh_xpt_get_allocator_mut(&xpt), lh_xpt_get_allocator(&xpt));
    EXPECT_EQ(lh_xpt_get_variable_count(&xpt), 2U);
    EXPECT_EQ(lh_xpt_get_row_size(&xpt), 10U);
    EXPECT_EQ(lh_xpt_get_observation_count(&xpt), 7U);
    EXPECT_EQ(lh_xpt_get_namestr_offset(&xpt), 160U);
    EXPECT_EQ(lh_xpt_get_data_offset(&xpt), 560U);

    /* The block is borrowed: nothing here releases it. */
    lh_xpt_set_variables(&xpt, nullptr);
}

/* ── reading a dataset ───────────────────────────────────────────────────── */

TEST(xpt_try_init, reads_the_layout_the_variables_and_their_kinds)
{
    reader file(survey_file());
    ASSERT_TRUE(file.open());

    EXPECT_EQ(lh_xpt_get_variable_count(&file.xpt), 2U);
    EXPECT_EQ(lh_xpt_get_namestr_offset(&file.xpt), 160U);
    EXPECT_EQ(lh_xpt_get_data_offset(&file.xpt), 560U);
    EXPECT_EQ(lh_xpt_get_row_size(&file.xpt), 10U);
    EXPECT_EQ(lh_xpt_get_observation_count(&file.xpt), 3U);

    const lh_xpt_variable_t *sex = lh_xpt_get_variable(&file.xpt, 0U);
    EXPECT_EQ(text_of(lh_xpt_variable_get_name(sex)), "SEX");
    EXPECT_EQ(lh_xpt_variable_get_length(sex), 2U);
    EXPECT_EQ(lh_xpt_variable_get_offset(sex), 0U);
    EXPECT_EQ(lh_xpt_variable_get_kind(sex), lh_xpt_variable_kind_character);

    const lh_xpt_variable_t *age = lh_xpt_get_variable(&file.xpt, 1U);
    EXPECT_EQ(text_of(lh_xpt_variable_get_name(age)), "AGE");
    EXPECT_EQ(lh_xpt_variable_get_length(age), 8U);
    EXPECT_EQ(lh_xpt_variable_get_offset(age), 2U);
    EXPECT_EQ(lh_xpt_variable_get_kind(age), lh_xpt_variable_kind_numeric);
}

TEST(xpt_try_get_variable, hands_out_a_descriptor_or_nothing)
{
    reader file(survey_file());
    ASSERT_TRUE(file.open());

    EXPECT_NE(lh_xpt_try_get_variable(&file.xpt, 0U), nullptr);
    EXPECT_NE(lh_xpt_try_get_variable_mut(&file.xpt, 1U), nullptr);
    EXPECT_EQ(lh_xpt_try_get_variable(&file.xpt, 2U), nullptr);
    EXPECT_EQ(lh_xpt_try_get_variable_mut(&file.xpt, 2U), nullptr);
}

TEST(xpt_find_variable, returns_the_position_or_lh_xpt_invalid)
{
    reader file(survey_file());
    ASSERT_TRUE(file.open());

    EXPECT_EQ(lh_xpt_find_variable(&file.xpt, lh_str_view_lit("SEX")), 0U);
    EXPECT_EQ(lh_xpt_find_variable(&file.xpt, lh_str_view_lit("AGE")), 1U);
    EXPECT_EQ(lh_xpt_find_variable(&file.xpt, lh_str_view_lit("age")), LH_XPT_INVALID);
    EXPECT_EQ(lh_xpt_find_variable(&file.xpt, lh_str_view_lit("NOPE")), LH_XPT_INVALID);
}

TEST(xpt_find_variable, refuses_an_empty_name_against_nameless_variables)
{
    reader file(nameless_file());
    ASSERT_TRUE(file.open());
    ASSERT_EQ(text_of(lh_xpt_variable_get_name(lh_xpt_get_variable(&file.xpt, 0U))), "");

    EXPECT_EQ(lh_xpt_find_variable(&file.xpt, lh_str_view_empty()), LH_XPT_INVALID);
    EXPECT_EQ(lh_xpt_find_variable(&file.xpt, lh_str_view_lit("")), LH_XPT_INVALID);
    EXPECT_EQ(lh_xpt_find_variable(&file.xpt, lh_str_view_lit("AGE")), LH_XPT_INVALID);
}

/* ── observations and cells ──────────────────────────────────────────────── */

TEST(xpt_try_get_observation, hands_out_whole_rows)
{
    reader file(survey_file());
    ASSERT_TRUE(file.open());
    const std::vector<std::string> rows = survey_rows();

    lh_memory_view_t row;
    ASSERT_TRUE(lh_xpt_try_get_observation(&file.xpt, 0U, &row));
    EXPECT_EQ(lh_memory_view_get_size(&row), 10U);
    EXPECT_EQ(bytes_of_view(row), rows[0]);

    ASSERT_TRUE(lh_xpt_try_get_observation(&file.xpt, 2U, &row));
    EXPECT_EQ(bytes_of_view(row), rows[2]);

    EXPECT_FALSE(lh_xpt_try_get_observation(&file.xpt, 3U, &row));
}

TEST(xpt_try_get_cell, hands_out_one_cell_and_refuses_what_is_not_there)
{
    reader file(survey_file());
    ASSERT_TRUE(file.open());

    lh_memory_view_t cell;
    ASSERT_TRUE(lh_xpt_try_get_cell(&file.xpt, 0U, 0U, &cell));
    EXPECT_EQ(bytes_of_view(cell), "M ");

    ASSERT_TRUE(lh_xpt_try_get_cell(&file.xpt, 1U, 1U, &cell));
    EXPECT_EQ(lh_memory_view_get_size(&cell), 8U);
    EXPECT_EQ(bytes_of_view(cell), bytes_of({0x41, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}));

    EXPECT_FALSE(lh_xpt_try_get_cell(&file.xpt, 0U, 2U, &cell));
    EXPECT_FALSE(lh_xpt_try_get_cell(&file.xpt, 3U, 0U, &cell));
}

TEST(xpt_try_get_cell, hands_out_a_cell_shorter_than_a_numeric_one)
{
    reader file(short_cell_file());
    ASSERT_TRUE(file.open());
    ASSERT_EQ(lh_xpt_variable_get_kind(lh_xpt_get_variable(&file.xpt, 0U)),
              lh_xpt_variable_kind_numeric);

    lh_memory_view_t cell;
    ASSERT_TRUE(lh_xpt_try_get_cell(&file.xpt, 0U, 0U, &cell));
    EXPECT_EQ(lh_memory_view_get_size(&cell), 4U);
}

#if LH_REAL_ENABLED
TEST(xpt_try_get_number, decodes_an_ibm_cell_and_reports_a_missing_one)
{
    reader file(survey_file());
    ASSERT_TRUE(file.open());

    lh_real_t value = 0.0f;
    lh_bool_t missing = lh_bool_false;

    /* Exponent 65, mantissa 0x100000: 1.0. */
    ASSERT_TRUE(lh_xpt_try_get_number(&file.xpt, 1U, 1U, &value, &missing));
    EXPECT_FALSE(missing);
    EXPECT_EQ(value, static_cast<lh_real_t>(1.0f));

    /* A dot in the first byte: the cell holds no value at all. */
    ASSERT_TRUE(lh_xpt_try_get_number(&file.xpt, 2U, 1U, &value, &missing));
    EXPECT_TRUE(missing);
    EXPECT_EQ(value, static_cast<lh_real_t>(0.0f));

    /* Exponent 65, mantissa 0x202020: 2 + 2^-7 + 2^-15. Every byte of it is
       printable, which is why a column is judged by all of its first rows. */
    ASSERT_TRUE(lh_xpt_try_get_number(&file.xpt, 0U, 1U, &value, &missing));
    EXPECT_FALSE(missing);
    EXPECT_EQ(value, static_cast<lh_real_t>(2.0f + 1.0f / 128.0f + 1.0f / 32768.0f));
}

TEST(xpt_try_get_number, refuses_a_text_column_and_an_unknown_observation)
{
    reader file(survey_file());
    ASSERT_TRUE(file.open());

    lh_real_t value = 1.0f;
    lh_bool_t missing = lh_bool_false;

    EXPECT_FALSE(lh_xpt_try_get_number(&file.xpt, 0U, 0U, &value, &missing));
    EXPECT_FALSE(lh_xpt_try_get_number(&file.xpt, 3U, 1U, &value, &missing));
    EXPECT_EQ(value, static_cast<lh_real_t>(1.0f));
    EXPECT_FALSE(missing);
}

TEST(xpt_try_get_number, refuses_a_cell_shorter_than_a_numeric_one)
{
    reader file(short_cell_file());
    ASSERT_TRUE(file.open());

    lh_real_t value = 1.0f;
    lh_bool_t missing = lh_bool_false;

    EXPECT_FALSE(lh_xpt_try_get_number(&file.xpt, 0U, 0U, &value, &missing));
    EXPECT_EQ(value, static_cast<lh_real_t>(1.0f));
}
#endif /* LH_REAL_ENABLED */

TEST(xpt_try_get_text, cuts_at_the_first_nul_and_trims_the_padding)
{
    reader file(survey_file());
    ASSERT_TRUE(file.open());

    lh_str_view_t text;
    ASSERT_TRUE(lh_xpt_try_get_text(&file.xpt, 0U, 0U, &text));
    EXPECT_EQ(text_of(text), "M");
    ASSERT_TRUE(lh_xpt_try_get_text(&file.xpt, 1U, 0U, &text));
    EXPECT_EQ(text_of(text), "F");
    ASSERT_TRUE(lh_xpt_try_get_text(&file.xpt, 2U, 0U, &text));
    EXPECT_EQ(text_of(text), "");

    EXPECT_FALSE(lh_xpt_try_get_text(&file.xpt, 0U, 2U, &text));
    EXPECT_FALSE(lh_xpt_try_get_text(&file.xpt, 3U, 0U, &text));
}

TEST(xpt_try_get_text, cuts_a_cell_at_its_first_nul)
{
    reader file(nul_text_file());
    ASSERT_TRUE(file.open());

    lh_str_view_t text;
    ASSERT_TRUE(lh_xpt_try_get_text(&file.xpt, 0U, 0U, &text));
    EXPECT_EQ(text_of(text), "A");
}

/* ── what a column holds ─────────────────────────────────────────────────── */

TEST(xpt_scan_variable_kind, is_not_fooled_by_a_numeric_row_that_looks_like_text)
{
    reader file(survey_file());
    ASSERT_TRUE(file.open());

    lh_memory_view_t cell;
    ASSERT_TRUE(lh_xpt_try_get_cell(&file.xpt, 0U, 1U, &cell));
    EXPECT_TRUE(lh_xpt_text_is_printable(&cell));
    ASSERT_TRUE(lh_xpt_try_get_cell(&file.xpt, 1U, 1U, &cell));
    EXPECT_FALSE(lh_xpt_text_is_printable(&cell));

    EXPECT_EQ(lh_xpt_scan_variable_kind(&file.xpt, 0U), lh_xpt_variable_kind_character);
    EXPECT_EQ(lh_xpt_scan_variable_kind(&file.xpt, 1U), lh_xpt_variable_kind_numeric);
}

TEST(xpt_scan_variable_kind, is_text_only_when_all_of_the_first_fifty_rows_are_printable)
{
    /* The one numeric cell is the 51st row: outside the window. */
    reader outside(column_file(LH_XPT_KIND_SCAN_COUNT + 1U, LH_XPT_KIND_SCAN_COUNT));
    ASSERT_TRUE(outside.open());
    EXPECT_EQ(lh_xpt_get_observation_count(&outside.xpt), LH_XPT_KIND_SCAN_COUNT + 1U);
    EXPECT_EQ(lh_xpt_scan_variable_kind(&outside.xpt, 0U), lh_xpt_variable_kind_character);
    EXPECT_EQ(lh_xpt_variable_get_kind(lh_xpt_get_variable(&outside.xpt, 0U)),
              lh_xpt_variable_kind_character);

    /* The one numeric cell is the 50th row: the last one inside it. */
    reader inside(column_file(LH_XPT_KIND_SCAN_COUNT + 1U, LH_XPT_KIND_SCAN_COUNT - 1U));
    ASSERT_TRUE(inside.open());
    EXPECT_EQ(lh_xpt_scan_variable_kind(&inside.xpt, 0U), lh_xpt_variable_kind_numeric);
    EXPECT_EQ(lh_xpt_variable_get_kind(lh_xpt_get_variable(&inside.xpt, 0U)),
              lh_xpt_variable_kind_numeric);
}

/* ── the layout a file may get wrong ─────────────────────────────────────── */

TEST(xpt_try_read_layout, recovers_the_count_from_the_distance_between_the_headers)
{
    /* The count field says one variable, the file holds two, and the OBS header
       follows the records with no filler: nothing lines up, but the distance
       between the headers is exactly two records. */
    reader file(build_file(survey_variables(), survey_rows(), "   1", 0U));
    ASSERT_TRUE(file.open());

    EXPECT_EQ(lh_xpt_get_variable_count(&file.xpt), 2U);
    EXPECT_EQ(lh_xpt_get_namestr_offset(&file.xpt), 160U);
    EXPECT_EQ(lh_xpt_get_data_offset(&file.xpt), 520U);
    EXPECT_EQ(lh_xpt_get_row_size(&file.xpt), 10U);
    EXPECT_EQ(lh_xpt_get_observation_count(&file.xpt), 3U);
    EXPECT_EQ(text_of(lh_xpt_variable_get_name(lh_xpt_get_variable(&file.xpt, 1U))), "AGE");
}

TEST(xpt_try_read_layout, refuses_a_distance_that_is_not_whole_records)
{
    /* The count field says one variable and the OBS header sits 80 bytes past
       the two records: the distance is 320, no whole number of them. */
    const std::string bytes = build_file(survey_variables(), survey_rows(), "   1", 40U);
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);

    EXPECT_FALSE(lh_xpt_try_read_layout(&xpt, view_of(bytes)));
}

/* ── refusals ────────────────────────────────────────────────────────────── */

TEST(xpt_try_read_layout, refuses_a_view_that_is_not_one)
{
    counting allocator;
    lh_xpt_t xpt;
    const std::string bytes = survey_file();

    /* Nothing to point at: the header search would assert on the null begin. */
    lh_memory_view_t uninitialized;
    lh_memory_view_init_empty(&uninitialized);
    lh_xpt_clear(&xpt);
    EXPECT_FALSE(lh_xpt_try_read_layout(&xpt, uninitialized));
    EXPECT_FALSE(lh_xpt_try_init(&xpt, &allocator.allocator, uninitialized));

    /* No bytes, but a real address: still no header to find. */
    const char nothing[] = "";
    lh_memory_view_t empty;
    lh_memory_view_init(&empty, nothing, 0U);
    lh_xpt_clear(&xpt);
    EXPECT_FALSE(lh_xpt_try_read_layout(&xpt, empty));
    EXPECT_FALSE(lh_xpt_try_init(&xpt, &allocator.allocator, empty));

    /* A real file still reads. */
    lh_xpt_clear(&xpt);
    EXPECT_TRUE(lh_xpt_try_read_layout(&xpt, view_of(bytes)));

    EXPECT_EQ(allocator.allocs, 0);
}

TEST(xpt_try_init, refuses_bytes_that_are_not_a_dataset)
{
    counting allocator;
    lh_xpt_t xpt;

    const std::string garbage(500, 'A');
    lh_xpt_clear(&xpt);
    EXPECT_FALSE(lh_xpt_try_init(&xpt, &allocator.allocator, view_of(garbage)));
    EXPECT_EQ(lh_xpt_get_variables(&xpt), nullptr);

    /* A NAMESTR header with no OBS header behind it. */
    std::string alone;
    append_header(alone, k_namestr_header);
    lh_xpt_clear(&xpt);
    EXPECT_FALSE(lh_xpt_try_init(&xpt, &allocator.allocator, view_of(alone)));

    /* The OBS header in front of the NAMESTR header. */
    std::string reversed;
    append_header(reversed, k_obs_header);
    append_header(reversed, k_namestr_header);
    lh_xpt_clear(&xpt);
    EXPECT_FALSE(lh_xpt_try_init(&xpt, &allocator.allocator, view_of(reversed)));

    EXPECT_EQ(allocator.allocs, 0);
    EXPECT_EQ(allocator.frees, 0);
}

TEST(xpt_try_init, refuses_when_the_allocator_refuses)
{
    lh_memory_allocator_t refusing;
    lh_memory_allocator_init(&refusing, &refuse_alloc, &refuse_dealloc);

    const std::string bytes = survey_file();
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);

    EXPECT_FALSE(lh_xpt_try_init(&xpt, &refusing, view_of(bytes)));
    EXPECT_EQ(lh_xpt_get_variables(&xpt), nullptr);
    EXPECT_EQ(lh_xpt_get_variable_count(&xpt), 0U);
}

/* ── lifetime ────────────────────────────────────────────────────────────── */

TEST(xpt_try_init, releases_what_a_previous_init_left_behind)
{
    reader file(survey_file());
    ASSERT_TRUE(file.open());
    ASSERT_EQ(file.allocator.allocs, 1);
    ASSERT_EQ(file.allocator.frees, 0);

    ASSERT_TRUE(file.open());
    EXPECT_EQ(file.allocator.allocs, 2);
    EXPECT_EQ(file.allocator.frees, 1);
}

TEST(xpt_reading_steps, can_be_run_one_by_one)
{
    counting allocator;
    const std::string bytes = survey_file();
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);
    lh_xpt_set_allocator(&xpt, &allocator.allocator);

    ASSERT_TRUE(lh_xpt_try_read_layout(&xpt, view_of(bytes)));
    EXPECT_EQ(lh_xpt_get_variable_count(&xpt), 2U);
    EXPECT_EQ(lh_xpt_get_variables(&xpt), nullptr);

    ASSERT_TRUE(lh_xpt_try_alloc_variables(&xpt));
    EXPECT_NE(lh_xpt_get_variables(&xpt), nullptr);
    EXPECT_EQ(lh_xpt_get_row_size(&xpt), 0U);
    EXPECT_EQ(lh_xpt_get_observation_count(&xpt), 0U);

    ASSERT_TRUE(lh_xpt_try_read_variables(&xpt));
    EXPECT_EQ(lh_xpt_get_row_size(&xpt), 10U);
    EXPECT_EQ(lh_xpt_get_observation_count(&xpt), 3U);
    /* Nothing has looked at the data yet, so no column has been judged. */
    EXPECT_EQ(lh_xpt_variable_get_kind(lh_xpt_get_variable(&xpt, 0U)),
              lh_xpt_variable_kind_numeric);

    lh_xpt_read_kinds(&xpt);
    EXPECT_EQ(lh_xpt_variable_get_kind(lh_xpt_get_variable(&xpt, 0U)),
              lh_xpt_variable_kind_character);
    EXPECT_EQ(lh_xpt_variable_get_kind(lh_xpt_get_variable(&xpt, 1U)),
              lh_xpt_variable_kind_numeric);

    EXPECT_EQ(allocator.allocs, 1);
    lh_xpt_deinit(&xpt);
    EXPECT_EQ(allocator.frees, 1);
    EXPECT_EQ(lh_xpt_get_variables(&xpt), nullptr);
}

TEST(xpt_deinit, releases_the_variable_block_exactly_once)
{
    counting allocator;
    const std::string bytes = survey_file();
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);
    ASSERT_TRUE(lh_xpt_try_init(&xpt, &allocator.allocator, view_of(bytes)));
    ASSERT_EQ(allocator.allocs, 1);

    lh_xpt_deinit(&xpt);
    EXPECT_EQ(allocator.frees, 1);
    EXPECT_EQ(lh_xpt_get_variables(&xpt), nullptr);

    /* A cleared dataset owns nothing: releasing it again calls no callback. */
    lh_xpt_deinit(&xpt);
    EXPECT_EQ(allocator.frees, 1);
}

/* ── checked forms ───────────────────────────────────────────────────────── */

TEST(xpt_checked_forms, die_on_what_the_try_forms_refuse)
{
    reader file(survey_file());
    ASSERT_TRUE(file.open());

    lh_memory_view_t row;
    lh_str_view_t text;

    LH_EXPECT_CHECK_DEATH(lh_xpt_get_variable(&file.xpt, 2U));
    LH_EXPECT_CHECK_DEATH(lh_xpt_get_variable_mut(&file.xpt, 2U));
    LH_EXPECT_CHECK_DEATH(lh_xpt_get_observation(&file.xpt, 3U, &row));
    LH_EXPECT_CHECK_DEATH(lh_xpt_get_cell(&file.xpt, 0U, 2U, &row));
    LH_EXPECT_CHECK_DEATH(lh_xpt_get_cell(&file.xpt, 3U, 0U, &row));
    LH_EXPECT_CHECK_DEATH(lh_xpt_get_text(&file.xpt, 0U, 2U, &text));
    LH_EXPECT_CHECK_DEATH(lh_xpt_scan_variable_kind(&file.xpt, 2U));

#if LH_REAL_ENABLED
    lh_real_t value = 0.0f;
    lh_bool_t missing = lh_bool_false;

    LH_EXPECT_CHECK_DEATH(lh_xpt_get_number(&file.xpt, 0U, 0U, &value, &missing));
    LH_EXPECT_CHECK_DEATH(lh_xpt_get_number(&file.xpt, 3U, 1U, &value, &missing));
#endif /* LH_REAL_ENABLED */
}

TEST(xpt_init, dies_on_bytes_that_are_not_a_dataset)
{
    counting allocator;
    const std::string garbage(500, 'A');
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);

    LH_EXPECT_CHECK_DEATH(lh_xpt_init(&xpt, &allocator.allocator, view_of(garbage)));
}

TEST(xpt, refuses_null_pointers)
{
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);
    counting allocator;
    lh_memory_view_t row;
    lh_str_view_t text;

    LH_EXPECT_DEATH(lh_xpt_clear(nullptr));
    LH_EXPECT_DEATH(lh_xpt_deinit(nullptr));
    LH_EXPECT_DEATH(lh_xpt_get_view(nullptr));
    LH_EXPECT_DEATH(lh_xpt_get_variables(nullptr));
    LH_EXPECT_DEATH(lh_xpt_get_allocator(nullptr));
    LH_EXPECT_DEATH(lh_xpt_get_variable_count(nullptr));
    LH_EXPECT_DEATH(lh_xpt_get_row_size(nullptr));
    LH_EXPECT_DEATH(lh_xpt_get_observation_count(nullptr));
    LH_EXPECT_DEATH(lh_xpt_get_namestr_offset(nullptr));
    LH_EXPECT_DEATH(lh_xpt_get_data_offset(nullptr));
    LH_EXPECT_DEATH(lh_xpt_set_allocator(&xpt, nullptr));
    LH_EXPECT_DEATH(lh_xpt_try_init(nullptr, &allocator.allocator, lh_str_view_empty()));
    LH_EXPECT_DEATH(lh_xpt_try_get_variable(nullptr, 0U));
    LH_EXPECT_DEATH(lh_xpt_find_variable(nullptr, lh_str_view_lit("AGE")));
    LH_EXPECT_DEATH(lh_xpt_try_get_observation(nullptr, 0U, &row));
    LH_EXPECT_DEATH(lh_xpt_try_get_cell(nullptr, 0U, 0U, &row));
    LH_EXPECT_DEATH(lh_xpt_try_get_text(nullptr, 0U, 0U, &text));

#if LH_REAL_ENABLED
    lh_real_t value = 0.0f;
    lh_bool_t missing = lh_bool_false;

    LH_EXPECT_DEATH(lh_xpt_try_get_number(nullptr, 0U, 0U, &value, &missing));
#endif /* LH_REAL_ENABLED */
}
