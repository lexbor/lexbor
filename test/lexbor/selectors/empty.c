/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include "helper.h"


static const test_selector_case_t cases[] = {
    {
        "<!doctype html>"
        "<p id=a></p><p id=b><!--c--></p><p id=c><?pi x?></p>"
        "<p id=d> </p><p id=e>\t \n</p><p id=f>&#13;</p>"
        "<p id=g> <!--c-->\n<?pi x?>\t</p>"
        "<svg id=h><![CDATA[ ]]></svg>",
        "[id]:empty",
        {{"a", 0}, {"b", 0}, {"c", 0}, {"d", 0}, {"e", 0}, {"f", 0},
         {"g", 0}, {"h", 0}}
    },
    {
        "<!doctype html>"
        "<p id=a>x</p><p id=b>&nbsp;</p><p id=c>&#12;</p>"
        "<p id=d>&#x3000;</p><p id=e> x</p><p id=f>x </p>"
        "<p id=g><!--c-->x</p><p id=h> <?pi x?> <!--c--> x</p>"
        "<svg id=i><![CDATA[x]]></svg>",
        "[id]:empty",
        {{NULL, 0}}
    },
    {
        "<!doctype html>"
        "<div id=a><b id=b></b></div><div id=c> <b id=d> </b></div>"
        "<div id=e><!--c--><b id=f>x</b></div>",
        "[id]:empty",
        {{"b", 0}, {"d", 0}}
    },
    {
        "<!doctype html>"
        "<div id=a><b id=b> </b></div><div id=c><b id=d>x</b></div>",
        "div:has(> :empty), b:not(:empty)",
        {{"a", 0}, {"d", 1}}
    }
};


TEST_BEGIN(html)
{
    size_t length = sizeof(cases) / sizeof(test_selector_case_t);

    for (size_t i = 0; i < length; i++) {
        TEST_CALL_ARGS(test_selector_case, &cases[i]);
    }
}
TEST_END

static lxb_status_t
empty_callback(lxb_dom_node_t *node, lxb_css_selector_specificity_t spec,
               void *ctx)
{
    *((bool *) ctx) = true;

    return LXB_STATUS_OK;
}

TEST_BEGIN(dom)
{
    bool matched;
    lxb_status_t status;
    lxb_dom_node_t *root, *text, *cdata;
    lxb_dom_document_t *document;
    lxb_html_document_t *html;
    lxb_css_parser_t *parser;
    lxb_selectors_t *selectors;
    lxb_css_selector_list_t *list;

    static const lxb_char_t empty[] = ":empty";

    static const struct {
        const char *text;
        const char *cdata;
        bool       matched;
    }
    entries[] = {
        {"", "", true},
        {" ", "", true},
        {"", " \t\n\r", true},
        {"x", "", false},
        {"", "x", false},
        {" ", " \f", false}
    };

    html = lxb_html_document_create();
    test_ne(html, NULL);

    document = lxb_dom_interface_document(html);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    list = lxb_css_selectors_parse(parser, empty, sizeof(empty) - 1);
    test_ne(list, NULL);

    for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        root = lxb_dom_interface_node(
            lxb_dom_document_create_element(document, (lxb_char_t *) "p", 1,
                                            NULL));
        test_ne(root, NULL);

        text = lxb_dom_interface_node(
            lxb_dom_document_create_text_node(document,
                                              (lxb_char_t *) entries[i].text,
                                              strlen(entries[i].text)));
        test_ne(text, NULL);

        cdata = lxb_dom_interface_node(
            lxb_dom_cdata_section_interface_create(document));
        test_ne(cdata, NULL);

        status = lxb_dom_character_data_replace(
            lxb_dom_interface_character_data(cdata),
            (lxb_char_t *) entries[i].cdata, strlen(entries[i].cdata), 0, 0);
        test_eq(status, LXB_STATUS_OK);

        lxb_dom_node_insert_child(root, text);
        lxb_dom_node_insert_child(root, cdata);

        matched = false;

        status = lxb_selectors_match_node(selectors, root, list,
                                          empty_callback, &matched);
        test_eq(status, LXB_STATUS_OK);
        test_eq(matched, entries[i].matched);

        lxb_dom_node_destroy_deep(root);
    }

    (void) lxb_selectors_destroy(selectors, true);
    (void) lxb_css_parser_destroy(parser, true);
    lxb_css_selector_list_destroy_memory(list);
    (void) lxb_html_document_destroy(html);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(html);
    TEST_ADD(dom);

    TEST_RUN("lexbor/selectors/empty");
    TEST_RELEASE();
}
