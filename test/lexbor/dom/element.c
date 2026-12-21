/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/html/html.h>


static const lxb_char_t svg_ns[] = "http://www.w3.org/2000/svg";

static const lxb_char_t rect_str[] = "rect";
static const lxb_char_t svg_str[] = "svg";
static const lxb_char_t foreign_object_str[] = "foreignObject";


static lxb_dom_node_t *
next_element(lxb_dom_node_t *node, lxb_dom_node_t *root)
{
    do {
        if (node->first_child != NULL) {
            node = node->first_child;
        }
        else {
            while (node != root && node->next == NULL) {
                node = node->parent;
            }

            if (node == root) {
                return NULL;
            }

            node = node->next;
        }
    }
    while (node->type != LXB_DOM_NODE_TYPE_ELEMENT);

    return node;
}

TEST_BEGIN(prefix)
{
    size_t len;
    const lxb_char_t *prefix;
    lxb_dom_element_t *element;
    lxb_dom_document_t *dom_document;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    dom_document = lxb_dom_interface_document(document);

    element = lxb_dom_element_create(dom_document, rect_str,
                                     sizeof(rect_str) - 1,
                                     svg_ns, sizeof(svg_ns) - 1,
                                     svg_str, sizeof(svg_str) - 1,
                                     NULL, 0, false);
    test_ne(element, NULL);

    len = SIZE_MAX;

    prefix = lxb_dom_element_prefix(element, &len);
    test_ne(prefix, NULL);
    test_eq(len, sizeof(svg_str) - 1);
    test_eq_str_n(prefix, len, svg_str, sizeof(svg_str) - 1);

    lxb_dom_element_destroy(element);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(prefix_without)
{
    size_t len;
    const lxb_char_t *prefix;
    lxb_dom_element_t *element;
    lxb_dom_document_t *dom_document;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    dom_document = lxb_dom_interface_document(document);

    element = lxb_dom_element_create(dom_document, rect_str,
                                     sizeof(rect_str) - 1,
                                     svg_ns, sizeof(svg_ns) - 1,
                                     NULL, 0, NULL, 0, false);
    test_ne(element, NULL);

    len = SIZE_MAX;

    prefix = lxb_dom_element_prefix(element, &len);
    test_eq(prefix, NULL);
    test_eq(len, 0);

    lxb_dom_element_destroy(element);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(local_name_parse)
{
    size_t i, len;
    lxb_status_t status;
    lxb_dom_node_t *root, *node;
    const lxb_char_t *name;
    lxb_html_document_t *document;

    static const lxb_char_t html[] =
        "<svg><foreignObject></foreignObject><clippath></clippath>"
        "<feGaussianBlur/><rect/></svg>"
        "<math><mi></mi></math><DIV></DIV>";

    static const char *expected[] = {
        "html", "head", "body", "svg", "foreignObject", "clipPath",
        "feGaussianBlur", "rect", "math", "mi", "div"
    };

    static const size_t expected_length = sizeof(expected) / sizeof(char *);

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    i = 0;
    root = lxb_dom_interface_node(document);
    node = next_element(root, root);

    while (node != NULL) {
        test_ne(i, expected_length);

        name = lxb_dom_element_local_name(lxb_dom_interface_element(node),
                                          &len);
        test_eq_str_n(name, len, expected[i], strlen(expected[i]));

        i += 1;
        node = next_element(node, root);
    }

    test_eq(i, expected_length);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(local_name_prefix)
{
    size_t len;
    const lxb_char_t *name;
    lxb_dom_element_t *element;
    lxb_dom_document_t *dom_document;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    dom_document = lxb_dom_interface_document(document);

    element = lxb_dom_element_create(dom_document, foreign_object_str,
                                     sizeof(foreign_object_str) - 1,
                                     svg_ns, sizeof(svg_ns) - 1,
                                     svg_str, sizeof(svg_str) - 1,
                                     NULL, 0, false);
    test_ne(element, NULL);

    name = lxb_dom_element_local_name(element, &len);
    test_eq_str_n(name, len, foreign_object_str,
                  sizeof(foreign_object_str) - 1);

    name = lxb_dom_element_qualified_name(element, &len);
    test_eq_str_n(name, len, "svg:foreignObject", 17);

    lxb_dom_element_destroy(element);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(create_mixed_case)
{
    size_t len;
    const lxb_char_t *name;
    lxb_dom_element_t *element;
    lxb_dom_document_t *dom_document;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    dom_document = lxb_dom_interface_document(document);

    element = lxb_dom_element_create(dom_document, foreign_object_str,
                                     sizeof(foreign_object_str) - 1,
                                     svg_ns, sizeof(svg_ns) - 1,
                                     NULL, 0, NULL, 0, false);
    test_ne(element, NULL);

    name = lxb_dom_element_local_name(element, &len);
    test_eq_str_n(name, len, foreign_object_str,
                  sizeof(foreign_object_str) - 1);

    name = lxb_dom_element_qualified_name(element, &len);
    test_eq_str_n(name, len, foreign_object_str,
                  sizeof(foreign_object_str) - 1);

    name = lxb_dom_element_tag_name(element, &len);
    test_eq_str_n(name, len, foreign_object_str,
                  sizeof(foreign_object_str) - 1);

    lxb_dom_element_destroy(element);

    element = lxb_dom_document_create_element(dom_document,
                                              (const lxb_char_t *) "DiV", 3,
                                              NULL);
    test_ne(element, NULL);

    name = lxb_dom_element_local_name(element, &len);
    test_eq_str_n(name, len, "div", 3);

    name = lxb_dom_element_tag_name(element, &len);
    test_eq_str_n(name, len, "DIV", 3);

    lxb_dom_element_destroy(element);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(create_reserved_name)
{
    size_t len;
    lxb_tag_id_t tag_id;
    const lxb_char_t *name;
    lxb_dom_element_t *element;
    lxb_dom_document_t *dom_document;
    lxb_html_document_t *document;

    static const lxb_char_t html_ns[] = "http://www.w3.org/1999/xhtml";

    document = lxb_html_document_create();
    test_ne(document, NULL);

    dom_document = lxb_dom_interface_document(document);

    for (tag_id = 0; tag_id < LXB_TAG__BEGIN; tag_id++) {
        name = lxb_tag_name_by_id(tag_id, &len);
        test_ne(name, NULL);

        TEST_PRINTLN("%s", (const char *) name);

        element = lxb_dom_document_create_element(dom_document, name, len,
                                                  NULL);
        test_eq(element, NULL);

        element = lxb_dom_element_create(dom_document, name, len,
                                         html_ns, sizeof(html_ns) - 1,
                                         NULL, 0, NULL, 0, false);
        test_eq(element, NULL);

        element = lxb_dom_element_create(dom_document, name, len,
                                         svg_ns, sizeof(svg_ns) - 1,
                                         NULL, 0, NULL, 0, false);
        test_eq(element, NULL);

        element = lxb_dom_element_create(dom_document, name, len, NULL, 0,
                                         NULL, 0, NULL, 0, false);
        test_eq(element, NULL);
    }

    element = lxb_dom_document_create_element(dom_document,
                                              (const lxb_char_t *) "#TEXT", 5,
                                              NULL);
    test_eq(element, NULL);

    element = lxb_dom_document_create_element(dom_document,
                                              (const lxb_char_t *) "a", 1,
                                              NULL);
    test_ne(element, NULL);
    test_eq(element->node.type, LXB_DOM_NODE_TYPE_ELEMENT);

    lxb_dom_element_destroy(element);
    lxb_html_document_destroy(document);
}
TEST_END

static lxb_status_t
attr_step_failed(lxb_dom_element_t *element, lxb_dom_attr_id_t name,
                 const lxb_char_t *old_value, size_t old_len,
                 const lxb_char_t *value, size_t value_len, lxb_ns_id_t ns)
{
    return LXB_STATUS_ERROR;
}

static lxb_status_t
attr_step_ok(lxb_dom_element_t *element, lxb_dom_attr_id_t name,
             const lxb_char_t *old_value, size_t old_len,
             const lxb_char_t *value, size_t value_len, lxb_ns_id_t ns)
{
    return LXB_STATUS_OK;
}

TEST_BEGIN(set_attribute_step_failed)
{
    size_t len;
    lxb_dom_attr_t *attr, *title, *lang;
    const lxb_char_t *value;
    lxb_dom_element_t *element;
    lxb_dom_document_t *dom_document;
    lxb_html_document_t *document;

    static const lxb_dom_document_attr_mutation_cb_t steps = {
        .change = attr_step_failed,
        .append = attr_step_failed
    };

    document = lxb_html_document_create();
    test_ne(document, NULL);

    dom_document = lxb_dom_interface_document(document);
    dom_document->attr_mutation = &steps;

    element = lxb_dom_document_create_element(dom_document,
                                              (const lxb_char_t *) "div", 3,
                                              NULL);
    test_ne(element, NULL);

    attr = lxb_dom_element_set_attribute(element,
                                         (const lxb_char_t *) "title", 5,
                                         (const lxb_char_t *) "one", 3);
    test_eq(attr, NULL);

    title = lxb_dom_element_attr_by_name(element,
                                         (const lxb_char_t *) "title", 5);
    test_ne(title, NULL);

    attr = lxb_dom_element_set_attribute(element,
                                         (const lxb_char_t *) "title", 5,
                                         (const lxb_char_t *) "two", 3);
    test_eq(attr, NULL);

    attr = lxb_dom_element_set_attribute(element,
                                         (const lxb_char_t *) "lang", 4,
                                         (const lxb_char_t *) "en", 2);
    test_eq(attr, NULL);

    lang = lxb_dom_element_attr_by_name(element,
                                        (const lxb_char_t *) "lang", 4);
    test_ne(lang, NULL);
    test_ne(lang, title);

    test_eq(element->first_attr, title);
    test_eq(title->next, lang);
    test_eq(lang->next, NULL);
    test_eq(element->last_attr, lang);

    value = lxb_dom_element_get_attribute(element,
                                          (const lxb_char_t *) "title", 5,
                                          &len);
    test_eq_str_n(value, len, (const lxb_char_t *) "two", 3);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(set_attribute_old_value)
{
    size_t count;
    lxb_dom_attr_t *attr;
    lxb_dom_element_t *element;
    lxb_dom_document_t *dom_document;
    lxb_html_document_t *document;

    static const lxb_dom_document_attr_mutation_cb_t steps = {
        .change = attr_step_ok
    };

    document = lxb_html_document_create();
    test_ne(document, NULL);

    dom_document = lxb_dom_interface_document(document);
    dom_document->attr_mutation = &steps;

    element = lxb_dom_document_create_element(dom_document,
                                              (const lxb_char_t *) "div", 3,
                                              NULL);
    test_ne(element, NULL);

    attr = lxb_dom_element_set_attribute(element,
                                         (const lxb_char_t *) "title", 5,
                                         (const lxb_char_t *) "one", 3);
    test_ne(attr, NULL);

    count = lexbor_mraw_reference_count(dom_document->text);

    for (size_t i = 0; i < 10; i++) {
        attr = lxb_dom_element_set_attribute(element,
                                             (const lxb_char_t *) "title", 5,
                                             (const lxb_char_t *) "two", 3);
        test_ne(attr, NULL);
    }

    test_eq_size(lexbor_mraw_reference_count(dom_document->text), count);

    lxb_html_document_destroy(document);
}
TEST_END

int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(prefix);
    TEST_ADD(prefix_without);
    TEST_ADD(local_name_parse);
    TEST_ADD(local_name_prefix);
    TEST_ADD(create_mixed_case);
    TEST_ADD(create_reserved_name);
    TEST_ADD(set_attribute_step_failed);
    TEST_ADD(set_attribute_old_value);

    TEST_RUN("lexbor/dom/element");
    TEST_RELEASE();
}
