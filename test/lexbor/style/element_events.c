/*
 * Copyright (C) 2023-2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <lexbor/style/style.h>
#include <lexbor/selectors/selectors.h>
#include <unit/test.h>


TEST_BEGIN(styles)
{
    lxb_status_t status;
    lexbor_str_t out;
    lxb_dom_attr_t *attr;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;
    lxb_html_element_t *np, *div;
    lxb_html_document_t *document;
    lxb_dom_collection_t *collection;

    /* HTML Data. */

    static const lexbor_str_t html = lexbor_str("<div class=father>"
                                                "<p class=best'>a</p>"
                                                "<p>b</p>"
                                                "<s>c</s>"
                                                "</div>");
    /* StyleSheet Data. */

    static const lexbor_str_t slctrs = lexbor_str("div.father {width: 30%}"
                                                  "div.father p.best {width: 20px; height: 10pt}");

    /* Other Data. */

    static const lexbor_str_t father_str = lexbor_str("father");
    static const lexbor_str_t p_str = lexbor_str("p");

    static const lexbor_str_t class_str = lexbor_str("class");
    static const lexbor_str_t best_str = lexbor_str("best");

    static const lexbor_str_t style_name = lexbor_str("style");
    static const lexbor_str_t style_value = lexbor_str("height: 100px");

    static const lexbor_str_t res_str = lexbor_str("height: 100px; width: 20px");
    static const lexbor_str_t attr_rm_str = lexbor_str("height: 10pt; width: 20px");
    static const lexbor_str_t el_rm_str = lexbor_str("height: 100px");

    /* Create HTML Document. */

    document = lxb_html_document_create();
    test_ne(document, NULL);

    /* Init all CSS objects and momory for Document. */

    status = lxb_style_init(document);
    test_eq(status, LXB_STATUS_OK);

    /* Parse HTML. */

    status = lxb_html_document_parse(document, html.data, html.length);
    test_eq(status, LXB_STATUS_OK);

    /* Create CSS parser. */

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(parser->memory);
    status = lxb_css_stylesheet_parse(sst, parser, slctrs.data, slctrs.length);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_stylesheet_attach(document, sst);
    test_eq(status, LXB_STATUS_OK);

    /* Find HTML nodes by CSS Selectors. */

    collection = lxb_dom_collection_make(lxb_dom_interface_document(document),
                                         16);
    test_ne(collection, NULL);

    status = lxb_dom_node_by_class_name(lxb_dom_interface_node(document),
                                        collection, father_str.data,
                                        father_str.length);
    test_eq(status, LXB_STATUS_OK);
    test_ne(lxb_dom_collection_length(collection), 0);

    div = lxb_html_interface_element(lxb_dom_collection_node(collection, 0));

    /* Create new element and append in to div as child. */

    np = lxb_html_document_create_element(document, p_str.data, p_str.length,
                                          NULL);
    test_ne(np, NULL);

    attr = lxb_dom_element_set_attribute(lxb_dom_interface_element(np),
                                         class_str.data, class_str.length,
                                         best_str.data, best_str.length);
    test_ne(attr, NULL);

    attr = lxb_dom_element_set_attribute(lxb_dom_interface_element(np),
                                         style_name.data, style_name.length,
                                         style_value.data, style_value.length);
    test_ne(attr, NULL);

    lxb_html_element_insert_child(div, np);

    /* Tests. */

    out.data = NULL;
    status = lxb_html_element_style_serialize_str(np, &out,
                                                  LXB_DOM_ELEMENT_STYLE_OPT_UNDEF);
    test_eq(status, LXB_STATUS_OK);

    test_eq_str_n(out.data, out.length, res_str.data, res_str.length);

    /* Remove. */

    status = lxb_dom_element_attr_remove(lxb_dom_interface_element(np), attr);
    test_eq(status, LXB_STATUS_OK);

    out.length = 0;
    status = lxb_html_element_style_serialize_str(np, &out,
                                                  LXB_DOM_ELEMENT_STYLE_OPT_UNDEF);
    test_eq(status, LXB_STATUS_OK);

    test_eq_str_n(out.data, out.length, attr_rm_str.data, attr_rm_str.length);

    /* Insert back. */

    status = lxb_dom_element_attr_append(lxb_dom_interface_element(np), attr);
    test_eq(status, LXB_STATUS_OK);

    out.length = 0;
    status = lxb_html_element_style_serialize_str(np, &out,
                                                  LXB_DOM_ELEMENT_STYLE_OPT_UNDEF);
    test_eq(status, LXB_STATUS_OK);

    test_eq_str_n(out.data, out.length, res_str.data, res_str.length);

    /* Remove element. */

    lxb_dom_node_remove(lxb_dom_interface_node(np));

    out.length = 0;
    status = lxb_html_element_style_serialize_str(np, &out,
                                                  LXB_DOM_ELEMENT_STYLE_OPT_UNDEF);
    test_eq(status, LXB_STATUS_OK);

    test_eq_str_n(out.data, out.length, el_rm_str.data, el_rm_str.length);

    /* Insert back. */

    lxb_html_element_insert_child(div, np);

    out.length = 0;
    status = lxb_html_element_style_serialize_str(np, &out,
                                                  LXB_DOM_ELEMENT_STYLE_OPT_UNDEF);
    test_eq(status, LXB_STATUS_OK);

    test_eq_str_n(out.data, out.length, res_str.data, res_str.length);

    /* Destroy resources. */

    (void) lxb_dom_collection_destroy(collection, true);
    (void) lxb_css_stylesheet_destroy(sst, true);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_style_destroy(document);
    (void) lxb_html_document_destroy(document);

    return EXIT_SUCCESS;
}
TEST_END

TEST_BEGIN(destroy_element_with_inline_style)
{
    lxb_status_t status;
    lxb_dom_attr_t *attr;
    lxb_html_element_t *element;
    lxb_html_document_t *document;

    static const lexbor_str_t div_str = lexbor_str("div");
    static const lexbor_str_t style_str = lexbor_str("style");
    static const lexbor_str_t inline_str = lexbor_str("display: flex;");

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_style_init(document);
    test_eq(status, LXB_STATUS_OK);

    element = lxb_html_document_create_element(document, div_str.data,
                                               div_str.length, NULL);
    test_ne(element, NULL);

    attr = lxb_dom_element_set_attribute(lxb_dom_interface_element(element),
                                         style_str.data, style_str.length,
                                         inline_str.data, inline_str.length);
    test_ne(attr, NULL);

    lxb_dom_document_destroy_interface(lxb_dom_interface_node(element));

    (void) lxb_style_destroy(document);
    (void) lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(destroy_elements)
{
    lxb_status_t status;
    lxb_html_element_t *body, *container, *box1, *box2;
    lxb_html_document_t *document;

    static const lexbor_str_t style_str = lexbor_str("margin-top: 10px; margin-right: 20px;"
                                                     "margin-bottom: 30px; margin-left: 40px;");
    static const lexbor_str_t body_str = lexbor_str("body");
    static const lexbor_str_t div_str = lexbor_str("div");

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_style_init(document);
    test_eq(status, LXB_STATUS_OK);

    /* Create container div. */
    body = lxb_html_document_create_element(document, body_str.data,
                                            body_str.length, NULL);
    test_ne(body, NULL);

    document->body = lxb_html_interface_body(body);

    /* Create container div. */
    container = lxb_html_document_create_element(document, div_str.data,
                                                 div_str.length, NULL);
    test_ne(container, NULL);

    /* Create box1. */
    box1 = lxb_html_document_create_element(document, div_str.data,
                                            div_str.length, NULL);
    test_ne(box1, NULL);

    status = lxb_html_element_style_parse(box1, style_str.data,
                                          style_str.length);
    test_eq(status, LXB_STATUS_OK);

    /* Insert box1 into container. */
    lxb_dom_node_insert_child(lxb_dom_interface_node(container),
                              lxb_dom_interface_node(box1));

    /* Create box2. */
    box2 = lxb_html_document_create_element(document, div_str.data,
                                            div_str.length, NULL);
    test_ne(box2, NULL);

    status = lxb_html_element_style_parse(box2, style_str.data,
                                          style_str.length);
    test_eq(status, LXB_STATUS_OK);

    /* Insert box2 into container. */
    lxb_dom_node_insert_child(lxb_dom_interface_node(container),
                              lxb_dom_interface_node(box2));

    /* Insert container into body. */
    lxb_dom_node_insert_child(lxb_dom_interface_node(body),
                              lxb_dom_interface_node(container));

    /* Now destroy boxes. */
    lxb_dom_node_destroy(lxb_dom_interface_node(box1));
    lxb_dom_node_destroy(lxb_dom_interface_node(box2));

    /* Destroy all. */
    lxb_dom_node_destroy(lxb_dom_interface_node(document->body));
    lxb_style_destroy(document);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(change_inline_style_without_declarations)
{
    size_t length;
    lexbor_str_t str;
    lxb_status_t status;
    lxb_dom_attr_t *attr;
    lxb_dom_node_t *body;
    lxb_dom_element_t *div;
    lxb_html_document_t *document;

    static const lexbor_str_t color = lexbor_str("color");
    static const lexbor_str_t style = lexbor_str("style");
    static const lexbor_str_t value = lexbor_str("color: red");
    static const lexbor_str_t expected = lexbor_str("<div style=\"color: red\">");

    static const lexbor_str_t html[] = {
        lexbor_str("<div style=';'></div>"),
        lexbor_str("<div style=' '></div>"),
        lexbor_str("<div style='/**/'></div>"),
        lexbor_str("<div style='color: blue'></div>")
    };

    length = sizeof(html) / sizeof(lexbor_str_t);

    for (size_t i = 0; i < length * 2; i++) {
        document = lxb_html_document_create();

        status = lxb_style_init(document);
        test_eq(status, LXB_STATUS_OK);

        status = lxb_html_document_parse(document, html[i % length].data,
                                         html[i % length].length);
        test_eq(status, LXB_STATUS_OK);

        body = lxb_dom_interface_node(lxb_html_document_body_element(document));
        div = lxb_dom_interface_element(lxb_dom_node_first_child(body));

        lxb_dom_element_style_remove_by_name(div, color.data, color.length);
        test_eq(div->style, NULL);

        if (i >= length) {
            status = lxb_dom_element_remove_attribute(div, style.data,
                                                      style.length);
            test_eq(status, LXB_STATUS_OK);
            test_eq(div->list, NULL);
        }

        attr = lxb_dom_element_set_attribute(div, style.data, style.length,
                                             value.data, value.length);
        test_ne(attr, NULL);
        test_eq(div->first_attr, attr);

        str.data = NULL;
        status = lxb_html_serialize_str(lxb_dom_interface_node(div), &str);
        test_eq(status, LXB_STATUS_OK);
        test_eq_str_n(str.data, str.length, expected.data, expected.length);

        str.data = NULL;
        status = lxb_dom_element_style_serialize_str(div, &str,
                                                     LXB_DOM_ELEMENT_STYLE_OPT_UNDEF);
        test_eq(status, LXB_STATUS_OK);
        test_eq_str_n(str.data, str.length, value.data, value.length);

        lxb_style_destroy(document);
        lxb_html_document_destroy(document);
    }
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(styles);
    TEST_ADD(destroy_element_with_inline_style);
    TEST_ADD(destroy_elements);
    TEST_ADD(change_inline_style_without_declarations);

    TEST_RUN("lexbor/style/element_events");
    TEST_RELEASE();
}
