/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/html/html.h>
#include <lexbor/dom/dom.h>


static const lexbor_str_t html = lexbor_str("<!DOCTYPE html><p>x");


TEST_BEGIN(element_removed)
{
    lxb_status_t status;
    lxb_dom_node_t *root, *element;
    lxb_dom_document_t *dom_doc;
    lxb_dom_exception_code_t code;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    dom_doc = lxb_dom_interface_document(document);
    root = lxb_dom_interface_node(document);
    element = root->last_child;

    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            element);

    lxb_dom_node_remove(element);
    test_eq(lxb_dom_document_element(dom_doc), NULL);

    code = lxb_dom_node_append_child(root, element);
    test_eq(code, LXB_DOM_EXCEPTION_OK);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            element);

    code = lxb_dom_node_remove_child(root, element);
    test_eq(code, LXB_DOM_EXCEPTION_OK);
    test_eq(lxb_dom_document_element(dom_doc), NULL);

    lxb_dom_node_insert_after_wo_events(root->first_child, element);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            element);

    lxb_dom_node_remove_wo_events(element);
    test_eq(lxb_dom_document_element(dom_doc), NULL);

    lxb_dom_node_insert_child_wo_events(root, element);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            element);

    lxb_dom_node_destroy_deep(element);
    test_eq(lxb_dom_document_element(dom_doc), NULL);
    test_eq(root->first_child, root->last_child);
    test_eq(root->first_child->type, LXB_DOM_NODE_TYPE_DOCUMENT_TYPE);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(doctype_removed)
{
    lxb_status_t status;
    lxb_dom_node_t *root, *doctype, *element;
    lxb_dom_document_t *dom_doc;
    lxb_dom_exception_code_t code;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    dom_doc = lxb_dom_interface_document(document);
    root = lxb_dom_interface_node(document);
    doctype = root->first_child;
    element = root->last_child;

    test_eq(lxb_dom_interface_node(dom_doc->doctype), doctype);

    lxb_dom_node_remove(doctype);
    test_eq(dom_doc->doctype, NULL);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            element);

    code = lxb_dom_node_insert_before_spec(root, doctype, element);
    test_eq(code, LXB_DOM_EXCEPTION_OK);
    test_eq(lxb_dom_interface_node(dom_doc->doctype), doctype);

    lxb_dom_node_remove_wo_events(doctype);
    test_eq(dom_doc->doctype, NULL);

    lxb_dom_node_insert_before_wo_events(element, doctype);
    test_eq(lxb_dom_interface_node(dom_doc->doctype), doctype);
    test_eq(root->first_child, doctype);

    lxb_dom_node_destroy_deep(doctype);
    test_eq(dom_doc->doctype, NULL);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            element);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(inserted)
{
    lxb_dom_node_t *root, *element, *doctype;
    lxb_dom_element_t *html_el;
    lxb_dom_document_t *dom_doc;
    lxb_dom_exception_code_t code;
    lxb_html_document_t *document;
    lxb_dom_document_type_t *dtype;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    dom_doc = lxb_dom_interface_document(document);
    root = lxb_dom_interface_node(document);

    test_eq(lxb_dom_document_element(dom_doc), NULL);
    test_eq(dom_doc->doctype, NULL);

    html_el = lxb_dom_document_create_element(dom_doc,
                                              (const lxb_char_t *) "html", 4,
                                              NULL);
    test_ne(html_el, NULL);

    dtype = lxb_dom_document_type_create(dom_doc, (const lxb_char_t *) "html",
                                         4, NULL, 0, NULL, 0, &code);
    test_ne(dtype, NULL);

    element = lxb_dom_interface_node(html_el);
    doctype = lxb_dom_interface_node(dtype);

    lxb_dom_node_insert_child(root, element);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            element);

    lxb_dom_node_insert_before(element, doctype);
    test_eq(lxb_dom_interface_node(dom_doc->doctype), doctype);

    lxb_dom_node_remove(element);
    test_eq(lxb_dom_document_element(dom_doc), NULL);

    lxb_dom_node_insert_after(doctype, element);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            element);
    test_eq(lxb_dom_interface_node(dom_doc->doctype), doctype);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(second_inserted_and_removed)
{
    lxb_status_t status;
    lxb_dom_node_t *root, *element, *doctype, *other;
    lxb_dom_document_t *dom_doc;
    lxb_dom_exception_code_t code;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    dom_doc = lxb_dom_interface_document(document);
    root = lxb_dom_interface_node(document);
    doctype = root->first_child;
    element = root->last_child;

    other = lxb_dom_interface_node(lxb_dom_document_create_element(dom_doc,
                                       (const lxb_char_t *) "html", 4, NULL));
    test_ne(other, NULL);

    lxb_dom_node_insert_child(root, other);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            element);

    lxb_dom_node_remove(other);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            element);

    lxb_dom_node_insert_before(element, other);
    lxb_dom_node_remove(element);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            other);

    lxb_dom_node_insert_after(other, element);
    lxb_dom_node_remove(other);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_doc)),
            element);

    lxb_dom_node_destroy(other);

    other = lxb_dom_interface_node(lxb_dom_document_type_create(dom_doc,
                                       (const lxb_char_t *) "html", 4,
                                       NULL, 0, NULL, 0, &code));
    test_ne(other, NULL);

    lxb_dom_node_insert_before(element, other);
    lxb_dom_node_remove(other);
    test_eq(lxb_dom_interface_node(dom_doc->doctype), doctype);

    lxb_dom_node_insert_before(element, other);
    lxb_dom_node_remove(doctype);
    test_eq(lxb_dom_interface_node(dom_doc->doctype), other);

    lxb_dom_node_remove(other);
    test_eq(dom_doc->doctype, NULL);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(clone_shallow)
{
    lxb_status_t status;
    lxb_dom_node_t *clone;
    lxb_dom_document_t *dom_clone;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    clone = lxb_dom_node_clone(lxb_dom_interface_node(document), false);
    test_ne(clone, NULL);

    dom_clone = lxb_dom_interface_document(clone);

    test_eq(clone->first_child, NULL);
    test_eq(dom_clone->doctype, NULL);
    test_eq(lxb_dom_document_element(dom_clone), NULL);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(clone_deep)
{
    lxb_status_t status;
    lxb_dom_node_t *root, *clone;
    lxb_dom_document_t *dom_doc, *dom_clone;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    dom_doc = lxb_dom_interface_document(document);
    root = lxb_dom_interface_node(document);

    clone = lxb_dom_node_clone(root, true);
    test_ne(clone, NULL);

    dom_clone = lxb_dom_interface_document(clone);

    test_ne(clone->first_child, NULL);
    test_ne(clone->first_child, root->first_child);
    test_eq(clone->first_child->type, LXB_DOM_NODE_TYPE_DOCUMENT_TYPE);
    test_eq(lxb_dom_interface_node(dom_clone->doctype), clone->first_child);

    test_ne(clone->last_child, root->last_child);
    test_eq(clone->last_child->type, LXB_DOM_NODE_TYPE_ELEMENT);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_clone)),
            clone->last_child);

    lxb_dom_node_destroy_deep(root->first_child);
    lxb_dom_node_destroy_deep(root->last_child);

    test_eq(dom_doc->doctype, NULL);
    test_eq(lxb_dom_document_element(dom_doc), NULL);

    test_eq(lxb_dom_interface_node(dom_clone->doctype), clone->first_child);
    test_eq(lxb_dom_interface_node(lxb_dom_document_element(dom_clone)),
            clone->last_child);

    lxb_html_document_destroy(document);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(element_removed);
    TEST_ADD(doctype_removed);
    TEST_ADD(inserted);
    TEST_ADD(second_inserted_and_removed);
    TEST_ADD(clone_shallow);
    TEST_ADD(clone_deep);

    TEST_RUN("lexbor/dom/document");
    TEST_RELEASE();
}
