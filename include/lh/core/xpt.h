/**
 * @file xpt.h
 * @brief A SAS XPORT v5 dataset read out of memory (::lh_xpt_t).
 *
 * XPORT v5 is the format the public-health surveys publish their `.xpt` files
 * in. A dataset is a run of 80-byte header records, one 140-byte NAMESTR
 * record per variable, and then the observations: fixed-width rows, one cell
 * per variable, no separators and no index. A number in a cell is an IBM
 * System/360 float (::lh_xpt_ibm_get_value), not IEEE 754, and a cell whose
 * first byte is `.` holds no value.
 *
 * The format does not say whether a variable is text or a number, so the
 * reader decides from the data: a variable whose cells are printable ASCII in
 * the first ::LH_XPT_KIND_SCAN_COUNT observations is text, anything else is a
 * number. One observation is not enough — the first byte of a number lands in
 * the printable range by chance, which once turned a whole column of white
 * blood cell counts into zeros.
 *
 * Everything is parsed out of a ::lh_memory_view_t the caller owns: the reader
 * never opens a file, never copies the data and keeps no pointer into it
 * beyond the views it hands out. The one thing it allocates is the list of
 * variables, through the allocator the caller names at
 * ::lh_xpt_try_init; that list is released by ::lh_xpt_deinit, and the
 * allocator's context must outlive the reader.
 *
 * Reading is split into the steps the format has: ::lh_xpt_try_read_layout
 * finds the headers and the variable count, ::lh_xpt_try_alloc_variables
 * makes room for the descriptors, ::lh_xpt_try_read_variables reads them and
 * measures a row, and ::lh_xpt_read_kinds decides what each column holds.
 * ::lh_xpt_try_init is those four in order; a caller that wants to stop
 * half-way can call them itself.
 *
 * A number is handed out as ::lh_real_t, so ::lh_xpt_try_get_number and
 * ::lh_xpt_get_number exist only when ::LH_REAL_ENABLED is set. Without a real
 * type the brick stays whole: the layout, the variables, their kinds,
 * ::lh_xpt_try_get_cell, ::lh_xpt_try_get_text and ::lh_xpt_find_variable are
 * all there, and a caller decodes a number itself out of
 * ::lh_xpt_ibm_get_mantissa and ::lh_xpt_ibm_get_shift.
 *
 * Example usage:
 * @code{.c}
 * lh_xpt_t xpt;
 * lh_xpt_clear(&xpt);
 * if (lh_xpt_try_init(&xpt, allocator, view)) {
 *     const lh_usize_t age = lh_xpt_find_variable(&xpt, lh_str_view_lit("RIDAGEYR"));
 *     lh_real_t value = 0.0f;
 *     lh_bool_t missing = lh_bool_false;
 *     if (lh_xpt_try_get_number(&xpt, 0U, age, &value, &missing) && !missing) {
 *         // value is the age of the first observation
 *     }
 *     lh_xpt_deinit(&xpt);
 * }
 * @endcode
 */

#ifndef LH_XPT_H
#define LH_XPT_H

#include <lh/core/memory/allocator.h>
#include <lh/core/real.h>
#include <lh/core/size/limits.h>
#include <lh/core/str/view.h>
#include <lh/core/xpt/fields.h>
#include <lh/core/xpt/variable.h>

/**
 * @def LH_XPT_INVALID
 * @brief What ::lh_xpt_find_variable returns when no variable has the name.
 */
#define LH_XPT_INVALID LH_USIZE_T_MAX

/**
 * @def LH_XPT_KIND_SCAN_COUNT
 * @brief How many observations ::lh_xpt_scan_variable_kind looks at: 50.
 *
 * A column is text only when every byte of every one of these observations is
 * printable ASCII. Checking one observation is not enough: the first byte of
 * an IBM float is an exponent, and for a whole range of values it happens to
 * be a printable character.
 */
#define LH_XPT_KIND_SCAN_COUNT 50U

/**
 * @struct lh_xpt
 * @brief A dataset read out of a byte view. Fields via ::lh_xpt_fields.
 */
struct lh_xpt
{
    /** Members: ::lh_xpt_fields. */
    lh_xpt_fields(lh_memory_view_t, lh_xpt_variable_t, lh_memory_allocator_t, lh_usize_t,
                  lh_uoffset_t);
};
/** @copybrief lh_xpt */
typedef struct lh_xpt lh_xpt_t;

/* ── accessors ───────────────────────────────────────────────────────────── */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The bytes @p self was read from.
 * @param self Dataset to read.
 * @return The view; uninitialized (null begin) until ::lh_xpt_try_read_layout.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
const lh_memory_view_t *
lh_xpt_get_view(const lh_xpt_t *self);

/** Make @p view the bytes @p self reads from; the bytes are borrowed. */
lh_void
lh_xpt_set_view(lh_xpt_t *self, lh_memory_view_t view);

/**
 * @brief The variable descriptors of @p self, in observation order.
 * @param self Dataset to read.
 * @return First descriptor, or ::lh_null when none was allocated.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
const lh_xpt_variable_t *
lh_xpt_get_variables(const lh_xpt_t *self);

/** ::lh_xpt_get_variables for change. */
lh_xpt_variable_t *
lh_xpt_get_variables_mut(lh_xpt_t *self);

/** Make @p variables the descriptor block of @p self; the block is borrowed. */
lh_void
lh_xpt_set_variables(lh_xpt_t *self, lh_xpt_variable_t *variables);

/**
 * @brief The allocator that owns the variable block of @p self.
 * @param self Dataset to read.
 * @return The stored copy of the allocator.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
const lh_memory_allocator_t *
lh_xpt_get_allocator(const lh_xpt_t *self);

/** ::lh_xpt_get_allocator for change. */
lh_memory_allocator_t *
lh_xpt_get_allocator_mut(lh_xpt_t *self);

/** Copy the callbacks and context of @p allocator into @p self. */
lh_void
lh_xpt_set_allocator(lh_xpt_t *self, const lh_memory_allocator_t *allocator);

/**
 * @brief How many variables @p self holds.
 * @param self Dataset to read.
 * @return The count, `0` before the layout was read.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_xpt_get_variable_count(const lh_xpt_t *self);

/** Make @p variable_count the number of variables of @p self. */
lh_void
lh_xpt_set_variable_count(lh_xpt_t *self, lh_usize_t variable_count);

/**
 * @brief How many bytes one observation of @p self takes.
 * @param self Dataset to read.
 * @return The sum of the variable lengths, `0` before the variables were read.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_xpt_get_row_size(const lh_xpt_t *self);

/** Make @p row_size the size of one observation of @p self, in bytes. */
lh_void
lh_xpt_set_row_size(lh_xpt_t *self, lh_usize_t row_size);

/**
 * @brief How many observations @p self holds.
 * @param self Dataset to read.
 * @return The count, `0` before the variables were read.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_xpt_get_observation_count(const lh_xpt_t *self);

/** Make @p observation_count the number of observations of @p self. */
lh_void
lh_xpt_set_observation_count(lh_xpt_t *self, lh_usize_t observation_count);

/**
 * @brief Where the NAMESTR records of @p self start.
 * @param self Dataset to read.
 * @return Byte offset from the start of the view.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_uoffset_t
lh_xpt_get_namestr_offset(const lh_xpt_t *self);

/** Make @p namestr_offset where the NAMESTR records of @p self start. */
lh_void
lh_xpt_set_namestr_offset(lh_xpt_t *self, lh_uoffset_t namestr_offset);

/**
 * @brief Where the observations of @p self start.
 * @param self Dataset to read.
 * @return Byte offset from the start of the view.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_uoffset_t
lh_xpt_get_data_offset(const lh_xpt_t *self);

/** Make @p data_offset where the observations of @p self start. */
lh_void
lh_xpt_set_data_offset(lh_xpt_t *self, lh_uoffset_t data_offset);

/* ── lifetime ────────────────────────────────────────────────────────────── */

/**
 * @brief Reset @p self to a dataset with no data and no allocation.
 *
 * What ::lh_xpt_try_init and ::lh_xpt_init expect to find before the first
 * call, and what ::lh_xpt_deinit leaves behind. No block is released: call
 * ::lh_xpt_deinit on a reader that owns one.
 *
 * @param self Dataset to clear.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_xpt_clear(lh_xpt_t *self);

/**
 * @brief Release the variable block of @p self through its allocator and clear it.
 *
 * @param self Dataset to deinitialize; a cleared one is left as it is.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 * @fails ::lh_runtime_error_code_deallocator_function_not_initialized
 *        a block is owned but the stored allocator has no deallocation callback.
 */
lh_void
lh_xpt_deinit(lh_xpt_t *self);

/* ── reading the file ────────────────────────────────────────────────────── */

/**
 * @brief Find the headers of @p view and store where everything is.
 *
 * Looks for the NAMESTR and the OBS header records, reads the declared
 * variable count and checks it against the distance between the two headers.
 * When the count and the distance disagree but the distance is a whole number
 * of NAMESTR records, the distance wins — some writers get the field wrong.
 *
 * @param self Dataset to fill; cleared, or a dataset whose block has already
 *             been released with ::lh_xpt_deinit.
 * @param view Bytes of the whole file; borrowed by @p self.
 * @return ::lh_bool_true when the headers were found and the layout is
 *         consistent; ::lh_bool_false when @p view is not a valid view or
 *         holds no bytes, when a header is missing, when the OBS record does
 *         not follow the NAMESTR records, or when the variable count is zero
 *         and cannot be recovered from the distance. On failure @p self holds
 *         the view and nothing else.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_xpt_try_read_layout(lh_xpt_t *self, lh_memory_view_t view);

/**
 * @brief Allocate the block of variable descriptors @p self needs.
 *
 * The block holds ::lh_xpt_get_variable_count zeroed descriptors and comes from
 * the allocator stored by ::lh_xpt_set_allocator.
 *
 * @param self Dataset whose layout was read.
 * @return ::lh_bool_true when the block was allocated, ::lh_bool_false when
 *         there is no variable to allocate for or the allocator refused. A
 *         block that is already stored is replaced, not released.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_xpt_try_alloc_variables(lh_xpt_t *self);

/**
 * @brief Read every NAMESTR record into the variable block and measure a row.
 *
 * Each descriptor gets its name and length out of its record and its offset
 * from the lengths before it; the sum of the lengths becomes the row size, and
 * what is left of the file after the observations start becomes the
 * observation count.
 *
 * @param self Dataset whose layout was read and whose block was allocated.
 * @return ::lh_bool_true when every record was inside the view, the row takes
 *         at least one byte and at least one byte follows the observations'
 *         start; ::lh_bool_false otherwise.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_xpt_try_read_variables(lh_xpt_t *self);

/**
 * @brief Decide what every column of @p self holds and store it.
 *
 * Runs ::lh_xpt_scan_variable_kind over each variable. A dataset with no
 * observation has nothing to look at, so every column comes out as text.
 *
 * @param self Dataset whose variables were read.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_xpt_read_kinds(lh_xpt_t *self);

/**
 * @brief Read @p view as a dataset: layout, variable block, variables, kinds.
 *
 * Releases whatever a previous ::lh_xpt_try_init left in @p self, stores a copy
 * of @p allocator and runs the four reading steps in order. On any failure
 * @p self is deinitialized, so nothing is left allocated.
 *
 * @param self     Dataset to fill; cleared, or a dataset that owns a block.
 * @param allocator Allocator for the variable block; its context must outlive
 *                  @p self. Copied, not borrowed.
 * @param view     Bytes of the whole file; borrowed by @p self.
 * @return ::lh_bool_true when @p self now describes a dataset,
 *         ::lh_bool_false when the bytes are not one or the allocator refused.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p allocator is ::lh_null.
 */
lh_bool_t
lh_xpt_try_init(lh_xpt_t *self, lh_memory_allocator_t *allocator, lh_memory_view_t view);

/**
 * @brief ::lh_xpt_try_init that ends the program when the bytes are not a dataset.
 *
 * @param self      Dataset to fill.
 * @param allocator Allocator for the variable block.
 * @param view      Bytes of the whole file.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p allocator is ::lh_null.
 * @fails ::lh_runtime_error_code_invalid_argument
 *        @p view is not an XPORT v5 dataset.
 */
lh_void
lh_xpt_init(lh_xpt_t *self, lh_memory_allocator_t *allocator, lh_memory_view_t view);

/* ── variables ───────────────────────────────────────────────────────────── */

/**
 * @brief The descriptor of the variable at @p index, or ::lh_null.
 *
 * @param self  Dataset to read.
 * @param index Position of the variable, in observation order.
 * @return The descriptor, or ::lh_null when @p index is not a variable of @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
const lh_xpt_variable_t *
lh_xpt_try_get_variable(const lh_xpt_t *self, lh_usize_t index);

/**
 * @brief The descriptor of the variable at @p index.
 *
 * The checked form of ::lh_xpt_try_get_variable.
 *
 * @param self  Dataset to read.
 * @param index Position of the variable, in observation order.
 * @return The descriptor; it belongs to @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 * @fails ::lh_runtime_error_code_out_of_range
 *        @p index is not a variable of @p self.
 */
const lh_xpt_variable_t *
lh_xpt_get_variable(const lh_xpt_t *self, lh_usize_t index);

/**
 * @brief ::lh_xpt_try_get_variable for change.
 *
 * @param self  Dataset to change.
 * @param index Position of the variable, in observation order.
 * @return The descriptor, or ::lh_null when @p index is not a variable of @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_xpt_variable_t *
lh_xpt_try_get_variable_mut(lh_xpt_t *self, lh_usize_t index);

/**
 * @brief ::lh_xpt_get_variable for change.
 *
 * @param self  Dataset to change.
 * @param index Position of the variable, in observation order.
 * @return The descriptor; it belongs to @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 * @fails ::lh_runtime_error_code_out_of_range
 *        @p index is not a variable of @p self.
 */
lh_xpt_variable_t *
lh_xpt_get_variable_mut(lh_xpt_t *self, lh_usize_t index);

/**
 * @brief Position of the first variable called @p name.
 *
 * An empty name finds nothing, not even a nameless variable:
 * ::lh_xpt_variable_has_name never answers true for one.
 *
 * @param self Dataset to search.
 * @param name Name to look for; compared byte for byte, case included.
 * @return The index, or ::LH_XPT_INVALID when no variable has that name.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_xpt_find_variable(const lh_xpt_t *self, lh_str_view_t name);

/**
 * @brief What the column of the variable at @p index holds, judged by its data.
 *
 * Looks at the cells of the first ::LH_XPT_KIND_SCAN_COUNT observations (all of
 * them when there are fewer) and answers text only when every byte of every
 * one of those cells is printable ASCII.
 *
 * @param self  Dataset to read; its variables must have been read.
 * @param index Position of the variable, in observation order.
 * @return ::lh_xpt_variable_kind_character or ::lh_xpt_variable_kind_numeric;
 *         numeric as soon as one checked cell has a byte outside `0x20..0x7E`.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 * @fails ::lh_runtime_error_code_out_of_range
 *        @p index is not a variable of @p self.
 */
lh_xpt_variable_kind_t
lh_xpt_scan_variable_kind(const lh_xpt_t *self, lh_usize_t index);

/* ── observations ────────────────────────────────────────────────────────── */

/**
 * @brief The bytes of one observation, if it is there.
 *
 * @param self  Dataset to read.
 * @param index Position of the observation, from `0`.
 * @param out   Receives a view of the whole row; it points into the dataset's
 *              bytes and is untouched on failure.
 * @return ::lh_bool_true when the row was handed out, ::lh_bool_false when
 *         @p self has no observation at @p index.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_bool_t
lh_xpt_try_get_observation(const lh_xpt_t *self, lh_usize_t index, lh_memory_view_t *out);

/**
 * @brief The bytes of one observation.
 *
 * The checked form of ::lh_xpt_try_get_observation.
 *
 * @param self  Dataset to read.
 * @param index Position of the observation, from `0`.
 * @param out   Receives a view of the whole row.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 * @fails ::lh_runtime_error_code_out_of_range
 *        @p self has no observation at @p index.
 */
lh_void
lh_xpt_get_observation(const lh_xpt_t *self, lh_usize_t index, lh_memory_view_t *out);

/**
 * @brief The bytes of one cell, if it is there.
 *
 * @param self        Dataset to read.
 * @param observation Position of the observation, from `0`.
 * @param variable    Position of the variable, in observation order.
 * @param out         Receives a view of the cell; it points into the
 *                    dataset's bytes and is untouched on failure.
 * @return ::lh_bool_true when the cell was handed out, ::lh_bool_false when
 *         @p self has no such observation or no such variable.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_bool_t
lh_xpt_try_get_cell(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                    lh_memory_view_t *out);

/**
 * @brief The bytes of one cell.
 *
 * The checked form of ::lh_xpt_try_get_cell.
 *
 * @param self        Dataset to read.
 * @param observation Position of the observation, from `0`.
 * @param variable    Position of the variable, in observation order.
 * @param out         Receives a view of the cell.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 * @fails ::lh_runtime_error_code_out_of_range
 *        @p self has no such observation or no such variable.
 */
lh_void
lh_xpt_get_cell(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                lh_memory_view_t *out);

#if LH_REAL_ENABLED

/**
 * @brief The number in one cell, if the cell holds one.
 *
 * @param self        Dataset to read.
 * @param observation Position of the observation, from `0`.
 * @param variable    Position of the variable, in observation order.
 * @param out         Receives the value, `0` for a missing one; untouched on
 *                    failure.
 * @param missing     Receives ::lh_bool_true when the cell holds the missing
 *                    value, ::lh_bool_false otherwise; untouched on failure.
 * @return ::lh_bool_true when the cell was read — a missing value is read and
 *         reported, not refused — and ::lh_bool_false when @p self has no such
 *         observation or variable, when the variable holds text, or when the
 *         cell is shorter than an XPORT numeric cell.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self, @p out or @p missing is ::lh_null.
 */
lh_bool_t
lh_xpt_try_get_number(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                      lh_real_t *out, lh_bool_t *missing);

/**
 * @brief The number in one cell.
 *
 * The checked form of ::lh_xpt_try_get_number.
 *
 * @param self        Dataset to read.
 * @param observation Position of the observation, from `0`.
 * @param variable    Position of the variable, in observation order.
 * @param out         Receives the value, `0` for a missing one.
 * @param missing     Receives ::lh_bool_true for a missing value.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self, @p out or @p missing is ::lh_null.
 * @fails ::lh_runtime_error_code_invalid_argument
 *        the cell is not a number this dataset can hand out: there is no such
 *        observation or variable, the variable holds text, or the cell is too
 *        short to be an XPORT numeric cell.
 */
lh_void
lh_xpt_get_number(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                  lh_real_t *out, lh_bool_t *missing);

#endif /* LH_REAL_ENABLED */

/**
 * @brief The text in one cell, if the cell is there.
 *
 * The cell is cut at its first NUL and narrowed past its trailing whitespace,
 * so `M     ` comes back as `M`. The view points into the dataset's bytes.
 *
 * @param self        Dataset to read.
 * @param observation Position of the observation, from `0`.
 * @param variable    Position of the variable, in observation order.
 * @param out         Receives the text; untouched on failure.
 * @return ::lh_bool_true when the cell was read, ::lh_bool_false when @p self
 *         has no such observation or variable. A variable that holds numbers
 *         is read like any other: its bytes come back as they are, so a
 *         caller that cares checks ::lh_xpt_variable_is_character.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_bool_t
lh_xpt_try_get_text(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                    lh_str_view_t *out);

/**
 * @brief The text in one cell.
 *
 * The checked form of ::lh_xpt_try_get_text.
 *
 * @param self        Dataset to read.
 * @param observation Position of the observation, from `0`.
 * @param variable    Position of the variable, in observation order.
 * @param out         Receives the text.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 * @fails ::lh_runtime_error_code_out_of_range
 *        @p self has no such observation or variable.
 */
lh_void
lh_xpt_get_text(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                lh_str_view_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XPT_H */
