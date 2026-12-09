/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/html/html.h>


TEST_BEGIN(set_name_rename)
{
    size_t len;
    lxb_status_t status;
    lxb_dom_attr_t *attr;
    const lxb_char_t *name;
    lxb_html_document_t *document;

    static const lxb_char_t first[] = "pathLength";
    static const lxb_char_t second[] = "Width";

    document = lxb_html_document_create();
    test_ne(document, NULL);

    attr = lxb_dom_attr_interface_create(lxb_dom_interface_document(document));
    test_ne(attr, NULL);

    status = lxb_dom_attr_set_name(attr, first, sizeof(first) - 1, false);
    test_eq(status, LXB_STATUS_OK);

    name = lxb_dom_attr_qualified_name(attr, &len);
    test_eq_str_n(name, len, "pathLength", 10);

    status = lxb_dom_attr_set_name(attr, second, sizeof(second) - 1, true);
    test_eq(status, LXB_STATUS_OK);

    name = lxb_dom_attr_qualified_name(attr, &len);
    test_eq_str_n(name, len, "width", 5);

    lxb_dom_attr_interface_destroy(attr);
    lxb_html_document_destroy(document);
}
TEST_END

int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(set_name_rename);

    TEST_RUN("lexbor/dom/attr");
    TEST_RELEASE();
}
