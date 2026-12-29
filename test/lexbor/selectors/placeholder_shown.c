/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: baimocn <https://github.com/baimocn>
 */

#include "helper.h"


static const test_selector_case_t cases[] = {
    {
        "<!doctype html>"
        "<input id=a placeholder=hint>"
        "<input id=b placeholder=hint value=''>"
        "<input id=c type=email placeholder=hint>"
        "<input id=d type=number placeholder=hint>"
        "<textarea id=e placeholder=hint></textarea>"
        "<textarea id=f placeholder=hint>\n</textarea>",
        "[id]:placeholder-shown",
        {{"a", 0}, {"b", 0}, {"c", 0}, {"d", 0}, {"e", 0}, {"f", 0}}
    },
    {
        "<!doctype html>"
        "<input id=a placeholder=hint value=x>"
        "<input id=b value=x>"
        "<input id=c value=x placeholder=''>"
        "<textarea id=d placeholder=hint>x</textarea>"
        "<textarea id=e placeholder=hint> </textarea>"
        "<div id=f placeholder=hint></div>",
        "[id]:placeholder-shown",
        {{NULL, 0}}
    },
    {
        "<!doctype html>"
        "<input id=a type=checkbox placeholder=hint>"
        "<input id=b type=hidden placeholder=hint>"
        "<input id=c type=date placeholder=hint>"
        "<input id=d type=submit placeholder=hint>"
        "<input id=e type=unknown placeholder=hint>",
        "[id]:placeholder-shown",
        {{"e", 0}}
    },
    {
        "<!doctype html>"
        "<input id=a placeholder>"
        "<input id=b placeholder=''>"
        "<input id=c placeholder='&#10;'>"
        "<textarea id=d placeholder></textarea>"
        "<input id=e placeholder value=x>"
        "<textarea id=f placeholder=''>x</textarea>"
        "<input id=g><textarea id=h></textarea>",
        "[id]:placeholder-shown",
        {{"a", 0}, {"b", 0}, {"c", 0}, {"d", 0}}
    },
    {
        "<!doctype html>"
        "<input id=a placeholder=hint value='&#10;&#13;'>"
        "<input id=b type=password placeholder=hint value='&#10;'>"
        "<input id=c type=search placeholder=hint value=' '>"
        "<input id=d type=tel placeholder=hint value='&#10; '>"
        "<input id=e type=URL placeholder=hint value=' &#9;&#10;&#12;&#13;'>"
        "<input id=f type=email placeholder=hint value=' '>"
        "<input id=g type=email multiple placeholder=hint value=' , '>"
        "<input id=h type=url placeholder=hint value=' x '>",
        "[id]:placeholder-shown",
        {{"a", 0}, {"b", 0}, {"e", 0}, {"f", 0}}
    },
    {
        "<!doctype html>"
        "<input id=a type=email multiple placeholder=hint value=','>"
        "<input id=b type=email multiple placeholder=hint value=' &#10;,'>"
        "<input id=c type=email multiple placeholder=hint value=' '>"
        "<input id=d type=email multiple placeholder=hint value=', '>"
        "<input id=e type=email multiple placeholder=hint value=',,'>"
        "<input id=f type=email multiple placeholder=hint value='x,'>"
        "<input id=g type=email placeholder=hint value=','>"
        "<input id=h type=url multiple placeholder=hint value=','>",
        "[id]:placeholder-shown",
        {{"a", 0}, {"b", 0}, {"c", 0}}
    },
    {
        "<!doctype html>"
        "<input id=a type=number placeholder=hint value=x>"
        "<input id=b type=number placeholder=hint value=' 1'>"
        "<input id=c type=number placeholder=hint value=+1>"
        "<input id=d type=number placeholder=hint value=1.>"
        "<input id=e type=number placeholder=hint value=1e>"
        "<input id=f type=number placeholder=hint value=1e+>"
        "<input id=g type=number placeholder=hint value=->"
        "<input id=h type=number placeholder=hint value=.>"
        "<input id=i type=number placeholder=hint value=1x>"
        "<input id=j type=Number placeholder=hint value=1.2.3>"
        "<input id=k type=number placeholder=hint value=e1>",
        "[id]:placeholder-shown",
        {{"a", 0}, {"b", 0}, {"c", 0}, {"d", 0}, {"e", 0}, {"f", 0},
         {"g", 0}, {"h", 0}, {"i", 0}, {"j", 0}, {"k", 0}}
    },
    {
        "<!doctype html>"
        "<input id=a type=number placeholder=hint value=0>"
        "<input id=b type=number placeholder=hint value=-1>"
        "<input id=c type=number placeholder=hint value=.5>"
        "<input id=d type=number placeholder=hint value=-1.50>"
        "<input id=e type=number placeholder=hint value=1e5>"
        "<input id=f type=number placeholder=hint value=1.5E-10>"
        "<input id=g type=number placeholder=hint value=1e+999>",
        "[id]:placeholder-shown",
        {{NULL, 0}}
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
placeholder_callback(lxb_dom_node_t *node, lxb_css_selector_specificity_t spec,
                     void *ctx)
{
    *((bool *) ctx) = true;

    return LXB_STATUS_OK;
}

TEST_BEGIN(cdata)
{
    bool matched;
    lxb_status_t status;
    lxb_dom_node_t *root, *node;
    lxb_dom_element_t *element;
    lxb_dom_document_t *document;
    lxb_html_document_t *html;
    lxb_css_parser_t *parser;
    lxb_selectors_t *selectors;
    lxb_css_selector_list_t *list;

    static const lxb_char_t textarea[] = "textarea";
    static const lxb_char_t placeholder[] = "placeholder";
    static const lxb_char_t selector[] = ":placeholder-shown";

    static const struct {
        const char *data;
        bool       matched;
    }
    entries[] = {
        {"", true},
        {" ", false},
        {"x", false}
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

    list = lxb_css_selectors_parse(parser, selector, sizeof(selector) - 1);
    test_ne(list, NULL);

    for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        element = lxb_dom_document_create_element(document, textarea,
                                                  sizeof(textarea) - 1, NULL);
        test_ne(element, NULL);

        test_ne(lxb_dom_element_set_attribute(element, placeholder,
                                              sizeof(placeholder) - 1,
                                              (lxb_char_t *) "hint", 4),
                NULL);

        root = lxb_dom_interface_node(element);
        node = lxb_dom_interface_node(
            lxb_dom_cdata_section_interface_create(document));
        test_ne(node, NULL);

        status = lxb_dom_character_data_replace(
            lxb_dom_interface_character_data(node),
            (lxb_char_t *) entries[i].data, strlen(entries[i].data), 0, 0);
        test_eq(status, LXB_STATUS_OK);

        lxb_dom_node_insert_child(root, node);

        matched = false;

        status = lxb_selectors_match_node(selectors, root, list,
                                          placeholder_callback, &matched);
        test_eq(status, LXB_STATUS_OK);
        test_eq(matched, entries[i].matched);

        lxb_dom_node_destroy_deep(root);
    }

    lxb_css_selector_list_destroy_memory(list);
    (void) lxb_selectors_destroy(selectors, true);
    (void) lxb_css_parser_destroy(parser, true);
    lxb_html_document_destroy(html);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(html);
    TEST_ADD(cdata);

    TEST_RUN("lexbor/selectors/placeholder_shown");
    TEST_RELEASE();
}
