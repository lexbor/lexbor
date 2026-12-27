/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <lexbor/style/style.h>
#include <lexbor/html/interfaces/option_element.h>
#include <unit/test.h>


TEST_BEGIN_ARGS(remove_first, const char *html)
{
    lxb_status_t status;
    lxb_dom_node_t *select;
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

    option = lxb_html_interface_option(select->last_child);
    test_eq(lxb_html_option_element_selectedness(option), false);

    lxb_dom_node_remove(select->first_child);

    test_eq(lxb_html_option_element_selectedness(option), true);

    lxb_style_destroy(document);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(select_remove_selected)
{
    TEST_CALL_ARGS(remove_first, "<select><option selected>a<option>b"
                   "</select>");

    TEST_CALL_ARGS(remove_first, "<select><optgroup><option selected>a"
                   "</optgroup><option>b</select>");
}
TEST_END

int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(select_remove_selected);

    TEST_RUN("lexbor/style/select");
    TEST_RELEASE();
}
