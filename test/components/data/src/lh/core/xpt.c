/**
 * @file xpt.c
 * @brief Reading a SAS XPORT v5 dataset out of memory: layout, variables, kinds and cells.
 */

#include <stdlib.h>
#include <string.h>

#include <lh/core/real.h>
#include <lh/core/xpt.h>
#include <lh/core/xpt/header.h>
#include <lh/core/xpt/namestr.h>
#include <lh/core/xpt/text.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/near.h>
#include <lh/test/string.h>

/* ── a synthetic file ────────────────────────────────────────────────────── */

static const char k_marker[] = "HEADER RECORD*******";
static const char k_library_header[] = "LIBRARY HEADER RECORD!!!!!!!";
static const char k_namestr_header[] = "NAMESTR HEADER RECORD!!!!!!!";
static const char k_obs_header[] = "OBS     HEADER RECORD!!!!!!!";

/* A cell that is an IBM number, and one whose every byte is printable as well:
   exponent 65 and a mantissa of spaces. */
static const lh_byte_t k_number_cell[] = {0x41, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const lh_byte_t k_printable_cell[] = {0x41, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20};

struct variable_spec
{
    const char *name;
    lh_usize_t length;
};

typedef struct variable_spec variable_spec_t;

lh_void
append_header(lh_test_block_t *bytes, const char *name)
{
    lh_test_block_t record = lh_test_block_from_byte(' ', LH_XPT_HEADER_RECORD_SIZE);

    memcpy(record.data, k_marker, strlen(k_marker));
    memcpy(&record.data[LH_XPT_HEADER_NAME_OFFSET], name, strlen(name));
    lh_test_block_append(bytes, record.data, record.size);
}

lh_void
append_namestr(lh_test_block_t *bytes, const struct variable_spec *variable)
{
    lh_test_block_t record = lh_test_block_from_byte(' ', LH_XPT_NAMESTR_RECORD_SIZE);

    record.data[LH_XPT_NAMESTR_LENGTH_OFFSET] = (lh_byte_t)((variable->length >> 8) & 0xFFU);
    record.data[LH_XPT_NAMESTR_LENGTH_OFFSET + 1U] = (lh_byte_t)(variable->length & 0xFFU);
    memcpy(&record.data[LH_XPT_NAMESTR_NAME_OFFSET], variable->name, strlen(variable->name));
    lh_test_block_append(bytes, record.data, record.size);
}

lh_usize_t
aligned_filler(lh_usize_t count)
{
    /* Two 80-byte headers, then the records: a well-formed file puts the OBS
       header at the next 80-byte boundary after them. */
    const lh_usize_t records_end =
        2U * LH_XPT_HEADER_RECORD_SIZE + count * LH_XPT_NAMESTR_RECORD_SIZE;
    const lh_usize_t aligned =
        ((records_end + LH_XPT_HEADER_RECORD_SIZE - 1U) / LH_XPT_HEADER_RECORD_SIZE) *
        LH_XPT_HEADER_RECORD_SIZE;

    return aligned - records_end;
}

/* @p nvars_field is exactly four bytes: it replaces the field, never grows the
   record. @p filler is what sits between the records and the OBS header; the rows
   of the data come after it. */
lh_test_block_t
build_head(const struct variable_spec *variables, lh_usize_t count, const char *nvars_field,
           lh_usize_t filler)
{
    lh_test_block_t bytes = {0};
    append_header(&bytes, k_library_header);

    const lh_usize_t namestr_header = bytes.size;
    append_header(&bytes, k_namestr_header);
    memcpy(&bytes.data[namestr_header + LH_XPT_HEADER_NVARS_OFFSET], nvars_field,
           LH_XPT_HEADER_NVARS_SIZE);

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        append_namestr(&bytes, &variables[i]);
    }
    for (lh_usize_t i = 0U; i < filler; ++i)
    {
        lh_test_block_append_byte(&bytes, ' ');
    }

    append_header(&bytes, k_obs_header);
    return bytes;
}

/* The head of a well-formed file with one variable. */
lh_test_block_t
build_column_head(const char *name, lh_usize_t length)
{
    const struct variable_spec variable = {name, length};

    return build_head(&variable, 1U, "   1", aligned_filler(1U));
}

enum
{
    survey_row_size = 10
};

static const lh_byte_t k_survey_rows[][survey_row_size] = {
    {'M', ' ', 0x41, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20},
    {'F', ' ', 0x41, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {' ', ' ', 0x2E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
};

/* A text column (SEX, two bytes) and a numeric one (AGE, eight bytes). The
   first AGE cell is an IBM number whose every byte is printable, so a reader that
   judged a column by its first row would take the whole column for text. */
lh_test_block_t
survey_file_with(const char *nvars_field, lh_usize_t filler)
{
    const struct variable_spec variables[] = {{"SEX", 2U}, {"AGE", 8U}};
    lh_test_block_t bytes = build_head(variables, 2U, nvars_field, filler);

    lh_test_block_append(&bytes, k_survey_rows, sizeof(k_survey_rows));
    return bytes;
}

lh_test_block_t
survey_file(lh_void)
{
    return survey_file_with("   2", aligned_filler(2U));
}

/* One eight-byte column of @p rows rows: the cell of row @p odd_row is an IBM
   number, every other cell is printable from end to end. */
lh_test_block_t
column_file(lh_usize_t rows, lh_usize_t odd_row)
{
    lh_test_block_t bytes = build_column_head("VALUE", 8U);

    for (lh_usize_t index = 0U; index < rows; index = index + 1U)
    {
        lh_test_block_append(&bytes, index == odd_row ? k_number_cell : k_printable_cell, 8U);
    }
    return bytes;
}

/* A numeric column only four bytes long: shorter than an XPORT numeric cell. */
lh_test_block_t
short_cell_file(lh_void)
{
    lh_test_block_t bytes = build_column_head("SHORT", 4U);

    lh_test_block_append(&bytes, k_number_cell, 4U);
    return bytes;
}

/* A text column whose cell holds a NUL before its padding. */
lh_test_block_t
nul_text_file(lh_void)
{
    lh_test_block_t bytes = build_column_head("LABEL", 6U);

    lh_test_block_append(&bytes, "A\0B   ", 6U);
    return bytes;
}

/* A column whose name is nothing but the padding the file writes. */
lh_test_block_t
nameless_file(lh_void)
{
    lh_test_block_t bytes = build_column_head("", 8U);

    lh_test_block_append(&bytes, k_printable_cell, sizeof(k_printable_cell));
    return bytes;
}

/* ── allocators ──────────────────────────────────────────────────────────── */

struct counting
{
    int allocs;
    int frees;
    lh_memory_allocator_t allocator;
};

typedef struct counting counting_t;

lh_ptr
counting_alloc(lh_self_ptr self, lh_usize_t size)
{
    struct counting *counting_t = self;

    ++counting_t->allocs;
    return malloc(size);
}

lh_void
counting_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    struct counting *counting_t = self;

    ++counting_t->frees;
    free(ptr);
}

lh_void
counting_init(struct counting *self)
{
    self->allocs = 0;
    self->frees = 0;
    lh_memory_allocator_init(&self->allocator, counting_alloc, counting_dealloc);
    lh_memory_allocator_set_context(&self->allocator, self);
}

lh_ptr
refuse_alloc(lh_self_ptr self, lh_usize_t size)
{
    (lh_void) self;
    (lh_void) size;
    return lh_null;
}

lh_void
refuse_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    (lh_void) self;
    (lh_void) ptr;
}

/* ── a reader whose bytes and allocator outlive it ───────────────────────── */

struct reader
{
    struct counting allocator;
    lh_test_block_t bytes;
    lh_xpt_t xpt;
};

typedef struct reader reader_t;

lh_void
reader_init(struct reader *self, lh_test_block_t bytes)
{
    counting_init(&self->allocator);
    self->bytes = bytes;
    lh_xpt_clear(&self->xpt);
}

lh_void
reader_deinit(struct reader *self)
{
    lh_xpt_deinit(&self->xpt);
}

lh_bool_t
reader_open(struct reader *self)
{
    return lh_xpt_try_init(&self->xpt, &self->allocator.allocator,
                           lh_test_block_get_view(&self->bytes));
}

/* ── accessors ───────────────────────────────────────────────────────────── */

lh_void
xpt_accessors_start_empty_and_store_what_they_are_given(lh_test_t *test)
{
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);

    lh_test_check_eq(test, lh_xpt_get_variables(&xpt), lh_null);
    lh_test_check_eq(test, lh_xpt_get_variable_count(&xpt), 0U);
    lh_test_check_eq(test, lh_xpt_get_row_size(&xpt), 0U);
    lh_test_check_eq(test, lh_xpt_get_observation_count(&xpt), 0U);
    lh_test_check_eq(test, lh_xpt_get_namestr_offset(&xpt), 0U);
    lh_test_check_eq(test, lh_xpt_get_data_offset(&xpt), 0U);
    lh_test_check_eq(test, lh_memory_view_get_size(lh_xpt_get_view(&xpt)), 0U);

    const lh_test_block_t bytes = lh_test_block_from_byte('x', 16U);
    lh_xpt_variable_t block[2];
    struct counting allocator;
    counting_init(&allocator);

    lh_xpt_set_view(&xpt, lh_test_block_get_view(&bytes));
    lh_xpt_set_variables(&xpt, block);
    lh_xpt_set_allocator(&xpt, &allocator.allocator);
    lh_xpt_set_variable_count(&xpt, 2U);
    lh_xpt_set_row_size(&xpt, 10U);
    lh_xpt_set_observation_count(&xpt, 7U);
    lh_xpt_set_namestr_offset(&xpt, 160U);
    lh_xpt_set_data_offset(&xpt, 560U);

    lh_test_check_eq(test, lh_memory_view_get_size(lh_xpt_get_view(&xpt)), 16U);
    lh_test_check_eq(test, lh_xpt_get_variables(&xpt), block);
    lh_test_check_eq(test, lh_xpt_get_variables_mut(&xpt), block);
    lh_test_check_ne(test, lh_xpt_get_allocator(&xpt), &allocator.allocator);
    lh_test_check_eq(test, lh_xpt_get_allocator_mut(&xpt), lh_xpt_get_allocator(&xpt));
    lh_test_check_eq(test, lh_xpt_get_variable_count(&xpt), 2U);
    lh_test_check_eq(test, lh_xpt_get_row_size(&xpt), 10U);
    lh_test_check_eq(test, lh_xpt_get_observation_count(&xpt), 7U);
    lh_test_check_eq(test, lh_xpt_get_namestr_offset(&xpt), 160U);
    lh_test_check_eq(test, lh_xpt_get_data_offset(&xpt), 560U);

    /* The block is borrowed: nothing here releases it. */
    lh_xpt_set_variables(&xpt, lh_null);
}

/* ── reading a dataset ───────────────────────────────────────────────────── */

lh_void
xpt_try_init_reads_the_layout_the_variables_and_their_kinds(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, survey_file());
    lh_test_require(test, reader_open(&file));

    lh_test_check_eq(test, lh_xpt_get_variable_count(&file.xpt), 2U);
    lh_test_check_eq(test, lh_xpt_get_namestr_offset(&file.xpt), 160U);
    lh_test_check_eq(test, lh_xpt_get_data_offset(&file.xpt), 560U);
    lh_test_check_eq(test, lh_xpt_get_row_size(&file.xpt), 10U);
    lh_test_check_eq(test, lh_xpt_get_observation_count(&file.xpt), 3U);

    const lh_xpt_variable_t *sex = lh_xpt_get_variable(&file.xpt, 0U);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xpt_variable_get_name(sex)), "SEX");
    lh_test_check_eq(test, lh_xpt_variable_get_length(sex), 2U);
    lh_test_check_eq(test, lh_xpt_variable_get_offset(sex), 0U);
    lh_test_check_eq(test, lh_xpt_variable_get_kind(sex), lh_xpt_variable_kind_character);

    const lh_xpt_variable_t *age = lh_xpt_get_variable(&file.xpt, 1U);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xpt_variable_get_name(age)), "AGE");
    lh_test_check_eq(test, lh_xpt_variable_get_length(age), 8U);
    lh_test_check_eq(test, lh_xpt_variable_get_offset(age), 2U);
    lh_test_check_eq(test, lh_xpt_variable_get_kind(age), lh_xpt_variable_kind_numeric);
    reader_deinit(&file);
}

lh_void
xpt_try_get_variable_hands_out_a_descriptor_or_nothing(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, survey_file());
    lh_test_require(test, reader_open(&file));

    lh_test_check_ne(test, lh_xpt_try_get_variable(&file.xpt, 0U), lh_null);
    lh_test_check_ne(test, lh_xpt_try_get_variable_mut(&file.xpt, 1U), lh_null);
    lh_test_check_eq(test, lh_xpt_try_get_variable(&file.xpt, 2U), lh_null);
    lh_test_check_eq(test, lh_xpt_try_get_variable_mut(&file.xpt, 2U), lh_null);
    reader_deinit(&file);
}

lh_void
xpt_find_variable_returns_the_position_or_lh_xpt_invalid(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, survey_file());
    lh_test_require(test, reader_open(&file));

    lh_test_check_eq(test, lh_xpt_find_variable(&file.xpt, lh_str_view_lit("SEX")), 0U);
    lh_test_check_eq(test, lh_xpt_find_variable(&file.xpt, lh_str_view_lit("AGE")), 1U);
    lh_test_check_eq(test, lh_xpt_find_variable(&file.xpt, lh_str_view_lit("age")), LH_XPT_INVALID);
    lh_test_check_eq(test, lh_xpt_find_variable(&file.xpt, lh_str_view_lit("NOPE")),
                     LH_XPT_INVALID);
    reader_deinit(&file);
}

lh_void
xpt_find_variable_refuses_an_empty_name_against_nameless_variables(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, nameless_file());
    lh_test_require(test, reader_open(&file));
    lh_test_check_string_eq(
        test,
        lh_test_string_from_view(lh_xpt_variable_get_name(lh_xpt_get_variable(&file.xpt, 0U))), "");

    lh_test_check_eq(test, lh_xpt_find_variable(&file.xpt, lh_str_view_empty()), LH_XPT_INVALID);
    lh_test_check_eq(test, lh_xpt_find_variable(&file.xpt, lh_str_view_lit("")), LH_XPT_INVALID);
    lh_test_check_eq(test, lh_xpt_find_variable(&file.xpt, lh_str_view_lit("AGE")), LH_XPT_INVALID);
    reader_deinit(&file);
}

/* ── observations and cells ──────────────────────────────────────────────── */

lh_void
xpt_try_get_observation_hands_out_whole_rows(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, survey_file());
    lh_test_require(test, reader_open(&file));

    lh_memory_view_t row;
    lh_test_require(test, lh_xpt_try_get_observation(&file.xpt, 0U, &row));
    lh_test_check_eq(test, lh_memory_view_get_size(&row), 10U);
    lh_test_check_bytes_eq(test, lh_memory_view_get_begin(&row), k_survey_rows[0], survey_row_size);

    lh_test_require(test, lh_xpt_try_get_observation(&file.xpt, 2U, &row));
    lh_test_check_bytes_eq(test, lh_memory_view_get_begin(&row), k_survey_rows[2], survey_row_size);

    lh_test_check(test, !lh_xpt_try_get_observation(&file.xpt, 3U, &row));
    reader_deinit(&file);
}

lh_void
xpt_try_get_cell_hands_out_one_cell_and_refuses_what_is_not_there(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, survey_file());
    lh_test_require(test, reader_open(&file));

    lh_memory_view_t cell;
    lh_test_require(test, lh_xpt_try_get_cell(&file.xpt, 0U, 0U, &cell));
    lh_test_check_string_eq(test, lh_test_string_from_view(cell), "M ");

    lh_test_require(test, lh_xpt_try_get_cell(&file.xpt, 1U, 1U, &cell));
    lh_test_check_eq(test, lh_memory_view_get_size(&cell), 8U);
    lh_test_check_bytes_eq(test, lh_memory_view_get_begin(&cell), k_number_cell,
                           sizeof(k_number_cell));

    lh_test_check(test, !lh_xpt_try_get_cell(&file.xpt, 0U, 2U, &cell));
    lh_test_check(test, !lh_xpt_try_get_cell(&file.xpt, 3U, 0U, &cell));
    reader_deinit(&file);
}

lh_void
xpt_try_get_cell_hands_out_a_cell_shorter_than_a_numeric_one(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, short_cell_file());
    lh_test_require(test, reader_open(&file));
    lh_test_require_eq(test, lh_xpt_variable_get_kind(lh_xpt_get_variable(&file.xpt, 0U)),
                       lh_xpt_variable_kind_numeric);

    lh_memory_view_t cell;
    lh_test_require(test, lh_xpt_try_get_cell(&file.xpt, 0U, 0U, &cell));
    lh_test_check_eq(test, lh_memory_view_get_size(&cell), 4U);
    reader_deinit(&file);
}

#if LH_REAL_ENABLED
lh_void
xpt_try_get_number_decodes_an_ibm_cell_and_reports_a_missing_one(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, survey_file());
    lh_test_require(test, reader_open(&file));

    lh_real_t value = 0.0f;
    lh_bool_t missing = lh_bool_false;

    /* Exponent 65, mantissa 0x100000: 1.0. */
    lh_test_require(test, lh_xpt_try_get_number(&file.xpt, 1U, 1U, &value, &missing));
    lh_test_check(test, !missing);
    lh_test_check_real_eq(test, value, (lh_real_t)1.0f);

    /* A dot in the first byte: the cell holds no value at all. */
    lh_test_require(test, lh_xpt_try_get_number(&file.xpt, 2U, 1U, &value, &missing));
    lh_test_check(test, missing);
    lh_test_check_real_eq(test, value, (lh_real_t)0.0f);

    /* Exponent 65, mantissa 0x202020: 2 + 2^-7 + 2^-15. Every byte of it is
       printable, which is why a column is judged by all of its first rows. */
    lh_test_require(test, lh_xpt_try_get_number(&file.xpt, 0U, 1U, &value, &missing));
    lh_test_check(test, !missing);
    lh_test_check_real_eq(test, value, (lh_real_t)(2.0f + 1.0f / 128.0f + 1.0f / 32768.0f));
    reader_deinit(&file);
}

lh_void
xpt_try_get_number_refuses_a_text_column_and_an_unknown_observation(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, survey_file());
    lh_test_require(test, reader_open(&file));

    lh_real_t value = 1.0f;
    lh_bool_t missing = lh_bool_false;

    lh_test_check(test, !lh_xpt_try_get_number(&file.xpt, 0U, 0U, &value, &missing));
    lh_test_check(test, !lh_xpt_try_get_number(&file.xpt, 3U, 1U, &value, &missing));
    lh_test_check_real_eq(test, value, (lh_real_t)1.0f);
    lh_test_check(test, !missing);
    reader_deinit(&file);
}

lh_void
xpt_try_get_number_refuses_a_cell_shorter_than_a_numeric_one(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, short_cell_file());
    lh_test_require(test, reader_open(&file));

    lh_real_t value = 1.0f;
    lh_bool_t missing = lh_bool_false;

    lh_test_check(test, !lh_xpt_try_get_number(&file.xpt, 0U, 0U, &value, &missing));
    lh_test_check_real_eq(test, value, (lh_real_t)1.0f);
    reader_deinit(&file);
}
#endif /* LH_REAL_ENABLED */

lh_void
xpt_try_get_text_cuts_at_the_first_nul_and_trims_the_padding(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, survey_file());
    lh_test_require(test, reader_open(&file));

    lh_str_view_t text;
    lh_test_require(test, lh_xpt_try_get_text(&file.xpt, 0U, 0U, &text));
    lh_test_check_string_eq(test, lh_test_string_from_view(text), "M");
    lh_test_require(test, lh_xpt_try_get_text(&file.xpt, 1U, 0U, &text));
    lh_test_check_string_eq(test, lh_test_string_from_view(text), "F");
    lh_test_require(test, lh_xpt_try_get_text(&file.xpt, 2U, 0U, &text));
    lh_test_check_string_eq(test, lh_test_string_from_view(text), "");

    lh_test_check(test, !lh_xpt_try_get_text(&file.xpt, 0U, 2U, &text));
    lh_test_check(test, !lh_xpt_try_get_text(&file.xpt, 3U, 0U, &text));
    reader_deinit(&file);
}

lh_void
xpt_try_get_text_cuts_a_cell_at_its_first_nul(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, nul_text_file());
    lh_test_require(test, reader_open(&file));

    lh_str_view_t text;
    lh_test_require(test, lh_xpt_try_get_text(&file.xpt, 0U, 0U, &text));
    lh_test_check_string_eq(test, lh_test_string_from_view(text), "A");
    reader_deinit(&file);
}

/* ── what a column holds ─────────────────────────────────────────────────── */

lh_void
xpt_scan_variable_kind_is_not_fooled_by_a_numeric_row_that_looks_like_text(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, survey_file());
    lh_test_require(test, reader_open(&file));

    lh_memory_view_t cell;
    lh_test_require(test, lh_xpt_try_get_cell(&file.xpt, 0U, 1U, &cell));
    lh_test_check(test, lh_xpt_text_is_printable(&cell));
    lh_test_require(test, lh_xpt_try_get_cell(&file.xpt, 1U, 1U, &cell));
    lh_test_check(test, !lh_xpt_text_is_printable(&cell));

    lh_test_check_eq(test, lh_xpt_scan_variable_kind(&file.xpt, 0U),
                     lh_xpt_variable_kind_character);
    lh_test_check_eq(test, lh_xpt_scan_variable_kind(&file.xpt, 1U), lh_xpt_variable_kind_numeric);
    reader_deinit(&file);
}

lh_void
xpt_scan_variable_kind_is_text_only_when_all_of_the_first_fifty_rows_are_printable(lh_test_t *test)
{
    /* The one numeric cell is the 51st row: outside the window. */
    struct reader outside;
    reader_init(&outside, column_file(LH_XPT_KIND_SCAN_COUNT + 1U, LH_XPT_KIND_SCAN_COUNT));
    lh_test_require(test, reader_open(&outside));
    lh_test_check_eq(test, lh_xpt_get_observation_count(&outside.xpt), LH_XPT_KIND_SCAN_COUNT + 1U);
    lh_test_check_eq(test, lh_xpt_scan_variable_kind(&outside.xpt, 0U),
                     lh_xpt_variable_kind_character);
    lh_test_check_eq(test, lh_xpt_variable_get_kind(lh_xpt_get_variable(&outside.xpt, 0U)),
                     lh_xpt_variable_kind_character);

    /* The one numeric cell is the 50th row: the last one inside it. */
    struct reader inside;
    reader_init(&inside, column_file(LH_XPT_KIND_SCAN_COUNT + 1U, LH_XPT_KIND_SCAN_COUNT - 1U));
    lh_test_require(test, reader_open(&inside));
    lh_test_check_eq(test, lh_xpt_scan_variable_kind(&inside.xpt, 0U),
                     lh_xpt_variable_kind_numeric);
    lh_test_check_eq(test, lh_xpt_variable_get_kind(lh_xpt_get_variable(&inside.xpt, 0U)),
                     lh_xpt_variable_kind_numeric);
    reader_deinit(&inside);
    reader_deinit(&outside);
}

/* ── the layout a file may get wrong ─────────────────────────────────────── */

lh_void
xpt_try_read_layout_recovers_the_count_from_the_distance_between_the_headers(lh_test_t *test)
{
    /* The count field says one variable, the file holds two, and the OBS header
       follows the records with no filler: nothing lines up, but the distance
       between the headers is exactly two records. */
    struct reader file;
    reader_init(&file, survey_file_with("   1", 0U));
    lh_test_require(test, reader_open(&file));

    lh_test_check_eq(test, lh_xpt_get_variable_count(&file.xpt), 2U);
    lh_test_check_eq(test, lh_xpt_get_namestr_offset(&file.xpt), 160U);
    lh_test_check_eq(test, lh_xpt_get_data_offset(&file.xpt), 520U);
    lh_test_check_eq(test, lh_xpt_get_row_size(&file.xpt), 10U);
    lh_test_check_eq(test, lh_xpt_get_observation_count(&file.xpt), 3U);
    lh_test_check_string_eq(
        test,
        lh_test_string_from_view(lh_xpt_variable_get_name(lh_xpt_get_variable(&file.xpt, 1U))),
        "AGE");
    reader_deinit(&file);
}

lh_void
xpt_try_read_layout_refuses_a_distance_that_is_not_whole_records(lh_test_t *test)
{
    /* The count field says one variable and the OBS header sits 80 bytes past
       the two records: the distance is 320, no whole number of them. */
    const lh_test_block_t bytes = survey_file_with("   1", 40U);
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);

    lh_test_check(test, !lh_xpt_try_read_layout(&xpt, lh_test_block_get_view(&bytes)));
}

/* ── refusals ────────────────────────────────────────────────────────────── */

lh_void
xpt_try_read_layout_refuses_a_view_that_is_not_one(lh_test_t *test)
{
    struct counting allocator;
    counting_init(&allocator);
    lh_xpt_t xpt;
    const lh_test_block_t bytes = survey_file();

    /* Nothing to point at: the header search would assert on the null begin. */
    lh_memory_view_t uninitialized;
    lh_memory_view_init_empty(&uninitialized);
    lh_xpt_clear(&xpt);
    lh_test_check(test, !lh_xpt_try_read_layout(&xpt, uninitialized));
    lh_test_check(test, !lh_xpt_try_init(&xpt, &allocator.allocator, uninitialized));

    /* No bytes, but a real address: still no header to find. */
    const char nothing[] = "";
    lh_memory_view_t empty;
    lh_memory_view_init(&empty, nothing, 0U);
    lh_xpt_clear(&xpt);
    lh_test_check(test, !lh_xpt_try_read_layout(&xpt, empty));
    lh_test_check(test, !lh_xpt_try_init(&xpt, &allocator.allocator, empty));

    /* A real file still reads. */
    lh_xpt_clear(&xpt);
    lh_test_check(test, lh_xpt_try_read_layout(&xpt, lh_test_block_get_view(&bytes)));

    lh_test_check_eq(test, allocator.allocs, 0);
}

lh_void
xpt_try_init_refuses_bytes_that_are_not_a_dataset(lh_test_t *test)
{
    struct counting allocator;
    counting_init(&allocator);
    lh_xpt_t xpt;

    const lh_test_block_t garbage = lh_test_block_from_byte('A', 500U);
    lh_xpt_clear(&xpt);
    lh_test_check(test,
                  !lh_xpt_try_init(&xpt, &allocator.allocator, lh_test_block_get_view(&garbage)));
    lh_test_check_eq(test, lh_xpt_get_variables(&xpt), lh_null);

    /* A NAMESTR header with no OBS header behind it. */
    lh_test_block_t alone = {0};
    append_header(&alone, k_namestr_header);
    lh_xpt_clear(&xpt);
    lh_test_check(test,
                  !lh_xpt_try_init(&xpt, &allocator.allocator, lh_test_block_get_view(&alone)));

    /* The OBS header in front of the NAMESTR header. */
    lh_test_block_t reversed = {0};
    append_header(&reversed, k_obs_header);
    append_header(&reversed, k_namestr_header);
    lh_xpt_clear(&xpt);
    lh_test_check(test,
                  !lh_xpt_try_init(&xpt, &allocator.allocator, lh_test_block_get_view(&reversed)));

    lh_test_check_eq(test, allocator.allocs, 0);
    lh_test_check_eq(test, allocator.frees, 0);
}

lh_void
xpt_try_init_refuses_when_the_allocator_refuses(lh_test_t *test)
{
    lh_memory_allocator_t refusing;
    lh_memory_allocator_init(&refusing, &refuse_alloc, &refuse_dealloc);

    const lh_test_block_t bytes = survey_file();
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);

    lh_test_check(test, !lh_xpt_try_init(&xpt, &refusing, lh_test_block_get_view(&bytes)));
    lh_test_check_eq(test, lh_xpt_get_variables(&xpt), lh_null);
    lh_test_check_eq(test, lh_xpt_get_variable_count(&xpt), 0U);
}

/* ── lifetime ────────────────────────────────────────────────────────────── */

lh_void
xpt_try_init_releases_what_a_previous_init_left_behind(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, survey_file());
    lh_test_require(test, reader_open(&file));
    lh_test_require_eq(test, file.allocator.allocs, 1);
    lh_test_require_eq(test, file.allocator.frees, 0);

    lh_test_require(test, reader_open(&file));
    lh_test_check_eq(test, file.allocator.allocs, 2);
    lh_test_check_eq(test, file.allocator.frees, 1);
    reader_deinit(&file);
}

lh_void
xpt_reading_steps_can_be_run_one_by_one(lh_test_t *test)
{
    struct counting allocator;
    counting_init(&allocator);
    const lh_test_block_t bytes = survey_file();
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);
    lh_xpt_set_allocator(&xpt, &allocator.allocator);

    lh_test_require(test, lh_xpt_try_read_layout(&xpt, lh_test_block_get_view(&bytes)));
    lh_test_check_eq(test, lh_xpt_get_variable_count(&xpt), 2U);
    lh_test_check_eq(test, lh_xpt_get_variables(&xpt), lh_null);

    lh_test_require(test, lh_xpt_try_alloc_variables(&xpt));
    lh_test_check_ne(test, lh_xpt_get_variables(&xpt), lh_null);
    lh_test_check_eq(test, lh_xpt_get_row_size(&xpt), 0U);
    lh_test_check_eq(test, lh_xpt_get_observation_count(&xpt), 0U);

    lh_test_require(test, lh_xpt_try_read_variables(&xpt));
    lh_test_check_eq(test, lh_xpt_get_row_size(&xpt), 10U);
    lh_test_check_eq(test, lh_xpt_get_observation_count(&xpt), 3U);
    /* Nothing has looked at the data yet, so no column has been judged. */
    lh_test_check_eq(test, lh_xpt_variable_get_kind(lh_xpt_get_variable(&xpt, 0U)),
                     lh_xpt_variable_kind_numeric);

    lh_xpt_read_kinds(&xpt);
    lh_test_check_eq(test, lh_xpt_variable_get_kind(lh_xpt_get_variable(&xpt, 0U)),
                     lh_xpt_variable_kind_character);
    lh_test_check_eq(test, lh_xpt_variable_get_kind(lh_xpt_get_variable(&xpt, 1U)),
                     lh_xpt_variable_kind_numeric);

    lh_test_check_eq(test, allocator.allocs, 1);
    lh_xpt_deinit(&xpt);
    lh_test_check_eq(test, allocator.frees, 1);
    lh_test_check_eq(test, lh_xpt_get_variables(&xpt), lh_null);
}

lh_void
xpt_deinit_releases_the_variable_block_exactly_once(lh_test_t *test)
{
    struct counting allocator;
    counting_init(&allocator);
    const lh_test_block_t bytes = survey_file();
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);
    lh_test_require(test,
                    lh_xpt_try_init(&xpt, &allocator.allocator, lh_test_block_get_view(&bytes)));
    lh_test_require_eq(test, allocator.allocs, 1);

    lh_xpt_deinit(&xpt);
    lh_test_check_eq(test, allocator.frees, 1);
    lh_test_check_eq(test, lh_xpt_get_variables(&xpt), lh_null);

    /* A cleared dataset owns nothing: releasing it again calls no callback. */
    lh_xpt_deinit(&xpt);
    lh_test_check_eq(test, allocator.frees, 1);
}

/* ── checked forms ───────────────────────────────────────────────────────── */

lh_void
xpt_checked_forms_die_on_what_the_try_forms_refuse(lh_test_t *test)
{
    struct reader file;
    reader_init(&file, survey_file());
    lh_test_require(test, reader_open(&file));

    lh_memory_view_t row;
    lh_str_view_t text;

    lh_test_check_death(test, lh_xpt_get_variable(&file.xpt, 2U));
    lh_test_check_death(test, lh_xpt_get_variable_mut(&file.xpt, 2U));
    lh_test_check_death(test, lh_xpt_get_observation(&file.xpt, 3U, &row));
    lh_test_check_death(test, lh_xpt_get_cell(&file.xpt, 0U, 2U, &row));
    lh_test_check_death(test, lh_xpt_get_cell(&file.xpt, 3U, 0U, &row));
    lh_test_check_death(test, lh_xpt_get_text(&file.xpt, 0U, 2U, &text));
    lh_test_check_death(test, lh_xpt_scan_variable_kind(&file.xpt, 2U));

#if LH_REAL_ENABLED
    lh_real_t value = 0.0f;
    lh_bool_t missing = lh_bool_false;

    lh_test_check_death(test, lh_xpt_get_number(&file.xpt, 0U, 0U, &value, &missing));
    lh_test_check_death(test, lh_xpt_get_number(&file.xpt, 3U, 1U, &value, &missing));
#endif /* LH_REAL_ENABLED */
    reader_deinit(&file);
}

lh_void
xpt_init_dies_on_bytes_that_are_not_a_dataset(lh_test_t *test)
{
    struct counting allocator;
    counting_init(&allocator);
    const lh_test_block_t garbage = lh_test_block_from_byte('A', 500U);
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);

    lh_test_check_death(test,
                        lh_xpt_init(&xpt, &allocator.allocator, lh_test_block_get_view(&garbage)));
}

lh_void
xpt_refuses_null_pointers(lh_test_t *test)
{
    lh_xpt_t xpt;
    lh_xpt_clear(&xpt);
    struct counting allocator;
    counting_init(&allocator);
    lh_memory_view_t row;
    lh_str_view_t text;

    lh_test_check_death_of_assert(test, lh_xpt_clear(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_deinit(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_get_view(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_get_variables(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_get_allocator(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_get_variable_count(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_get_row_size(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_get_observation_count(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_get_namestr_offset(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_get_data_offset(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_set_allocator(&xpt, lh_null));
    lh_test_check_death_of_assert(
        test, lh_xpt_try_init(lh_null, &allocator.allocator, lh_str_view_empty()));
    lh_test_check_death_of_assert(test, lh_xpt_try_get_variable(lh_null, 0U));
    lh_test_check_death_of_assert(test, lh_xpt_find_variable(lh_null, lh_str_view_lit("AGE")));
    lh_test_check_death_of_assert(test, lh_xpt_try_get_observation(lh_null, 0U, &row));
    lh_test_check_death_of_assert(test, lh_xpt_try_get_cell(lh_null, 0U, 0U, &row));
    lh_test_check_death_of_assert(test, lh_xpt_try_get_text(lh_null, 0U, 0U, &text));

#if LH_REAL_ENABLED
    lh_real_t value = 0.0f;
    lh_bool_t missing = lh_bool_false;

    lh_test_check_death_of_assert(test, lh_xpt_try_get_number(lh_null, 0U, 0U, &value, &missing));
#endif /* LH_REAL_ENABLED */
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xpt_accessors, start_empty_and_store_what_they_are_given),
    lh_test_entry_of(xpt_try_init, reads_the_layout_the_variables_and_their_kinds),
    lh_test_entry_of(xpt_try_get_variable, hands_out_a_descriptor_or_nothing),
    lh_test_entry_of(xpt_find_variable, returns_the_position_or_lh_xpt_invalid),
    lh_test_entry_of(xpt_find_variable, refuses_an_empty_name_against_nameless_variables),
    lh_test_entry_of(xpt_try_get_observation, hands_out_whole_rows),
    lh_test_entry_of(xpt_try_get_cell, hands_out_one_cell_and_refuses_what_is_not_there),
    lh_test_entry_of(xpt_try_get_cell, hands_out_a_cell_shorter_than_a_numeric_one),
#if LH_REAL_ENABLED
    lh_test_entry_of(xpt_try_get_number, decodes_an_ibm_cell_and_reports_a_missing_one),
    lh_test_entry_of(xpt_try_get_number, refuses_a_text_column_and_an_unknown_observation),
    lh_test_entry_of(xpt_try_get_number, refuses_a_cell_shorter_than_a_numeric_one),
#endif /* LH_REAL_ENABLED */
    lh_test_entry_of(xpt_try_get_text, cuts_at_the_first_nul_and_trims_the_padding),
    lh_test_entry_of(xpt_try_get_text, cuts_a_cell_at_its_first_nul),
    lh_test_entry_of(xpt_scan_variable_kind, is_not_fooled_by_a_numeric_row_that_looks_like_text),
    lh_test_entry_of(xpt_scan_variable_kind,
                     is_text_only_when_all_of_the_first_fifty_rows_are_printable),
    lh_test_entry_of(xpt_try_read_layout, recovers_the_count_from_the_distance_between_the_headers),
    lh_test_entry_of(xpt_try_read_layout, refuses_a_distance_that_is_not_whole_records),
    lh_test_entry_of(xpt_try_read_layout, refuses_a_view_that_is_not_one),
    lh_test_entry_of(xpt_try_init, refuses_bytes_that_are_not_a_dataset),
    lh_test_entry_of(xpt_try_init, refuses_when_the_allocator_refuses),
    lh_test_entry_of(xpt_try_init, releases_what_a_previous_init_left_behind),
    lh_test_entry_of(xpt_reading_steps, can_be_run_one_by_one),
    lh_test_entry_of(xpt_deinit, releases_the_variable_block_exactly_once),
    lh_test_entry_of(xpt_checked_forms, die_on_what_the_try_forms_refuse),
    lh_test_entry_of(xpt_init, dies_on_bytes_that_are_not_a_dataset),
    lh_test_entry_of(xpt, refuses_null_pointers),
};

const lh_test_list_t lh_core_xpt_tests = lh_test_list_initializer(entries);
