/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <lexbor/style/style.h>
#include <lexbor/html/interfaces/option_element.h>
#include <unit/test.h>


typedef void
(*select_change_f)(lxb_dom_node_t *select);


static void
attr_set(lxb_dom_node_t *node, const char *name, const char *value)
{
    (void) lxb_dom_element_set_attribute(lxb_dom_interface_element(node),
                                         (const lxb_char_t *) name,
                                         strlen(name),
                                         (const lxb_char_t *) value,
                                         strlen(value));
}

static void
attr_remove(lxb_dom_node_t *node, const char *name)
{
    (void) lxb_dom_element_remove_attribute(lxb_dom_interface_element(node),
                                            (const lxb_char_t *) name,
                                            strlen(name));
}

static void
first_remove(lxb_dom_node_t *select)
{
    lxb_dom_node_remove(select->first_child);
}

static void
first_selected_remove(lxb_dom_node_t *select)
{
    attr_remove(select->first_child, "selected");
}

static void
last_selected_set(lxb_dom_node_t *select)
{
    attr_set(select->last_child, "selected", "");
}

static void
group_disabled_remove(lxb_dom_node_t *select)
{
    attr_remove(select->first_child, "disabled");
}

static void
size_set(lxb_dom_node_t *select)
{
    attr_set(select, "size", "1");
}

static void
size_remove(lxb_dom_node_t *select)
{
    attr_remove(select, "size");
}

static void
multiple_remove(lxb_dom_node_t *select)
{
    attr_remove(select, "multiple");
}

TEST_BEGIN_ARGS(select_change, const char *html, select_change_f change)
{
    lxb_status_t status;
    lxb_dom_node_t *select, *node;
    lxb_html_document_t *document;
    lxb_html_option_element_t *option;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_style_init(document);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_parse(document, (const lxb_char_t *) html,
                                     strlen(html));
    test_eq(status, LXB_STATUS_OK);

    select = lxb_dom_interface_node(document->body)->first_child;
    test_ne(select, NULL);
    test_eq(select->local_name, LXB_TAG_SELECT);

    node = select->last_child;

    if (node->local_name == LXB_TAG_OPTGROUP) {
        node = node->first_child;
    }

    option = lxb_html_interface_option(node);
    test_eq(lxb_html_option_element_selectedness(option), false);

    change(select);

    test_eq(lxb_html_option_element_selectedness(option), true);

    lxb_style_destroy(document);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(select_remove_selected)
{
    TEST_CALL_ARGS(select_change, "<select><option selected>a<option>b"
                   "</select>", first_remove);

    TEST_CALL_ARGS(select_change, "<select><optgroup><option selected>a"
                   "</optgroup><option>b</select>", first_remove);
}
TEST_END

TEST_BEGIN(select_attributes)
{
    TEST_CALL_ARGS(select_change, "<select><option selected disabled>a"
                   "<option>b</select>", first_selected_remove);

    TEST_CALL_ARGS(select_change, "<select><option selected>a<option>b"
                   "</select>", last_selected_set);

    TEST_CALL_ARGS(select_change, "<select><optgroup disabled><option>a"
                   "</optgroup></select>", group_disabled_remove);

    TEST_CALL_ARGS(select_change, "<select size=2><option disabled>a"
                   "<option>b</select>", size_set);

    TEST_CALL_ARGS(select_change, "<select size=2><option disabled>a"
                   "<option>b</select>", size_remove);

    TEST_CALL_ARGS(select_change, "<select multiple><option disabled>a"
                   "<option>b</select>", multiple_remove);
}
TEST_END

int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(select_remove_selected);
    TEST_ADD(select_attributes);

    TEST_RUN("lexbor/style/select");
    TEST_RELEASE();
}
