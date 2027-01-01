/**
 * @file cell.c
 * @brief ::lh_xlsx_cell_*: what a `<c>` element holds, the kinds its `t`
 *        attribute names, the text as it is written and the text a shared cell
 *        stands for, and the checked forms.
 */

#include <lh/core/runtime/allocator.h>
#include <lh/core/web/xml.h>
#include <lh/core/xlsx/cell.h>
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
cell_document_init(document_t *self, const lh_test_string_t text)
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
cell_document_deinit(document_t *self)
{
    lh_web_xml_node_deinit(&self->node);
}

/* The root element of a document that holds one. */
const lh_web_xml_node_t *
cell_root_of(const document_t *document)
{
    return lh_web_xml_node_get_first_child(&document->node);
}

lh_str_view_t
cell_view_of(const char *text)
{
    lh_str_view_t view;

    lh_str_view_init_by_size(&view, text, lh_test_text_get_size(text));
    return view;
}

lh_test_string_t
cell_string_of(const lh_str_t *string)
{
    return lh_test_string_from_bytes(lh_str_get_data(string), lh_str_get_size(string));
}

/* The text of @p cell as it is written. */
lh_test_string_t
value_of(const lh_xlsx_cell_t *cell)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_xlsx_cell_try_append_value(cell, &out);
    const lh_test_string_t result = cell_string_of(&out);
    lh_str_deinit(&out);
    return result;
}

lh_void
xlsx_cell_the_t_attribute_names_the_kind(lh_test_t *test)
{
    const struct
    {
        const char *type;
        lh_xlsx_cell_kind_t kind;
    } cases[] = {
        {"", lh_xlsx_cell_kind_number},    {"n", lh_xlsx_cell_kind_number},
        {"s", lh_xlsx_cell_kind_shared},   {"inlineStr", lh_xlsx_cell_kind_inline},
        {"str", lh_xlsx_cell_kind_string}, {"b", lh_xlsx_cell_kind_bool},
        {"e", lh_xlsx_cell_kind_unknown},  {"d", lh_xlsx_cell_kind_unknown},
        {"S", lh_xlsx_cell_kind_unknown},  {"inline", lh_xlsx_cell_kind_unknown},
        {" s", lh_xlsx_cell_kind_unknown}, {"s ", lh_xlsx_cell_kind_unknown},
    };

    for (lh_usize_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        const char *const type = cases[i].type;

        lh_test_at(test, cases[i].type);
        lh_test_check_eq(test, lh_xlsx_cell_kind_from_type(cell_view_of(type)), cases[i].kind);
    }
}

lh_void
xlsx_cell_reads_what_the_element_holds(lh_test_t *test)
{
    document_t document;

    cell_document_init(&document, lh_test_string_from("<c r=\"A1\" t=\"s\"><v>12</v></c>"));
    const lh_web_xml_node_t *node = cell_root_of(&document);
    lh_xlsx_cell_t cell;

    lh_test_require_ne(test, node, lh_null);
    lh_test_require(test, lh_xlsx_cell_try_read(&cell, node));
    lh_test_check(test, lh_xlsx_cell_has_ref(&cell));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_ref(&cell)), "A1");
    lh_test_check(test, lh_xlsx_cell_has_kind(&cell, lh_xlsx_cell_kind_shared));
    lh_test_check(test, !lh_xlsx_cell_has_kind(&cell, lh_xlsx_cell_kind_number));
    lh_test_check(test, lh_xlsx_cell_has_value(&cell));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_value(&cell)), "12");
    lh_test_check_eq(test, lh_xlsx_cell_get_item(&cell), lh_null);
    cell_document_deinit(&document);
}

lh_void
xlsx_cell_a_cell_without_a_value_is_a_blank_cell(lh_test_t *test)
{
    document_t document;

    cell_document_init(&document,
                       lh_test_string_from(
                           "<row><c r=\"B2\" s=\"3\"/><c r=\"C3\"><v/></c><c r=\"D4\"></c></row>"));
    const lh_web_xml_node_t *root = cell_root_of(&document);
    const char *const refs[] = {"B2", "C3", "D4"};
    const lh_usize_t refs_count = sizeof(refs) / sizeof(refs[0]);
    lh_usize_t count = 0U;

    lh_test_require_ne(test, root, lh_null);
    for (const lh_web_xml_node_t *node = lh_web_xml_node_get_first_child(root); node != lh_null;
         node = lh_web_xml_node_get_next_child(root, node))
    {
        lh_xlsx_cell_t cell;

        lh_test_require_lt(test, count, refs_count);
        lh_test_require(test, lh_xlsx_cell_try_read(&cell, node));
        lh_test_check(test, lh_xlsx_cell_has_ref(&cell));
        lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_ref(&cell)),
                                refs[count]);
        lh_test_check(test, lh_xlsx_cell_has_kind(&cell, lh_xlsx_cell_kind_number));
        lh_test_check(test, !lh_xlsx_cell_has_value(&cell));
        lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_value(&cell)), "");
        lh_test_check_eq(test, lh_xlsx_cell_get_item(&cell), lh_null);
        count = count + 1U;
    }
    lh_test_check_eq(test, count, refs_count);
    cell_document_deinit(&document);
}

lh_void
xlsx_cell_an_inline_string_keeps_its_item(lh_test_t *test)
{
    document_t document;

    cell_document_init(
        &document,
        lh_test_string_from(
            "<c r=\"D4\" t=\"inlineStr\"><is><r><t>Е</t></r><r><t>гор</t></r></is></c>"));
    const lh_web_xml_node_t *node = cell_root_of(&document);
    lh_xlsx_cell_t cell;

    lh_test_require_ne(test, node, lh_null);
    lh_test_require(test, lh_xlsx_cell_try_read(&cell, node));
    lh_test_check(test, lh_xlsx_cell_has_kind(&cell, lh_xlsx_cell_kind_inline));
    lh_test_check(test, lh_xlsx_cell_has_value(&cell));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_value(&cell)), "");
    lh_test_require_ne(test, lh_xlsx_cell_get_item(&cell), lh_null);
    lh_test_check_string_eq(test, value_of(&cell), "Егор");
    cell_document_deinit(&document);
}

lh_void
xlsx_cell_what_is_not_a_cell_reads_as_a_cell_that_holds_nothing(lh_test_t *test)
{
    document_t document;

    cell_document_init(&document, lh_test_string_from("<root><v>12</v><row/><!--c-->text</root>"));
    const lh_web_xml_node_t *root = cell_root_of(&document);
    lh_usize_t count = 0U;

    lh_test_require_ne(test, root, lh_null);
    for (const lh_web_xml_node_t *node = lh_web_xml_node_get_first_child(root); node != lh_null;
         node = lh_web_xml_node_get_next_child(root, node))
    {
        lh_xlsx_cell_t cell;

        lh_test_check(test, !lh_xlsx_cell_try_read(&cell, node));
        lh_test_check(test, !lh_xlsx_cell_has_ref(&cell));
        lh_test_check(test, !lh_xlsx_cell_has_value(&cell));
        lh_test_check(test, lh_xlsx_cell_has_kind(&cell, lh_xlsx_cell_kind_number));
        lh_test_check_eq(test, lh_xlsx_cell_get_item(&cell), lh_null);
        count = count + 1U;
    }
    lh_test_check_eq(test, count, 4u);
    cell_document_deinit(&document);
}

lh_void
xlsx_cell_appends_the_text_as_it_is_written(lh_test_t *test)
{
    const struct
    {
        const char *xml;
        const char *text;
    } cases[] = {
        {"<c r=\"A1\" t=\"s\"><v>12</v></c>", "12"},
        {"<c r=\"A1\"><v>3.14</v></c>", "3.14"},
        {"<c r=\"A1\" t=\"n\"><v>-1</v></c>", "-1"},
        {"<c r=\"A1\" t=\"str\"><v>formula</v></c>", "formula"},
        {"<c r=\"A1\" t=\"b\"><v>1</v></c>", "1"},
        {"<c r=\"A1\" t=\"e\"><v>#REF!</v></c>", "#REF!"},
    };

    for (lh_usize_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        document_t document;

        cell_document_init(&document, lh_test_string_from(cases[i].xml));
        lh_xlsx_cell_t cell;

        lh_test_at(test, cases[i].xml);
        lh_test_require(test, lh_xlsx_cell_try_read(&cell, cell_root_of(&document)));
        lh_test_check_string_eq(test, value_of(&cell), cases[i].text);
        cell_document_deinit(&document);
    }
}

lh_void
xlsx_cell_appends_to_what_the_string_holds_and_leaves_a_blank_cell_alone(lh_test_t *test)
{
    document_t document;

    cell_document_init(&document, lh_test_string_from(
                                      "<row><c r=\"A1\" t=\"s\"><v>12</v></c><c r=\"B1\"/></row>"));
    const lh_web_xml_node_t *root = cell_root_of(&document);
    const lh_web_xml_node_t *first = lh_web_xml_node_get_first_child(root);
    const lh_web_xml_node_t *blank = lh_web_xml_node_get_next_child(root, first);
    lh_xlsx_cell_t cell;
    lh_str_t out;

    lh_test_require_ne(test, root, lh_null);
    lh_test_require_ne(test, first, lh_null);
    lh_test_require_ne(test, blank, lh_null);

    lh_str_init(&out);
    lh_str_append_view(&out, lh_str_view_lit("["));

    lh_test_require(test, lh_xlsx_cell_try_read(&cell, first));
    lh_test_check(test, lh_xlsx_cell_try_append_value(&cell, &out));
    lh_test_check_string_eq(test, cell_string_of(&out), "[12");

    lh_test_require(test, lh_xlsx_cell_try_read(&cell, blank));
    lh_test_check(test, !lh_xlsx_cell_has_value(&cell));
    lh_test_check(test, !lh_xlsx_cell_try_append_value(&cell, &out));
    lh_test_check_string_eq(test, cell_string_of(&out), "[12");
    lh_str_deinit(&out);
    cell_document_deinit(&document);
}

lh_void
xlsx_cell_appends_the_text_a_shared_cell_stands_for(lh_test_t *test)
{
    document_t document;

    cell_document_init(&document,
                       lh_test_string_from("<row>"
                                           "<c r=\"A1\" t=\"s\"><v>0</v></c>"
                                           "<c r=\"B1\" t=\"s\"><v>1</v></c>"
                                           "<c r=\"C1\" t=\"str\"><v>formula</v></c>"
                                           "<c r=\"D1\" t=\"inlineStr\"><is><t>inline</t></is></c>"
                                           "<c r=\"E1\" t=\"s\"><v>7</v></c>"
                                           "<c r=\"F1\" t=\"s\"><v>x</v></c>"
                                           "<c r=\"G1\" t=\"s\"/>"
                                           "</row>"));
    const lh_web_xml_node_t *root = cell_root_of(&document);
    lh_xlsx_strings_t strings;
    lh_str_t out;
    lh_usize_t appended = 0U;

    lh_test_require_ne(test, root, lh_null);
    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    lh_xlsx_strings_append(&strings, lh_str_view_lit("Егор"));
    lh_xlsx_strings_append(&strings, lh_str_view_lit("Вега"));

    lh_str_init(&out);
    for (const lh_web_xml_node_t *node = lh_web_xml_node_get_first_child(root); node != lh_null;
         node = lh_web_xml_node_get_next_child(root, node))
    {
        lh_xlsx_cell_t cell;

        lh_test_require(test, lh_xlsx_cell_try_read(&cell, node));
        /* An index the table does not hold, an index that is not a number and a
           blank cell append nothing and leave the string as it was. */
        if (lh_xlsx_cell_try_append_resolved(&cell, &strings, &out))
        {
            appended = appended + 1U;
        }
    }

    lh_test_check_eq(test, appended, 4u);
    lh_test_check_string_eq(test, cell_string_of(&out), "ЕгорВегаformulainline");
    lh_str_deinit(&out);
    lh_xlsx_strings_deinit(&strings);
    cell_document_deinit(&document);
}

lh_void
xlsx_cell_the_accessors_set_what_they_are_given(lh_test_t *test)
{
    document_t document;

    cell_document_init(&document, lh_test_string_from("<is><t>item</t></is>"));
    lh_xlsx_cell_t cell;

    lh_xlsx_cell_init(&cell);
    lh_test_check(test, !lh_xlsx_cell_has_ref(&cell));
    lh_test_check(test, !lh_xlsx_cell_has_value(&cell));
    lh_test_check(test, lh_xlsx_cell_has_kind(&cell, lh_xlsx_cell_kind_number));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_ref(&cell)), "");
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_value(&cell)), "");
    lh_test_check_eq(test, lh_xlsx_cell_get_item(&cell), lh_null);

    lh_xlsx_cell_set_ref(&cell, lh_str_view_lit("AB12"));
    lh_xlsx_cell_set_kind(&cell, lh_xlsx_cell_kind_shared);
    lh_xlsx_cell_set_value(&cell, lh_str_view_lit("12"));
    lh_xlsx_cell_set_item(&cell, cell_root_of(&document));

    lh_test_check(test, lh_xlsx_cell_has_ref(&cell));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_ref(&cell)), "AB12");
    lh_test_check(test, lh_xlsx_cell_has_kind(&cell, lh_xlsx_cell_kind_shared));
    lh_test_check(test, lh_xlsx_cell_has_value(&cell));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_value(&cell)), "12");
    lh_test_check_eq(test, lh_xlsx_cell_get_item(&cell), cell_root_of(&document));
    cell_document_deinit(&document);
}

lh_void
xlsx_cell_checked_forms_fail_on_what_they_are_not_given(lh_test_t *test)
{
    document_t not_a_cell;

    cell_document_init(&not_a_cell, lh_test_string_from("<v>12</v>"));
    document_t blank;

    cell_document_init(&blank, lh_test_string_from("<c r=\"B2\"/>"));
    document_t shared;

    cell_document_init(&shared, lh_test_string_from("<c r=\"A1\" t=\"s\"><v>7</v></c>"));
    lh_xlsx_strings_t strings;
    lh_xlsx_cell_t cell;
    lh_str_t out;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    lh_str_init(&out);

    lh_test_check_death(test, lh_xlsx_cell_read(&cell, cell_root_of(&not_a_cell)));

    lh_test_require(test, lh_xlsx_cell_try_read(&cell, cell_root_of(&blank)));
    lh_test_check_death(test, lh_xlsx_cell_append_value(&cell, &out));

    lh_test_require(test, lh_xlsx_cell_try_read(&cell, cell_root_of(&shared)));
    lh_test_check_death(test, lh_xlsx_cell_append_resolved(&cell, &strings, &out));

    lh_test_check_death_of_assert(test, lh_xlsx_cell_init(lh_null));
    lh_test_check_death_of_assert(test, lh_xlsx_cell_get_kind(lh_null));
    lh_test_check_death_of_assert(test, lh_xlsx_cell_try_append_resolved(&cell, lh_null, &out));

    lh_str_deinit(&out);
    lh_xlsx_strings_deinit(&strings);
    cell_document_deinit(&not_a_cell);
    cell_document_deinit(&blank);
    cell_document_deinit(&shared);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xlsx_cell, the_t_attribute_names_the_kind),
    lh_test_entry_of(xlsx_cell, reads_what_the_element_holds),
    lh_test_entry_of(xlsx_cell, a_cell_without_a_value_is_a_blank_cell),
    lh_test_entry_of(xlsx_cell, an_inline_string_keeps_its_item),
    lh_test_entry_of(xlsx_cell, what_is_not_a_cell_reads_as_a_cell_that_holds_nothing),
    lh_test_entry_of(xlsx_cell, appends_the_text_as_it_is_written),
    lh_test_entry_of(xlsx_cell, appends_to_what_the_string_holds_and_leaves_a_blank_cell_alone),
    lh_test_entry_of(xlsx_cell, appends_the_text_a_shared_cell_stands_for),
    lh_test_entry_of(xlsx_cell, the_accessors_set_what_they_are_given),
    lh_test_entry_of(xlsx_cell, checked_forms_fail_on_what_they_are_not_given),
};

const lh_test_list_t lh_core_xlsx_cell_tests = lh_test_list_initializer(entries);
