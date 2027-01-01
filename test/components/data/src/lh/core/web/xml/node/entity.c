/**
 * @file entity.c
 * @brief XML tree entity data access and composition with node operations.
 */

#include <lh/core/web/xml/node.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
web_xml_entity_node_operations_use_the_same_entity_data(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_web_xml_entity_set_kind(&entity, lh_web_xml_kind_element);
    lh_test_check_eq(test, lh_web_xml_node_get_kind(&entity), lh_web_xml_kind_element);
    lh_test_check_eq(test, lh_web_xml_entity_get_link(&entity), lh_web_xml_node_get_link(&entity));
    lh_test_check_eq(test, lh_web_xml_entity_get_name(&entity), lh_web_xml_node_get_name(&entity));
    lh_test_check_eq(test, lh_web_xml_entity_get_text(&entity), lh_web_xml_node_get_text(&entity));
    lh_test_check_eq(test, lh_web_xml_entity_get_attrs(&entity),
                     lh_web_xml_node_get_attrs(&entity));
    lh_test_check_eq(test, lh_web_xml_entity_get_children(&entity),
                     lh_web_xml_node_get_children(&entity));
    lh_web_xml_node_set_element(&entity, lh_str_view_lit("div"));
    lh_test_check_eq(test, lh_web_xml_entity_get_kind(&entity), lh_web_xml_kind_element);
    lh_test_check_eq(test, lh_str_get_size(lh_web_xml_entity_get_name(&entity)), 3U);
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_get_link_returns_the_entity_field(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_test_check_eq(test, lh_web_xml_entity_get_link(&entity),
                     lh_web_xml_entity_get_link_mut(&entity));
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_get_link_mut_returns_the_entity_field(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_test_check_eq(test, lh_web_xml_entity_get_link_mut(&entity),
                     lh_web_xml_entity_get_link(&entity));
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_get_name_returns_the_entity_field(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_test_check_eq(test, lh_web_xml_entity_get_name(&entity),
                     lh_web_xml_entity_get_name_mut(&entity));
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_get_name_mut_returns_the_entity_field(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_test_check_eq(test, lh_web_xml_entity_get_name_mut(&entity),
                     lh_web_xml_entity_get_name(&entity));
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_get_text_returns_the_entity_field(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_test_check_eq(test, lh_web_xml_entity_get_text(&entity),
                     lh_web_xml_entity_get_text_mut(&entity));
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_get_text_mut_returns_the_entity_field(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_test_check_eq(test, lh_web_xml_entity_get_text_mut(&entity),
                     lh_web_xml_entity_get_text(&entity));
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_get_attrs_returns_the_entity_field(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_test_check_eq(test, lh_web_xml_entity_get_attrs(&entity),
                     lh_web_xml_entity_get_attrs_mut(&entity));
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_get_attrs_mut_returns_the_entity_field(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_test_check_eq(test, lh_web_xml_entity_get_attrs_mut(&entity),
                     lh_web_xml_entity_get_attrs(&entity));
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_get_children_returns_the_entity_field(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_test_check_eq(test, lh_web_xml_entity_get_children(&entity),
                     lh_web_xml_entity_get_children_mut(&entity));
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_get_children_mut_returns_the_entity_field(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_test_check_eq(test, lh_web_xml_entity_get_children_mut(&entity),
                     lh_web_xml_entity_get_children(&entity));
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_get_kind_reads_the_initialized_kind(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_test_check_eq(test, lh_web_xml_entity_get_kind(&entity), lh_web_xml_kind_none);
    lh_web_xml_node_deinit(&entity);
}

lh_void
web_xml_node_entity_set_kind_stores_the_kind(lh_test_t *test)
{
    lh_web_xml_entity_t entity;
    lh_web_xml_node_init(&entity);
    lh_web_xml_entity_set_kind(&entity, lh_web_xml_kind_text);
    lh_test_check_eq(test, lh_web_xml_entity_get_kind(&entity), lh_web_xml_kind_text);
    lh_web_xml_node_deinit(&entity);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_xml_entity, node_operations_use_the_same_entity_data),
    lh_test_entry_of(web_xml_node_entity_get_link, returns_the_entity_field),
    lh_test_entry_of(web_xml_node_entity_get_link_mut, returns_the_entity_field),
    lh_test_entry_of(web_xml_node_entity_get_name, returns_the_entity_field),
    lh_test_entry_of(web_xml_node_entity_get_name_mut, returns_the_entity_field),
    lh_test_entry_of(web_xml_node_entity_get_text, returns_the_entity_field),
    lh_test_entry_of(web_xml_node_entity_get_text_mut, returns_the_entity_field),
    lh_test_entry_of(web_xml_node_entity_get_attrs, returns_the_entity_field),
    lh_test_entry_of(web_xml_node_entity_get_attrs_mut, returns_the_entity_field),
    lh_test_entry_of(web_xml_node_entity_get_children, returns_the_entity_field),
    lh_test_entry_of(web_xml_node_entity_get_children_mut, returns_the_entity_field),
    lh_test_entry_of(web_xml_node_entity_get_kind, reads_the_initialized_kind),
    lh_test_entry_of(web_xml_node_entity_set_kind, stores_the_kind),
};

const lh_test_list_t lh_core_web_xml_node_entity_tests = lh_test_list_initializer(entries);
