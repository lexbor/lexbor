/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/html/html.h>


typedef struct {
    const lxb_char_t *name;
    size_t           length;
}
test_name_t;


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

static lxb_dom_element_t *
element_by_tag(lxb_html_document_t *document, const char *name)
{
    lxb_dom_node_t *root, *node;

    root = lxb_dom_interface_node(document);
    node = next_element(root, root);

    while (node != NULL) {
        if (lxb_dom_node_name(node, NULL) != NULL
            && strcmp((const char *) lxb_dom_node_name(node, NULL), name) == 0)
        {
            return lxb_dom_interface_element(node);
        }

        node = next_element(node, root);
    }

    return NULL;
}

static size_t
local_names(lxb_dom_node_t *root, test_name_t *names, size_t size)
{
    size_t count;
    lxb_dom_attr_t *attr;
    lxb_dom_node_t *node;

    count = 0;
    node = next_element(root, root);

    while (node != NULL) {
        attr = lxb_dom_element_first_attribute(lxb_dom_interface_element(node));

        while (attr != NULL && count < size) {
            names[count].name = lxb_dom_attr_local_name(attr,
                                                        &names[count].length);
            count += 1;

            attr = lxb_dom_element_next_attribute(attr);
        }

        node = next_element(node, root);
    }

    return count;
}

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

TEST_BEGIN(local_name_parse)
{
    size_t i, count;
    lxb_status_t status;
    lxb_html_document_t *document;
    test_name_t names[16];

    static const lxb_char_t html[] =
        "<svg viewbox='1'><rect attributename='a'/></svg>"
        "<svg viewBox='1'><rect attributeName='a'/></svg>"
        "<math definitionurl='x'><mi definitionURL='y' viewbox='1'/></math>"
        "<svg xlink:href='u' xml:lang='en' xmlns:xlink='l'></svg>"
        "<div viewBox='1' definitionURL='x'></div>";

    static const char *expected[] = {
        "viewBox", "attributeName", "viewBox", "attributeName",
        "definitionURL", "definitionURL", "viewbox",
        "href", "lang", "xlink", "viewbox", "definitionurl"
    };

    static const size_t expected_length = sizeof(expected) / sizeof(char *);

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    count = local_names(lxb_dom_interface_node(document), names, 16);
    test_eq(count, expected_length);

    for (i = 0; i < count; i++) {
        test_eq_str_n(names[i].name, names[i].length,
                      expected[i], strlen(expected[i]));
    }

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(local_name_fragment)
{
    size_t count;
    lxb_status_t status;
    lxb_dom_node_t *root;
    lxb_dom_element_t *svg, *math;
    lxb_html_document_t *document;
    test_name_t names[2];

    static const lxb_char_t html[] = "<svg></svg><math></math>";
    static const lxb_char_t svg_html[] = "<rect viewbox='1'/>";
    static const lxb_char_t math_html[] = "<mi definitionurl='x'/>";

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    svg = element_by_tag(document, "svg");
    test_ne(svg, NULL);

    root = lxb_html_document_parse_fragment(document, svg, svg_html,
                                            sizeof(svg_html) - 1);
    test_ne(root, NULL);

    count = local_names(root, names, 2);
    test_eq(count, 1);
    test_eq_str_n(names[0].name, names[0].length, "viewBox", 7);

    lxb_dom_node_destroy_deep(root);

    math = element_by_tag(document, "math");
    test_ne(math, NULL);

    root = lxb_html_document_parse_fragment(document, math, math_html,
                                            sizeof(math_html) - 1);
    test_ne(root, NULL);

    count = local_names(root, names, 2);
    test_eq(count, 1);
    test_eq_str_n(names[0].name, names[0].length, "definitionURL", 13);

    lxb_dom_node_destroy_deep(root);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(local_name_set_attribute)
{
    size_t len;
    lxb_status_t status;
    lxb_dom_attr_t *attr;
    const lxb_char_t *local;
    lxb_dom_element_t *svg, *div;
    lxb_html_document_t *document;

    static const lxb_char_t html[] = "<svg></svg><div></div>";
    static const lxb_char_t name[] = "preserveAspectRatio";

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    svg = element_by_tag(document, "svg");
    test_ne(svg, NULL);

    attr = lxb_dom_element_set_attribute(svg, name, sizeof(name) - 1,
                                         (const lxb_char_t *) "none", 4);
    test_ne(attr, NULL);

    local = lxb_dom_attr_local_name(attr, &len);
    test_eq_str_n(local, len, "preserveAspectRatio", 19);

    div = element_by_tag(document, "DIV");
    test_ne(div, NULL);

    attr = lxb_dom_element_set_attribute(div, name, sizeof(name) - 1,
                                         (const lxb_char_t *) "none", 4);
    test_ne(attr, NULL);

    local = lxb_dom_attr_local_name(attr, &len);
    test_eq_str_n(local, len, "preserveaspectratio", 19);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(local_name_set_name)
{
    size_t len;
    lxb_status_t status;
    lxb_dom_attr_t *attr;
    const lxb_char_t *local;
    lxb_html_document_t *document;

    static const lxb_char_t name[] = "pathLength";

    document = lxb_html_document_create();
    test_ne(document, NULL);

    attr = lxb_dom_attr_interface_create(lxb_dom_interface_document(document));
    test_ne(attr, NULL);

    status = lxb_dom_attr_set_name(attr, name, sizeof(name) - 1, false);
    test_eq(status, LXB_STATUS_OK);

    local = lxb_dom_attr_local_name(attr, &len);
    test_eq_str_n(local, len, "pathLength", 10);

    lxb_dom_attr_interface_destroy(attr);

    attr = lxb_dom_attr_interface_create(lxb_dom_interface_document(document));
    test_ne(attr, NULL);

    status = lxb_dom_attr_set_name(attr, name, sizeof(name) - 1, true);
    test_eq(status, LXB_STATUS_OK);

    local = lxb_dom_attr_local_name(attr, &len);
    test_eq_str_n(local, len, "pathlength", 10);

    lxb_dom_attr_interface_destroy(attr);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(local_name_rename_prefixed)
{
    size_t len;
    lxb_status_t status;
    lxb_dom_attr_t *attr;
    const lxb_char_t *name;
    lxb_dom_element_t *svg;
    lxb_html_document_t *document;

    static const lxb_char_t html[] = "<svg xlink:href='u'></svg>";

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    svg = element_by_tag(document, "svg");
    test_ne(svg, NULL);

    attr = lxb_dom_element_first_attribute(svg);
    test_ne(attr, NULL);

    status = lxb_dom_attr_set_name(attr, (const lxb_char_t *) "a", 1, false);
    test_eq(status, LXB_STATUS_OK);

    name = lxb_dom_attr_local_name(attr, &len);
    test_eq_str_n(name, len, "a", 1);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(get_attribute_case)
{
    size_t len;
    lxb_status_t status;
    const lxb_char_t *value;
    lxb_dom_element_t *svg, *div;
    lxb_html_document_t *document;

    static const lxb_char_t html[] =
        "<svg viewBox='1' xlink:href='u'></svg><div data-x='2'></div>";

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    svg = element_by_tag(document, "svg");
    test_ne(svg, NULL);

    value = lxb_dom_element_get_attribute(svg, (const lxb_char_t *) "viewBox",
                                          7, &len);
    test_eq_str_n(value, len, "1", 1);

    value = lxb_dom_element_get_attribute(svg, (const lxb_char_t *) "viewbox",
                                          7, &len);
    test_eq(value, NULL);

    test_eq(lxb_dom_element_has_attribute(svg,
                                    (const lxb_char_t *) "VIEWBOX", 7), false);

    value = lxb_dom_element_get_attribute(svg,
                                          (const lxb_char_t *) "xlink:href",
                                          10, &len);
    test_eq_str_n(value, len, "u", 1);

    value = lxb_dom_element_get_attribute(svg, (const lxb_char_t *) "href",
                                          4, &len);
    test_eq(value, NULL);

    div = element_by_tag(document, "DIV");
    test_ne(div, NULL);

    value = lxb_dom_element_get_attribute(div, (const lxb_char_t *) "DATA-X",
                                          6, &len);
    test_eq_str_n(value, len, "2", 1);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(set_attribute_case)
{
    size_t len, count;
    lxb_status_t status;
    lxb_dom_attr_t *attr;
    const lxb_char_t *value;
    lxb_dom_element_t *svg, *div, *math;
    lxb_html_document_t *document;

    static const lxb_char_t html[] =
        "<svg viewBox='1' id='a'></svg><div data-x='1'></div><math></math>";

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    svg = element_by_tag(document, "svg");
    test_ne(svg, NULL);

    attr = lxb_dom_element_set_attribute(svg, (const lxb_char_t *) "viewbox",
                                         7, (const lxb_char_t *) "2", 1);
    test_ne(attr, NULL);

    value = lxb_dom_element_get_attribute(svg, (const lxb_char_t *) "viewBox",
                                          7, &len);
    test_eq_str_n(value, len, "1", 1);

    value = lxb_dom_element_get_attribute(svg, (const lxb_char_t *) "viewbox",
                                          7, &len);
    test_eq_str_n(value, len, "2", 1);

    attr = lxb_dom_element_set_attribute(svg, (const lxb_char_t *) "viewBox",
                                         7, (const lxb_char_t *) "3", 1);
    test_ne(attr, NULL);

    value = lxb_dom_element_get_attribute(svg, (const lxb_char_t *) "viewBox",
                                          7, &len);
    test_eq_str_n(value, len, "3", 1);

    status = lxb_dom_element_remove_attribute(svg,
                                         (const lxb_char_t *) "viewbox", 7);
    test_eq(status, LXB_STATUS_OK);

    value = lxb_dom_element_get_attribute(svg, (const lxb_char_t *) "viewBox",
                                          7, &len);
    test_eq_str_n(value, len, "3", 1);

    attr = lxb_dom_element_set_attribute(svg, (const lxb_char_t *) "ID",
                                         2, (const lxb_char_t *) "b", 1);
    test_ne(attr, NULL);

    value = lxb_dom_element_id(svg, &len);
    test_eq_str_n(value, len, "a", 1);

    value = lxb_dom_element_get_attribute(svg, (const lxb_char_t *) "ID",
                                          2, &len);
    test_eq_str_n(value, len, "b", 1);

    count = 0;
    attr = lxb_dom_element_first_attribute(svg);

    while (attr != NULL) {
        count += 1;
        attr = lxb_dom_element_next_attribute(attr);
    }

    test_eq(count, 3);

    div = element_by_tag(document, "DIV");
    test_ne(div, NULL);

    attr = lxb_dom_element_set_attribute(div, (const lxb_char_t *) "DATA-X",
                                         6, (const lxb_char_t *) "2", 1);
    test_ne(attr, NULL);
    test_eq(lxb_dom_element_first_attribute(div), attr);
    test_eq(lxb_dom_element_next_attribute(attr), NULL);

    value = lxb_dom_element_get_attribute(div, (const lxb_char_t *) "data-x",
                                          6, &len);
    test_eq_str_n(value, len, "2", 1);

    math = element_by_tag(document, "math");
    test_ne(math, NULL);

    attr = lxb_dom_element_set_attribute(math, (const lxb_char_t *) "id",
                                         2, (const lxb_char_t *) "m", 1);
    test_ne(attr, NULL);

    attr = lxb_dom_element_set_attribute(math, (const lxb_char_t *) "class",
                                         5, (const lxb_char_t *) "c", 1);
    test_ne(attr, NULL);

    value = lxb_dom_element_id(math, &len);
    test_eq_str_n(value, len, "m", 1);

    value = lxb_dom_element_get_attribute(math, (const lxb_char_t *) "id",
                                          2, &len);
    test_eq_str_n(value, len, "m", 1);

    value = lxb_dom_element_get_attribute(math, (const lxb_char_t *) "class",
                                          5, &len);
    test_eq_str_n(value, len, "c", 1);

    lxb_html_document_destroy(document);
}
TEST_END

int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(set_name_rename);
    TEST_ADD(local_name_parse);
    TEST_ADD(local_name_fragment);
    TEST_ADD(local_name_set_attribute);
    TEST_ADD(local_name_set_name);
    TEST_ADD(local_name_rename_prefixed);
    TEST_ADD(get_attribute_case);
    TEST_ADD(set_attribute_case);

    TEST_RUN("lexbor/dom/attr");
    TEST_RELEASE();
}
