/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/html/html.h>


static const lexbor_str_t html = lexbor_str("<p>x");


static lxb_dom_node_t *
test_element(lxb_html_document_t *document, const char *name)
{
    lxb_html_element_t *element;

    element = lxb_html_document_create_element(document,
                                               (const lxb_char_t *) name,
                                               strlen(name), NULL);

    return lxb_dom_interface_node(element);
}

static lxb_dom_node_t *
test_math_element(lxb_html_document_t *document, const char *name)
{
    lxb_dom_element_t *element;

    static const lexbor_str_t ns = lexbor_str("http://www.w3.org/1998/Math/"
                                              "MathML");

    element = lxb_dom_element_create(&document->dom_document,
                                     (const lxb_char_t *) name, strlen(name),
                                     ns.data, ns.length, NULL, 0, NULL, 0,
                                     true);

    return lxb_dom_interface_node(element);
}


TEST_BEGIN(head_body_parsed)
{
    lxb_status_t status;
    lxb_dom_node_t *element;
    lxb_html_document_t *document;

    static const lexbor_str_t frameset = lexbor_str("<frameset></frameset>");

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    element = lxb_dom_interface_node(document)->last_child;

    test_eq(lxb_dom_interface_node(lxb_html_document_head_element(document)),
            element->first_child);
    test_eq(lxb_dom_interface_node(lxb_html_document_body_element(document)),
            element->last_child);

    status = lxb_html_document_parse(document, frameset.data, frameset.length);
    test_eq(status, LXB_STATUS_OK);

    element = lxb_dom_interface_node(document)->last_child;

    test_eq(element->last_child->local_name, LXB_TAG_FRAMESET);
    test_eq(lxb_dom_interface_node(lxb_html_document_body_element(document)),
            element->last_child);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(head_body_built)
{
    lxb_dom_node_t *root, *element, *head, *body, *math;
    lxb_dom_exception_code_t code;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    root = lxb_dom_interface_node(document);

    element = test_element(document, "html");
    test_ne(element, NULL);

    head = test_element(document, "head");
    test_ne(head, NULL);

    body = test_element(document, "body");
    test_ne(body, NULL);

    math = test_math_element(document, "html");
    test_ne(math, NULL);

    code = lxb_dom_node_append_child(element, head);
    test_eq(code, LXB_DOM_EXCEPTION_OK);

    code = lxb_dom_node_append_child(element, body);
    test_eq(code, LXB_DOM_EXCEPTION_OK);

    test_eq(lxb_html_document_head_element(document), NULL);
    test_eq(lxb_html_document_body_element(document), NULL);

    code = lxb_dom_node_append_child(root, element);
    test_eq(code, LXB_DOM_EXCEPTION_OK);

    test_eq(lxb_dom_interface_node(lxb_html_document_head_element(document)),
            head);
    test_eq(lxb_dom_interface_node(lxb_html_document_body_element(document)),
            body);

    lxb_dom_node_remove(element);

    code = lxb_dom_node_append_child(math, head);
    test_eq(code, LXB_DOM_EXCEPTION_OK);

    code = lxb_dom_node_append_child(math, body);
    test_eq(code, LXB_DOM_EXCEPTION_OK);

    code = lxb_dom_node_append_child(root, math);
    test_eq(code, LXB_DOM_EXCEPTION_OK);

    test_eq(lxb_html_document_head_element(document), NULL);
    test_eq(lxb_html_document_body_element(document), NULL);

    lxb_dom_node_destroy_deep(element);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(head_body_removed)
{
    lxb_status_t status;
    lxb_dom_node_t *element, *head, *body;
    lxb_dom_exception_code_t code;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    element = lxb_dom_interface_node(document)->last_child;
    head = lxb_dom_interface_node(lxb_html_document_head_element(document));
    body = lxb_dom_interface_node(lxb_html_document_body_element(document));

    lxb_dom_node_remove(head);
    test_eq(lxb_html_document_head_element(document), NULL);
    test_eq(lxb_dom_interface_node(lxb_html_document_body_element(document)),
            body);

    lxb_dom_node_remove(body);
    test_eq(lxb_html_document_body_element(document), NULL);

    code = lxb_dom_node_append_child(element, body);
    test_eq(code, LXB_DOM_EXCEPTION_OK);
    test_eq(lxb_dom_interface_node(lxb_html_document_body_element(document)),
            body);
    test_eq(lxb_html_document_head_element(document), NULL);

    code = lxb_dom_node_insert_before_spec(element, head, body);
    test_eq(code, LXB_DOM_EXCEPTION_OK);
    test_eq(lxb_dom_interface_node(lxb_html_document_head_element(document)),
            head);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(head_body_destroyed)
{
    lxb_status_t status;
    lxb_dom_node_t *element, *node;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    node = lxb_dom_interface_node(lxb_html_document_head_element(document));
    lxb_dom_node_destroy_deep(node);

    test_eq(lxb_html_document_head_element(document), NULL);
    test_ne(lxb_html_document_body_element(document), NULL);

    node = lxb_dom_interface_node(lxb_html_document_body_element(document));
    lxb_dom_node_destroy_deep(node);

    test_eq(lxb_html_document_body_element(document), NULL);

    element = lxb_dom_interface_node(document)->last_child;
    test_eq(element->first_child, NULL);

    lxb_dom_node_destroy_deep(element);
    test_eq(lxb_dom_document_element(&document->dom_document), NULL);
    test_eq(lxb_html_document_head_element(document), NULL);
    test_eq(lxb_html_document_body_element(document), NULL);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(inner_html)
{
    lxb_status_t status;
    lxb_dom_node_t *element, *head, *body;
    lxb_html_element_t *res;
    lxb_html_document_t *document;

    static const lexbor_str_t inner = lexbor_str("<body>y");

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    element = lxb_dom_interface_node(document)->last_child;
    head = lxb_dom_interface_node(lxb_html_document_head_element(document));
    body = lxb_dom_interface_node(lxb_html_document_body_element(document));

    lxb_dom_node_remove(head);
    lxb_dom_node_remove(body);

    res = lxb_html_element_inner_html_set(lxb_html_interface_element(element),
                                          inner.data, inner.length);
    test_ne(res, NULL);

    test_ne(element->first_child, NULL);
    test_ne(element->first_child, head);
    test_eq(element->first_child->local_name, LXB_TAG_HEAD);
    test_eq(lxb_dom_interface_node(lxb_html_document_head_element(document)),
            element->first_child);

    test_ne(element->last_child, body);
    test_eq(element->last_child->local_name, LXB_TAG_BODY);
    test_eq(lxb_dom_interface_node(lxb_html_document_body_element(document)),
            element->last_child);

    lxb_dom_node_destroy_deep(head);
    lxb_dom_node_destroy_deep(body);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(title_set_inner_html)
{
    size_t len;
    lxb_status_t status;
    lxb_dom_node_t *element, *head;
    const lxb_char_t *title;
    lxb_html_element_t *res;
    lxb_html_document_t *document;

    static const lexbor_str_t inner = lexbor_str("<body>y");

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    element = lxb_dom_interface_node(document)->last_child;

    res = lxb_html_element_inner_html_set(lxb_html_interface_element(element),
                                          inner.data, inner.length);
    test_ne(res, NULL);

    status = lxb_html_document_title_set(document, (const lxb_char_t *) "t", 1);
    test_eq(status, LXB_STATUS_OK);

    head = lxb_dom_interface_node(lxb_html_document_head_element(document));
    test_eq(head, element->first_child);
    test_ne(head->first_child, NULL);
    test_eq(head->first_child->local_name, LXB_TAG_TITLE);

    title = lxb_html_document_title(document, &len);
    test_ne(title, NULL);
    test_eq_str_n(title, len, "t", 1);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(title_set_head_removed)
{
    size_t len;
    lxb_status_t status;
    lxb_dom_node_t *element, *head;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    element = lxb_dom_interface_node(document)->last_child;
    head = lxb_dom_interface_node(lxb_html_document_head_element(document));

    lxb_dom_node_remove(head);

    status = lxb_html_document_title_set(document, (const lxb_char_t *) "t", 1);
    test_eq(status, LXB_STATUS_OK);

    test_eq(head->first_child, NULL);
    test_eq(element->first_child, element->last_child);
    test_eq(lxb_html_document_title(document, &len), NULL);

    lxb_dom_node_destroy_deep(head);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(title_set_without_head)
{
    size_t len;
    lxb_status_t status;
    lxb_dom_node_t *root, *element, *title_node;
    const lxb_char_t *title;
    lxb_dom_exception_code_t code;
    lxb_html_document_t *document;

    static const lexbor_str_t data = lexbor_str("<p>x<title>a</title>");

    document = lxb_html_document_create();
    test_ne(document, NULL);

    root = lxb_dom_interface_node(document);

    element = test_element(document, "html");
    test_ne(element, NULL);

    title_node = test_element(document, "title");
    test_ne(title_node, NULL);

    code = lxb_dom_node_append_child(element, title_node);
    test_eq(code, LXB_DOM_EXCEPTION_OK);

    code = lxb_dom_node_append_child(root, element);
    test_eq(code, LXB_DOM_EXCEPTION_OK);

    status = lxb_html_document_title_set(document, (const lxb_char_t *) "t", 1);
    test_eq(status, LXB_STATUS_OK);

    test_eq(element->first_child, title_node);
    test_eq(element->last_child, title_node);

    title = lxb_html_document_title(document, &len);
    test_ne(title, NULL);
    test_eq_str_n(title, len, "t", 1);

    status = lxb_html_document_parse(document, data.data, data.length);
    test_eq(status, LXB_STATUS_OK);

    element = lxb_dom_interface_node(lxb_html_document_head_element(document));
    lxb_dom_node_destroy_deep(element);

    status = lxb_html_document_title_set(document, (const lxb_char_t *) "b", 1);
    test_eq(status, LXB_STATUS_OK);

    title = lxb_html_document_title(document, &len);
    test_ne(title, NULL);
    test_eq_str_n(title, len, "b", 1);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(title_set_not_html)
{
    size_t len;
    lxb_status_t status;
    lxb_dom_node_t *root, *element, *head, *title_node, *math;
    const lxb_char_t *title;
    lxb_dom_exception_code_t code;
    lxb_html_document_t *document;

    static const lexbor_str_t data = lexbor_str("<title>a</title>");

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, data.data, data.length);
    test_eq(status, LXB_STATUS_OK);

    root = lxb_dom_interface_node(document);
    element = root->last_child;
    head = element->first_child;
    title_node = head->first_child;

    test_eq(title_node->local_name, LXB_TAG_TITLE);

    lxb_dom_node_remove(element);

    status = lxb_html_document_title_set(document, (const lxb_char_t *) "b", 1);
    test_eq(status, LXB_STATUS_OK);

    test_eq(head->first_child, title_node);
    test_eq(head->last_child, title_node);
    test_eq(lxb_html_document_title(document, &len), NULL);

    math = test_math_element(document, "math");
    test_ne(math, NULL);

    code = lxb_dom_node_append_child(math, element);
    test_eq(code, LXB_DOM_EXCEPTION_OK);

    code = lxb_dom_node_append_child(root, math);
    test_eq(code, LXB_DOM_EXCEPTION_OK);

    status = lxb_html_document_title_set(document, (const lxb_char_t *) "b", 1);
    test_eq(status, LXB_STATUS_OK);

    test_eq(head->first_child, title_node);
    test_eq(head->last_child, title_node);

    title = lxb_html_document_title(document, &len);
    test_ne(title, NULL);
    test_eq_str_n(title, len, "a", 1);

    lxb_html_document_destroy(document);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(head_body_parsed);
    TEST_ADD(head_body_built);
    TEST_ADD(head_body_removed);
    TEST_ADD(head_body_destroyed);
    TEST_ADD(inner_html);
    TEST_ADD(title_set_inner_html);
    TEST_ADD(title_set_head_removed);
    TEST_ADD(title_set_without_head);
    TEST_ADD(title_set_not_html);

    TEST_RUN("lexbor/html/document");
    TEST_RELEASE();
}
