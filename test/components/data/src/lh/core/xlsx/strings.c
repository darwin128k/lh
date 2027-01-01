/**
 * @file strings.c
 * @brief ::lh_xlsx_strings_*: the table of shared strings — what it appends and
 *        owns, how a part is read into it, and the checked forms.
 */

#include <lh/core/runtime/allocator.h>
#include <lh/core/web/xml.h>
#include <lh/core/xlsx/strings.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* A parsed document that stays where it was initialized: a node must not move. */
struct document
{
    lh_web_xml_node_t node;
};

typedef struct document document_t;

lh_void
strings_document_init(document_t *self, const lh_test_string_t text)
{
    const document_t zero = {0};

    *self = zero;

    lh_str_view_t view;

    lh_str_view_init_by_size(&view, text.data, text.size);
    lh_web_xml_node_init(&self->node);
    lh_web_xml_reader_t reader;
    lh_web_xml_reader_init(&reader, view);
    lh_web_xml_reader_read(&reader, &self->node);
}

lh_void
strings_document_deinit(document_t *self)
{
    lh_web_xml_node_deinit(&self->node);
}

lh_str_view_t
strings_view_of(const char *text)
{
    lh_str_view_t view;

    lh_str_view_init_by_size(&view, text, lh_test_text_get_size(text));
    return view;
}

lh_test_string_t
strings_text_of(const lh_str_t *string)
{
    return lh_test_string_from_bytes(lh_str_get_data(string), lh_str_get_size(string));
}

lh_void
xlsx_strings_an_initialized_table_is_empty_and_keeps_its_allocator(lh_test_t *test)
{
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    lh_test_check_eq(test, lh_xlsx_strings_get_size(&strings), 0u);
    lh_test_check_eq(test, lh_xlsx_strings_get_allocator_mut(&strings),
                     lh_runtime_allocator_get_mut());
    lh_test_check_ne(test, lh_xlsx_strings_get_table(&strings), lh_null);
    lh_test_check_ne(test, lh_xlsx_strings_get_table_mut(&strings), lh_null);
    lh_test_check_eq(test, lh_xlsx_strings_try_get(&strings, 0U), lh_null);
    lh_xlsx_strings_deinit(&strings);
}

lh_void
xlsx_strings_appends_copies_of_the_text_in_order(lh_test_t *test)
{
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    lh_xlsx_strings_append(&strings, lh_str_view_lit("one"));
    lh_xlsx_strings_append(&strings, lh_str_view_lit(""));
    lh_xlsx_strings_append(&strings, lh_str_view_lit("three"));

    lh_test_check_eq(test, lh_xlsx_strings_get_size(&strings), 3u);
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 0U)), "one");
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 1U)), "");
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 2U)), "three");
    lh_test_check_eq(test, lh_xlsx_strings_try_get(&strings, 3U), lh_null);
    lh_xlsx_strings_deinit(&strings);
}

lh_void
xlsx_strings_appends_the_text_of_an_item(lh_test_t *test)
{
    document_t document;

    strings_document_init(
        &document, lh_test_string_from("<sst><si><t>plain</t></si>"
                                       "<si><r><rPr><b/></rPr><t>Е</t></r><r><t>гор</t></r></si>"
                                       "<si/></sst>"));
    const lh_web_xml_node_t *sst = lh_web_xml_node_get_first_child(&document.node);
    lh_xlsx_strings_t strings;

    lh_test_require_ne(test, sst, lh_null);
    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    for (const lh_web_xml_node_t *item = lh_web_xml_node_get_first_child(sst); item != lh_null;
         item = lh_web_xml_node_get_next_child(sst, item))
    {
        lh_xlsx_strings_append_item(&strings, item);
    }

    lh_test_check_eq(test, lh_xlsx_strings_get_size(&strings), 3u);
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 0U)), "plain");
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 1U)), "Егор");
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 2U)), "");
    lh_xlsx_strings_deinit(&strings);
    strings_document_deinit(&document);
}

lh_void
xlsx_strings_reads_the_si_elements_of_a_document(lh_test_t *test)
{
    document_t document;

    strings_document_init(
        &document, lh_test_string_from("<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
                                       "<sst xmlns=\"x\" count=\"3\" uniqueCount=\"3\">"
                                       "<!--c-->"
                                       "<si><t>one</t></si>"
                                       "<si><t>two</t><rPh sb=\"0\" eb=\"1\"><t>TWO</t></rPh></si>"
                                       "<si><r><t>th</t></r><r><t>ree</t></r></si>"
                                       "<other/>"
                                       "</sst>"));
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    lh_test_check(test, lh_xlsx_strings_try_read(&strings, &document.node));
    lh_test_check_eq(test, lh_xlsx_strings_get_size(&strings), 3u);
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 0U)), "one");
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 1U)), "two");
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 2U)), "three");
    lh_xlsx_strings_deinit(&strings);
    strings_document_deinit(&document);
}

lh_void
xlsx_strings_reading_appends_to_what_the_table_already_holds(lh_test_t *test)
{
    const char *const first = "<sst><si><t>a</t></si><si><t>b</t></si></sst>";
    const char *const second = "<sst><si><t>c</t></si></sst>";
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    lh_xlsx_strings_append(&strings, lh_str_view_lit("zero"));
    lh_test_check(test, lh_xlsx_strings_try_read_text(&strings, strings_view_of(first)));
    lh_test_check(test, lh_xlsx_strings_try_read_text(&strings, strings_view_of(second)));

    lh_test_check_eq(test, lh_xlsx_strings_get_size(&strings), 4u);
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 0U)), "zero");
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 1U)), "a");
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 2U)), "b");
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 3U)), "c");
    lh_xlsx_strings_deinit(&strings);
}

lh_void
xlsx_strings_the_table_owns_its_strings(lh_test_t *test)
{
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    {
        document_t document;

        strings_document_init(&document, lh_test_string_from("<sst><si><t>owned</t></si></sst>"));

        lh_test_require(test, lh_xlsx_strings_try_read(&strings, &document.node));
        strings_document_deinit(&document);
    }

    lh_test_check_eq(test, lh_xlsx_strings_get_size(&strings), 1u);
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 0U)), "owned");
    lh_xlsx_strings_deinit(&strings);
}

lh_void
xlsx_strings_what_is_not_a_shared_strings_part_is_reported_and_keeps_the_table(lh_test_t *test)
{
    const char *const no_sst = "<workbook><sheets><sheet name=\"one\"/></sheets></workbook>";
    const char *const broken = "<sst><si><t>text</t></si>";
    lh_test_string_t empty = {0};
    document_t document;

    strings_document_init(&document, lh_test_string_from("<workbook><sheets/></workbook>"));
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    lh_xlsx_strings_append(&strings, lh_str_view_lit("kept"));

    lh_test_check(test, !lh_xlsx_strings_try_read(&strings, &document.node));
    lh_test_check(test, !lh_xlsx_strings_try_read_text(&strings, strings_view_of(no_sst)));
    lh_test_check(test, !lh_xlsx_strings_try_read_text(&strings, strings_view_of(broken)));
    lh_test_check(test, !lh_xlsx_strings_try_read_text(&strings, strings_view_of(empty.data)));

    lh_test_check_eq(test, lh_xlsx_strings_get_size(&strings), 1u);
    lh_test_check_string_eq(test, strings_text_of(lh_xlsx_strings_get(&strings, 0U)), "kept");
    lh_xlsx_strings_deinit(&strings);
    strings_document_deinit(&document);
}

lh_void
xlsx_strings_checked_forms_fail_on_what_they_are_not_given(lh_test_t *test)
{
    const char *const broken = "<sst><si><t>text</t></si>";
    document_t no_sst;

    strings_document_init(&no_sst, lh_test_string_from("<workbook><sheets/></workbook>"));
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());

    lh_test_check_death(test, lh_xlsx_strings_get(&strings, 0U));
    lh_test_check_death(test, lh_xlsx_strings_read(&strings, &no_sst.node));
    lh_test_check_death(test, lh_xlsx_strings_read_text(&strings, strings_view_of(broken)));
    lh_test_check_death_of_assert(test,
                                  lh_xlsx_strings_init(lh_null, lh_runtime_allocator_get_mut()));
    lh_test_check_death_of_assert(test, lh_xlsx_strings_try_read(lh_null, &no_sst.node));

    lh_xlsx_strings_deinit(&strings);
    strings_document_deinit(&no_sst);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xlsx_strings, an_initialized_table_is_empty_and_keeps_its_allocator),
    lh_test_entry_of(xlsx_strings, appends_copies_of_the_text_in_order),
    lh_test_entry_of(xlsx_strings, appends_the_text_of_an_item),
    lh_test_entry_of(xlsx_strings, reads_the_si_elements_of_a_document),
    lh_test_entry_of(xlsx_strings, reading_appends_to_what_the_table_already_holds),
    lh_test_entry_of(xlsx_strings, the_table_owns_its_strings),
    lh_test_entry_of(xlsx_strings,
                     what_is_not_a_shared_strings_part_is_reported_and_keeps_the_table),
    lh_test_entry_of(xlsx_strings, checked_forms_fail_on_what_they_are_not_given),
};

const lh_test_list_t lh_core_xlsx_strings_tests = lh_test_list_initializer(entries);
