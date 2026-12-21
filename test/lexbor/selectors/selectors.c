/*
 * Copyright (C) 2021-2025 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <lexbor/html/html.h>
#include <lexbor/css/css.h>
#include <lexbor/selectors/selectors.h>

#include <unit/test.h>


typedef struct {
    char *test;
    char *result;
}
lxb_test_entry_t;

typedef struct {
    lxb_dom_document_cmode_t mode;
    const char *sel;
    size_t expected;
}
test_case_count_t;

typedef struct {
    const char *sel;
    size_t expected;
}
test_case_selector_count_t;

typedef struct {
    const char *html;
    const char *sel;
    size_t expected;
}
test_case_html_selector_count_t;

typedef struct {
    const char *root;
    const char *tag;
    size_t depth;
    const char *sel;
    size_t expected;
}
test_case_nested_selector_count_t;

static const lxb_char_t html[] =
    "<div div='First' class='Strong Massive'>"
    "    <p p=1><a a=1>a1</a></p>"
    "    <p p=2><a a=2>a2</a></p>"
    "    <p p=3><a a=3>a3</a></p>"
    "    <p p=4><a a=4>a4</a></p>"
    "    <p p=5><a a=5>a5</a></p>"
    "</div>"
    "<div div='Second' class='Massive Stupid'>"
    "<p p=6 lang='en-GB'>"
    "    <span id=s1 span=1>abc</span>"
    "    <span id=s2 span=2>AbC</span>"
    "    <span id=s3 span=3>ABC</span>"
    "    <span id=s4 span=4>aBc</span>"
    "    <span id=s5 span=5>ABc</span>"
    "</p>"
    "<p p=7 lang='ru'>"
    "    <span span=6></span>"
    "    <a a=6><span span=7></span></a>"
    "    <a a=7><span span=8></span></a>"
    "    <span span=9></span>"
    "    <a a=8></a>"
    "    <span span=10></span>"
    "    <span test span=11></span>"
    "    <span test='' span=12></span>"
    "</p>"
    "</div>"
    "<main>"
    "    <h2 h2=1 class=mark></h2>"
    "    <h2 h2=2></h2>"
    "    <h2 h2=3 class=mark></h2>"
    "    <h2 h2=4 class=mark></h2>"
    "    <h2 h2=5></h2>"
    "    <h2 h2=6 class=mark></h2>\n"
    "</main>";


static const lxb_test_entry_t selectors_list[] =
{
    {"a",
     "<a a=\"1\">\n"
     "<a a=\"2\">\n"
     "<a a=\"3\">\n"
     "<a a=\"4\">\n"
     "<a a=\"5\">\n"
     "<a a=\"6\">\n"
     "<a a=\"7\">\n"
     "<a a=\"8\">"},

    {"#s3",
     "<span id=\"s3\" span=\"3\">"},

    {"[p]",
     "<p p=\"1\">\n"
     "<p p=\"2\">\n"
     "<p p=\"3\">\n"
     "<p p=\"4\">\n"
     "<p p=\"5\">\n"
     "<p p=\"6\" lang=\"en-GB\">\n"
     "<p p=\"7\" lang=\"ru\">"},

    {"[p = '2']",
     "<p p=\"2\">"},

    {"[div = 'first']",
     ""},

    {"[div = 'first' i]",
     "<div div=\"First\" class=\"Strong Massive\">"},

    {"[test = '']",
     "<span test=\"\" span=\"11\">\n"
     "<span test=\"\" span=\"12\">"},

    {"[class ~= 'massive']",
     ""},

    {"[class ~= 'Massive']",
     "<div div=\"First\" class=\"Strong Massive\">\n"
     "<div div=\"Second\" class=\"Massive Stupid\">"},

    {"[class ~= 'massive' i]",
     "<div div=\"First\" class=\"Strong Massive\">\n"
     "<div div=\"Second\" class=\"Massive Stupid\">"},

    {"[test ~= '']",
     ""},

    {"[lang |= 'en']",
     "<p p=\"6\" lang=\"en-GB\">"},

    {"[lang |= 'eN']",
     "<p p=\"6\" lang=\"en-GB\">"},

    {"[lang |= 'eN' i]",
     "<p p=\"6\" lang=\"en-GB\">"},

    {"[lang |= 'ru']",
     "<p p=\"7\" lang=\"ru\">"},

    {"[lang|='ru']",
     "<p p=\"7\" lang=\"ru\">"},

    {"[lang |='ru']",
     "<p p=\"7\" lang=\"ru\">"},

    {"[lang|= 'ru']",
     "<p p=\"7\" lang=\"ru\">"},

    {"[lang |= 'r']",
     ""},

    {"[test |= '']",
     "<span test=\"\" span=\"11\">\n"
     "<span test=\"\" span=\"12\">"},

    {"[div ^= 'Fir']",
     "<div div=\"First\" class=\"Strong Massive\">"},

    {"[div ^= 'fir']",
     ""},

    {"[div ^= 'fir' i]",
     "<div div=\"First\" class=\"Strong Massive\">"},

    {"[div ^= 'irst']",
     ""},

    {"[div ^= 'First']",
     "<div div=\"First\" class=\"Strong Massive\">"},

    {"[test ^= '']",
     ""},

    {"[div $= 'irst']",
     "<div div=\"First\" class=\"Strong Massive\">"},

    {"[div $= 't']",
     "<div div=\"First\" class=\"Strong Massive\">"},

    {"[div $= 'First']",
     "<div div=\"First\" class=\"Strong Massive\">"},

    {"[div $= 'rSt']",
     ""},

    {"[div $= 'rSt' i]",
     "<div div=\"First\" class=\"Strong Massive\">"},

    {"[div $= 'Firs']",
     ""},

    {"[test $= '']",
     ""},

    {"[div *= 'irs']",
     "<div div=\"First\" class=\"Strong Massive\">"},

    {"[div *= 'iRs']",
     ""},

    {"[div *= 'iRs' i]",
     "<div div=\"First\" class=\"Strong Massive\">"},

    {"[div *= 'First']",
     "<div div=\"First\" class=\"Strong Massive\">"},

    {"[div *= '']",
     ""},

    {"[test *= '']",
     ""},

    {"*",
     "<div div=\"First\" class=\"Strong Massive\">\n"
     "<p p=\"1\">\n"
     "<a a=\"1\">\n"
     "<p p=\"2\">\n"
     "<a a=\"2\">\n"
     "<p p=\"3\">\n"
     "<a a=\"3\">\n"
     "<p p=\"4\">\n"
     "<a a=\"4\">\n"
     "<p p=\"5\">\n"
     "<a a=\"5\">\n"
     "<div div=\"Second\" class=\"Massive Stupid\">\n"
     "<p p=\"6\" lang=\"en-GB\">\n"
     "<span id=\"s1\" span=\"1\">\n"
     "<span id=\"s2\" span=\"2\">\n"
     "<span id=\"s3\" span=\"3\">\n"
     "<span id=\"s4\" span=\"4\">\n"
     "<span id=\"s5\" span=\"5\">\n"
     "<p p=\"7\" lang=\"ru\">\n"
     "<span span=\"6\">\n"
     "<a a=\"6\">\n"
     "<span span=\"7\">\n"
     "<a a=\"7\">\n"
     "<span span=\"8\">\n"
     "<span span=\"9\">\n"
     "<a a=\"8\">\n"
     "<span span=\"10\">\n"
     "<span test=\"\" span=\"11\">\n"
     "<span test=\"\" span=\"12\">\n"
     "<main>\n"
     "<h2 h2=\"1\" class=\"mark\">\n"
     "<h2 h2=\"2\">\n"
     "<h2 h2=\"3\" class=\"mark\">\n"
     "<h2 h2=\"4\" class=\"mark\">\n"
     "<h2 h2=\"5\">\n"
     "<h2 h2=\"6\" class=\"mark\">"},

    {"div span",
     "<span id=\"s1\" span=\"1\">\n"
     "<span id=\"s2\" span=\"2\">\n"
     "<span id=\"s3\" span=\"3\">\n"
     "<span id=\"s4\" span=\"4\">\n"
     "<span id=\"s5\" span=\"5\">\n"
     "<span span=\"6\">\n"
     "<span span=\"7\">\n"
     "<span span=\"8\">\n"
     "<span span=\"9\">\n"
     "<span span=\"10\">\n"
     "<span test=\"\" span=\"11\">\n"
     "<span test=\"\" span=\"12\">"},

    {"div > span",
     ""},

    {"p > span",
     "<span id=\"s1\" span=\"1\">\n"
     "<span id=\"s2\" span=\"2\">\n"
     "<span id=\"s3\" span=\"3\">\n"
     "<span id=\"s4\" span=\"4\">\n"
     "<span id=\"s5\" span=\"5\">\n"
     "<span span=\"6\">\n"
     "<span span=\"9\">\n"
     "<span span=\"10\">\n"
     "<span test=\"\" span=\"11\">\n"
     "<span test=\"\" span=\"12\">"},

    {"div > p > a",
     "<a a=\"1\">\n"
     "<a a=\"2\">\n"
     "<a a=\"3\">\n"
     "<a a=\"4\">\n"
     "<a a=\"5\">\n"
     "<a a=\"6\">\n"
     "<a a=\"7\">\n"
     "<a a=\"8\">"},

    {"span ~ span",
     "<span id=\"s2\" span=\"2\">\n"
     "<span id=\"s3\" span=\"3\">\n"
     "<span id=\"s4\" span=\"4\">\n"
     "<span id=\"s5\" span=\"5\">\n"
     "<span span=\"9\">\n"
     "<span span=\"10\">\n"
     "<span test=\"\" span=\"11\">\n"
     "<span test=\"\" span=\"12\">"},

    {"p[p='2'] + p",
     "<p p=\"3\">"},

    {"p[p='2'] + p[p='4']",
     ""},

    {"p:has(a)",
     "<p p=\"1\">\n"
     "<p p=\"2\">\n"
     "<p p=\"3\">\n"
     "<p p=\"4\">\n"
     "<p p=\"5\">\n"
     "<p p=\"7\" lang=\"ru\">"},

    {"p:is([p='2'], [p='5'])",
     "<p p=\"2\">\n"
     "<p p=\"5\">"},

    {"div:has(p :not(span))",
     "<div div=\"First\" class=\"Strong Massive\">\n"
     "<div div=\"Second\" class=\"Massive Stupid\">"},

    {":not(span, div)",
     "<p p=\"1\">\n"
     "<a a=\"1\">\n"
     "<p p=\"2\">\n"
     "<a a=\"2\">\n"
     "<p p=\"3\">\n"
     "<a a=\"3\">\n"
     "<p p=\"4\">\n"
     "<a a=\"4\">\n"
     "<p p=\"5\">\n"
     "<a a=\"5\">\n"
     "<p p=\"6\" lang=\"en-GB\">\n"
     "<p p=\"7\" lang=\"ru\">\n"
     "<a a=\"6\">\n"
     "<a a=\"7\">\n"
     "<a a=\"8\">\n"
     "<main>\n"
     "<h2 h2=\"1\" class=\"mark\">\n"
     "<h2 h2=\"2\">\n"
     "<h2 h2=\"3\" class=\"mark\">\n"
     "<h2 h2=\"4\" class=\"mark\">\n"
     "<h2 h2=\"5\">\n"
     "<h2 h2=\"6\" class=\"mark\">"},

    {"p[p='7'] span:nth-child(2n+1)",
     "<span span=\"6\">\n"
     "<span span=\"7\">\n"
     "<span span=\"8\">\n"
     "<span test=\"\" span=\"11\">"},

    {"p[p='7'] > span:nth-child(2n+1)",
     "<span span=\"6\">\n"
     "<span test=\"\" span=\"11\">"},

    {"p[p='7'] > span:nth-child(2n+1 of [test])",
     "<span test=\"\" span=\"11\">"},

    {"p[p='7'] span:nth-last-child(2n+1)",
     "<span span=\"7\">\n"
     "<span span=\"8\">\n"
     "<span span=\"9\">\n"
     "<span span=\"10\">\n"
     "<span test=\"\" span=\"12\">"},

    {"p[p='7'] > span:nth-last-child(2n+1 of [test])",
     "<span test=\"\" span=\"12\">"},

    {"p[p='7'] > span:nth-of-type(2n+1)",
     "<span span=\"6\">\n"
     "<span span=\"10\">\n"
     "<span test=\"\" span=\"12\">"},

    {"p[p='7'] > span:nth-last-of-type(2n+1)",
     "<span span=\"6\">\n"
     "<span span=\"10\">\n"
     "<span test=\"\" span=\"12\">"},

    {"p :where(span#s4)",
     "<span id=\"s4\" span=\"4\">"},

    {"span[id = 's4']#s4[span = '4']",
     "<span id=\"s4\" span=\"4\">"},
    {"p[p='6'][lang |= 'en'] span[id='s4']#s4[span='4']",
     "<span id=\"s4\" span=\"4\">"},

    {"div > :nth-child(2n+1):not(:has(a))",
     "<p p=\"6\" lang=\"en-GB\">"},

    {"div > :nth-child(2n+1) :not(:has(a))",
     "<a a=\"1\">\n"
     "<a a=\"3\">\n"
     "<a a=\"5\">\n"
     "<span id=\"s1\" span=\"1\">\n"
     "<span id=\"s2\" span=\"2\">\n"
     "<span id=\"s3\" span=\"3\">\n"
     "<span id=\"s4\" span=\"4\">\n"
     "<span id=\"s5\" span=\"5\">"},

    {"div > :has(, a)",
     "<p p=\"1\">\n"
     "<p p=\"2\">\n"
     "<p p=\"3\">\n"
     "<p p=\"4\">\n"
     "<p p=\"5\">\n"
     "<p p=\"7\" lang=\"ru\">"},

    {"main > h2:nth-child(even of .mark)",
     "<h2 h2=\"3\" class=\"mark\">\n"
     "<h2 h2=\"6\" class=\"mark\">"},

    {"main > h2:nth-last-child(even of .mark)",
     "<h2 h2=\"1\" class=\"mark\">\n"
     "<h2 h2=\"4\" class=\"mark\">"},

    {"main > h2:nth-child(odd of .mark)",
     "<h2 h2=\"1\" class=\"mark\">\n"
     "<h2 h2=\"4\" class=\"mark\">"},

    {"main > h2:nth-last-child(odd of .mark)",
     "<h2 h2=\"3\" class=\"mark\">\n"
     "<h2 h2=\"6\" class=\"mark\">"},

    {"span:has(+ a)",
     "<span span=\"6\">\n"
     "<span span=\"9\">"},

    {"div:has(+ div ~ main > h2[h2]) ~ div",
     "<div div=\"Second\" class=\"Massive Stupid\">"},

    {"div:has(+ div ~ main > span[s2][s3]) ~ div",
     ""},

    {"div:has(a) a",
     "<a a=\"1\">\n"
     "<a a=\"2\">\n"
     "<a a=\"3\">\n"
     "<a a=\"4\">\n"
     "<a a=\"5\">\n"
     "<a a=\"6\">\n"
     "<a a=\"7\">\n"
     "<a a=\"8\">"},

    {"div p:nth-child(n+2 of div > p)",
     "<p p=\"2\">\n"
     "<p p=\"3\">\n"
     "<p p=\"4\">\n"
     "<p p=\"5\">\n"
     "<p p=\"7\" lang=\"ru\">"},

    {"div:has(p) ~ *",
     "<div div=\"Second\" class=\"Massive Stupid\">\n"
     "<main>"},

    {":has(~ a.A, S)",
     ""},

    {"div p span:lexbor-contains(\"abc\")",
     "<span id=\"s1\" span=\"1\">"},

    {"div p span:lexbor-contains(\"abc\" i)",
     "<span id=\"s1\" span=\"1\">\n"
     "<span id=\"s2\" span=\"2\">\n"
     "<span id=\"s3\" span=\"3\">\n"
     "<span id=\"s4\" span=\"4\">\n"
     "<span id=\"s5\" span=\"5\">"},

    {"div p span:lexbor-contains(\"abc\"i)",
     "<span id=\"s1\" span=\"1\">\n"
     "<span id=\"s2\" span=\"2\">\n"
     "<span id=\"s3\" span=\"3\">\n"
     "<span id=\"s4\" span=\"4\">\n"
     "<span id=\"s5\" span=\"5\">"},

    {"div p span:lexbor-contains(\"AbC\")",
     "<span id=\"s2\" span=\"2\">"},

    {"div p span:lexbor-contains(\"cba\"i)",
     ""},

    {"div p span:lexbor-contains(  \"abc\"   i)",
     "<span id=\"s1\" span=\"1\">\n"
     "<span id=\"s2\" span=\"2\">\n"
     "<span id=\"s3\" span=\"3\">\n"
     "<span id=\"s4\" span=\"4\">\n"
     "<span id=\"s5\" span=\"5\">"},

    {"div p span:lexbor-contains(   \"abc\"   i   )",
     "<span id=\"s1\" span=\"1\">\n"
     "<span id=\"s2\" span=\"2\">\n"
     "<span id=\"s3\" span=\"3\">\n"
     "<span id=\"s4\" span=\"4\">\n"
     "<span id=\"s5\" span=\"5\">"},

    {"div p span:lexbor-contains(   \"AbC\" )",
     "<span id=\"s2\" span=\"2\">"},

    {"div p span:lexbor-contains(abc i)",
     "<span id=\"s1\" span=\"1\">\n"
     "<span id=\"s2\" span=\"2\">\n"
     "<span id=\"s3\" span=\"3\">\n"
     "<span id=\"s4\" span=\"4\">\n"
     "<span id=\"s5\" span=\"5\">"},

    {"div p span:lexbor-contains(AbC)",
     "<span id=\"s2\" span=\"2\">"}
};


lxb_status_t
callback(const lxb_char_t *data, size_t len, void *ctx)
{
    lexbor_str_t *str = ctx;

    memcpy(&str->data[str->length], data, len);
    str->length += len;

    str->data[str->length] = '\0';

    return LXB_STATUS_OK;
}

lxb_status_t
find_callback(lxb_dom_node_t *node, lxb_css_selector_specificity_t spec,
              void *ctx)
{
    lexbor_str_t *str = ctx;

    if (str->length != 0) {
        memcpy(&str->data[str->length], "\n\0", 2);
        str->length++;
    }

    return lxb_html_serialize_cb(node, callback, ctx);
}

lxb_status_t
find_callback_depth(lxb_dom_node_t *node, lxb_css_selector_specificity_t spec,
                    void *ctx)
{
    return LXB_STATUS_OK;
}

lxb_status_t
find_callback_root(lxb_dom_node_t *node, lxb_css_selector_specificity_t spec,
                   void *ctx)
{
    bool *itis = ctx;

    *itis = true;

    return LXB_STATUS_OK;
}

lxb_status_t
find_callback_count(lxb_dom_node_t *node, lxb_css_selector_specificity_t spec,
                    void *ctx)
{
    size_t *count = ctx;

    *count += 1;

    return LXB_STATUS_OK;
}

static lxb_status_t
match_node_count(lxb_selectors_t *selectors, lxb_dom_node_t *root,
                 const lxb_css_selector_list_t *list, size_t *count)
{
    lxb_status_t status;
    lxb_dom_node_t *node;

    node = root->first_child;

    while (node != NULL) {
        if (node->type == LXB_DOM_NODE_TYPE_ELEMENT) {
            status = lxb_selectors_match_node(selectors, node, list,
                                              find_callback_count, count);
            if (status != LXB_STATUS_OK) {
                return status;
            }
        }

        if (node->first_child != NULL) {
            node = node->first_child;
            continue;
        }

        while (node != root && node->next == NULL) {
            node = node->parent;
        }

        if (node == root) {
            break;
        }

        node = node->next;
    }

    return LXB_STATUS_OK;
}

TEST_BEGIN(lexbor_selectors_list)
{
    char *test, *need;
    lexbor_str_t str;
    lxb_status_t status;
    lxb_dom_node_t *body;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;
    lxb_css_selectors_t *css_selectors;

    size_t entries_length = sizeof(selectors_list) / sizeof(lxb_test_entry_t);

    /* Create HTML Document. */

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html,
                                     (sizeof(html) / sizeof(lxb_char_t)) - 1);
    test_eq(status, LXB_STATUS_OK);

    body = lxb_dom_interface_node(lxb_html_document_body_element(document));

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    css_selectors = lxb_css_selectors_create();
    status = lxb_css_selectors_init(css_selectors);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_selectors_set(parser, css_selectors);

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    str.data = lexbor_malloc(4096 * 4);
    test_ne(str.data, NULL);

    TEST_PRINT("\n");

    for (unsigned i = 0; i < entries_length; i++) {
        test = selectors_list[i].test;
        need = selectors_list[i].result;

        TEST_PRINTLN("%d) %s", i + 1, test);

        list = lxb_css_selectors_parse(parser,
                                       (const lxb_char_t *) test, strlen(test));
        test_ne(list, NULL);

        str.data[0] = '\0';
        str.length = 0;

        status = lxb_selectors_find(selectors, body, list,
                                    find_callback, &str);
        test_eq(status, LXB_STATUS_OK);

        test_eq_str(str.data, need);

        lxb_css_parser_erase(parser);

        TEST_PRINT("ok\n");
    }

    (void) lexbor_free(str.data);
    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
    (void) lxb_css_selectors_destroy(css_selectors, true);
    (void) lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(depth)
{
    lxb_status_t status;
    lexbor_str_t slctrs;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    static const size_t depth = 4096;
    static const lexbor_str_t str_not = lexbor_str(":not(");
    static const lexbor_str_t str_div = lexbor_str("div");
    static const lexbor_str_t str_rcl = lexbor_str(")");

    /* ":not(" */
    slctrs.length  = str_not.length * depth;
    slctrs.length += str_div.length;
    slctrs.length += str_rcl.length * depth;

    slctrs.data = lexbor_malloc(slctrs.length);
    test_ne(slctrs.data, NULL);

    for (size_t i = 0; i < depth; i++) {
        memcpy(&slctrs.data[i * str_not.length], str_not.data, str_not.length);
        memcpy(&slctrs.data[slctrs.length - (i + 1)], str_rcl.data, str_rcl.length);
    }

    memcpy(&slctrs.data[str_not.length * depth], str_div.data, str_div.length);

    /* Create HTML Document. */

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    /* Create CSS parser. */

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    /* Selectors. */

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    list = lxb_css_selectors_parse(parser, slctrs.data, slctrs.length);
    test_ne(list, NULL);

    node = lxb_dom_interface_node(document);

    status = lxb_selectors_find(selectors, node, list, find_callback_depth, NULL);
    test_eq(status, LXB_STATUS_OK);

    (void) lexbor_free(slctrs.data);
    (void) lxb_css_selector_list_destroy_memory(list);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
    (void) lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(match_root)
{
    bool itis;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    static const lexbor_str_t slctrs = lexbor_str("div[div='First']");

    /* Create HTML Document. */

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    /* Create CSS parser. */

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    /* Selectors. */

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    /* Set options. */

    lxb_selectors_opt_set(selectors, LXB_SELECTORS_OPT_MATCH_ROOT);

    list = lxb_css_selectors_parse(parser, slctrs.data, slctrs.length);
    test_ne(list, NULL);

    /* Match root. */

    itis = false;
    node = lxb_dom_interface_node(lxb_html_document_body_element(document));

    /* Get first <div div='First'. */
    node = node->first_child;
    test_eq(node->local_name, LXB_TAG_DIV);

    status = lxb_selectors_find(selectors, node, list,
                                find_callback_root, &itis);
    test_eq(status, LXB_STATUS_OK);

    test_eq(itis, true);

    /* Not match root. */

    lxb_selectors_opt_set(selectors, LXB_SELECTORS_OPT_DEFAULT);

    itis = false;

    status = lxb_selectors_find(selectors, node, list,
                                find_callback_root, &itis);
    test_eq(status, LXB_STATUS_OK);

    test_eq(itis, false);

    (void) lxb_css_selector_list_destroy_memory(list);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
    (void) lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(match_root_document)
{
    bool itis;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    static const lexbor_str_t slctrs = lexbor_str("div");

    /* Create HTML Document. */

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    /* Create CSS parser. */

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    /* Selectors. */

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    /* Set options. */

    lxb_selectors_opt_set(selectors, LXB_SELECTORS_OPT_MATCH_ROOT);

    list = lxb_css_selectors_parse(parser, slctrs.data, slctrs.length);
    test_ne(list, NULL);

    /* Match root. */

    itis = false;
    node = lxb_dom_interface_node(lxb_html_document_body_element(document));

    status = lxb_selectors_find(selectors, node, list,
                                find_callback_root, &itis);
    test_eq(status, LXB_STATUS_OK);

    test_eq(itis, true);

    /* Not match root. */

    lxb_selectors_opt_set(selectors, LXB_SELECTORS_OPT_DEFAULT);

    itis = false;

    status = lxb_selectors_find(selectors, node, list,
                                find_callback_root, &itis);
    test_eq(status, LXB_STATUS_OK);

    test_eq(itis, true);

    (void) lxb_css_selector_list_destroy_memory(list);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
    (void) lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(match_root_fragment)
{
    bool itis;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    static const lexbor_str_t slctrs = lexbor_str("div");
    static const lexbor_str_t tmpl = lexbor_str("<template><div></div>"
                                                "</template>");

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, tmpl.data, tmpl.length);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    lxb_selectors_opt_set(selectors, LXB_SELECTORS_OPT_MATCH_ROOT);

    list = lxb_css_selectors_parse(parser, slctrs.data, slctrs.length);
    test_ne(list, NULL);

    node = lxb_dom_interface_node(lxb_html_document_head_element(document));
    node = node->first_child;
    test_eq(node->local_name, LXB_TAG_TEMPLATE);

    node = lxb_dom_interface_node(lxb_html_interface_template(node)->content);
    itis = false;

    status = lxb_selectors_find(selectors, node, list,
                                find_callback_root, &itis);
    test_eq(status, LXB_STATUS_OK);
    test_eq(itis, true);

    (void) lxb_css_selector_list_destroy_memory(list);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
    (void) lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(match_first)
{
    size_t count;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    static const lexbor_str_t slctrs =
    lexbor_str("p[lang|='ru'] > span:first-child, [p='7'] [span='6']");

    /* Create HTML Document. */

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    /* Create CSS parser. */

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    /* Selectors. */

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    /* Set options. */

    lxb_selectors_opt_set(selectors, LXB_SELECTORS_OPT_MATCH_FIRST);

    list = lxb_css_selectors_parse(parser, slctrs.data, slctrs.length);
    test_ne(list, NULL);

    /* Match first. */

    count = 0;
    node = lxb_dom_interface_node(lxb_html_document_body_element(document));

    status = lxb_selectors_find(selectors, node, list,
                                find_callback_count, &count);
    test_eq(status, LXB_STATUS_OK);

    test_eq(count, 1);

    /* Not match first. */

    lxb_selectors_opt_set(selectors, LXB_SELECTORS_OPT_DEFAULT);

    count = 0;

    status = lxb_selectors_find(selectors, node, list,
                                find_callback_count, &count);
    test_eq(status, LXB_STATUS_OK);

    test_eq(count, 2);

    (void) lxb_css_selector_list_destroy_memory(list);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
    (void) lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(match_id_class_case)
{
    size_t count;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;
    lxb_dom_document_t *dom_document;

    static const test_case_count_t cases[] = {
        {LXB_DOM_DOCUMENT_CMODE_NO_QUIRKS, ".test", 0},
        {LXB_DOM_DOCUMENT_CMODE_NO_QUIRKS, "#foo", 0},
        {LXB_DOM_DOCUMENT_CMODE_NO_QUIRKS, ".Test", 1},
        {LXB_DOM_DOCUMENT_CMODE_NO_QUIRKS, "#Foo", 1},
        {LXB_DOM_DOCUMENT_CMODE_QUIRKS, ".test", 1},
        {LXB_DOM_DOCUMENT_CMODE_QUIRKS, "#foo", 1}
    };

    static const lxb_char_t html[] =
        "<!DOCTYPE html><div class='Test'><span id='Foo'></span></div>";

    size_t cases_length = sizeof(cases) / sizeof(test_case_count_t);

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    node = lxb_dom_interface_node(lxb_html_document_body_element(document));
    dom_document = lxb_dom_interface_document(document);

    for (size_t i = 0; i < cases_length; i++) {
        dom_document->compat_mode = cases[i].mode;

        list = lxb_css_selectors_parse(parser, (const lxb_char_t *) cases[i].sel,
                                       strlen(cases[i].sel));
        test_ne(list, NULL);

        count = 0;
        status = lxb_selectors_find(selectors, node, list,
                                    find_callback_count, &count);
        test_eq(status, LXB_STATUS_OK);
        test_eq(count, cases[i].expected);

        lxb_css_parser_erase(parser);
    }

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_html_document_destroy(document);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
}
TEST_END

TEST_BEGIN(match_non_ascii_ident_class)
{
    size_t count;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    static const lxb_char_t html[] =
        "<!DOCTYPE html>"
        "<i class='\xC3\x9C" "ber'></i>"
        "<i class='a\xC2\xB7" "b'></i>"
        "<i class='\xCD\xBD" "x'></i>";

    static const test_case_selector_count_t cases[] = {
        {".\xC3\x9C" "ber", 1},
        {".a\xC2\xB7" "b", 1},
        {".\xCD\xBD" "x", 1}
    };

    size_t cases_length = sizeof(cases) / sizeof(test_case_selector_count_t);

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    node = lxb_dom_interface_node(lxb_html_document_body_element(document));

    for (size_t i = 0; i < cases_length; i++) {
        list = lxb_css_selectors_parse(parser, (const lxb_char_t *) cases[i].sel,
                                       strlen(cases[i].sel));
        test_ne(list, NULL);

        count = 0;
        status = lxb_selectors_find(selectors, node, list,
                                    find_callback_count, &count);
        test_eq(status, LXB_STATUS_OK);
        test_eq(count, cases[i].expected);

        lxb_css_parser_erase(parser);
    }

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_html_document_destroy(document);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
}
TEST_END

TEST_BEGIN(match_attribute_include_empty)
{
    size_t count;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    static const test_case_html_selector_count_t cases[] = {
        {"<!DOCTYPE html><i x=' '></i>", "[x~='']", 0},
        {"<!DOCTYPE html><i x='&#9;'></i>", "[x~='']", 0},
        {"<!DOCTYPE html><i x=' a'></i>", "[x~='']", 0},
        {"<!DOCTYPE html><i x='a  b'></i>", "[x~='']", 0},
        {"<!DOCTYPE html><i x='a  '></i>", "[x~='']", 0},
        {"<!DOCTYPE html><i x='a '></i>", "[x~='']", 0},
        {"<!DOCTYPE html><i x=''></i>", "[x~='']", 0},
        {"<!DOCTYPE html><i x='a b'></i>", "[x~='']", 0},
        {"<!DOCTYPE html><i x='a b'></i>", "[x~='a b']", 0},
        {"<!DOCTYPE html><i x='a\tb'></i>", "[x~='a\tb']", 0},
        {"<!DOCTYPE html><i x='a b'></i>", "[x~=a]", 1},
        {"<!DOCTYPE html><i x='a b'></i>", "[x~=b]", 1},
        {"<!DOCTYPE html><i x='a\tb'></i>", "[x~=b]", 1},
        {"<!DOCTYPE html><i x='a\nb'></i>", "[x~=b]", 1},
        {"<!DOCTYPE html><i x='a\fb'></i>", "[x~=b]", 1},
        {"<!DOCTYPE html><i x='a\rb'></i>", "[x~=b]", 1}
    };

    size_t cases_length = sizeof(cases)
                          / sizeof(test_case_html_selector_count_t);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    for (size_t i = 0; i < cases_length; i++) {
        document = lxb_html_document_create();
        status = lxb_html_document_parse(document,
                                (const lxb_char_t *) cases[i].html,
                                strlen(cases[i].html));
        test_eq(status, LXB_STATUS_OK);

        node = lxb_dom_interface_node(lxb_html_document_body_element(document));

        list = lxb_css_selectors_parse(parser,
                                       (const lxb_char_t *) cases[i].sel,
                                       strlen(cases[i].sel));
        test_ne(list, NULL);

        count = 0;
        status = lxb_selectors_find(selectors, node, list,
                                    find_callback_count, &count);
        test_eq(status, LXB_STATUS_OK);
        test_eq(count, cases[i].expected);

        lxb_css_parser_erase(parser);
        lxb_html_document_destroy(document);
    }

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
}
TEST_END

TEST_BEGIN(match_eof_attribute_selector)
{
    size_t count;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    static const test_case_html_selector_count_t cases[] = {
        {"<!DOCTYPE html><div att='val'></div>", "[att", 1},
        {"<!DOCTYPE html><div att='val'></div>", "[att=val", 1},
        {"<!DOCTYPE html><div att='a b'></div>", "[att=\"a b", 1},
        {"<!DOCTYPE html><div att='VAL'></div>", "[att=val i", 1},
        {"<!DOCTYPE html><div att='val'></div><span att='val'></span>",
         "div[att", 1},
        {"<!DOCTYPE html><span class='cls'></span><span></span>",
         "span:not([class", 1}
    };

    size_t cases_length = sizeof(cases)
                          / sizeof(test_case_html_selector_count_t);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    for (size_t i = 0; i < cases_length; i++) {
        document = lxb_html_document_create();
        status = lxb_html_document_parse(document,
                                (const lxb_char_t *) cases[i].html,
                                strlen(cases[i].html));
        test_eq(status, LXB_STATUS_OK);

        node = lxb_dom_interface_node(lxb_html_document_body_element(document));

        list = lxb_css_selectors_parse(parser,
                                       (const lxb_char_t *) cases[i].sel,
                                       strlen(cases[i].sel));
        test_ne(list, NULL);

        count = 0;
        status = lxb_selectors_find(selectors, node, list,
                                    find_callback_count, &count);
        test_eq(status, LXB_STATUS_OK);
        test_eq(count, cases[i].expected);

        lxb_css_parser_erase(parser);
        lxb_html_document_destroy(document);
    }

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
}
TEST_END

TEST_BEGIN(match_html_case_insensitive_attributes)
{
    size_t count;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    static const lxb_char_t html[] =
        "<!DOCTYPE html>"
        "<a rel='NOFOLLOW' data-html='yes' data-x='ABC'></a>"
        "<a rel='nofollow' data-html='yes'></a>"
        "<input type='text'>"
        "<form accept-charset='utf-8'></form>"
        "<svg><a rel='NOFOLLOW' data-svg='yes'></a></svg>";

    static const test_case_selector_count_t cases[] = {
        {"[rel=nofollow][data-html=yes]", 2},
        {"[rel=NOFOLLOW][data-html=yes]", 2},
        {"[rel=nofollow i]", 3},
        {"[rel=nofollow s]", 1},
        {"[data-x=abc]", 0},
        {"[data-x=ABC]", 1},
        {"[type=TEXT]", 1},
        {"[type=TEXT s]", 0},
        {"[accept-charset=UTF-8]", 1},
        {"[accept-charset=UTF-8 s]", 0},
        {"[rel=nofollow][data-svg=yes]", 0},
        {"[rel=NOFOLLOW][data-svg=yes]", 1}
    };

    size_t cases_length = sizeof(cases) / sizeof(test_case_selector_count_t);

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    node = lxb_dom_interface_node(lxb_html_document_body_element(document));

    for (size_t i = 0; i < cases_length; i++) {
        list = lxb_css_selectors_parse(parser, (const lxb_char_t *) cases[i].sel,
                                       strlen(cases[i].sel));
        test_ne(list, NULL);

        count = 0;
        status = lxb_selectors_find(selectors, node, list,
                                    find_callback_count, &count);
        test_eq(status, LXB_STATUS_OK);
        test_eq(count, cases[i].expected);

        lxb_css_parser_erase(parser);
    }

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_html_document_destroy(document);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
}
TEST_END

TEST_BEGIN(match_foreign_case_sensitive_names)
{
    size_t count;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    static const lxb_char_t html[] =
        "<!DOCTYPE html>"
        "<svg viewBox='1'><foreignObject></foreignObject><clippath/><rect/>"
        "</svg>"
        "<math definitionurl='x'></math>"
        "<div data-x='1'></div>";

    static const test_case_selector_count_t cases[] = {
        {"svg[viewBox]", 1},
        {"svg[viewbox]", 0},
        {"[VIEWBOX]", 0},
        {"math[definitionURL]", 1},
        {"math[definitionurl]", 0},
        {"foreignObject", 1},
        {"foreignobject", 0},
        {"FOREIGNOBJECT", 0},
        {"clipPath", 1},
        {"clippath", 0},
        {"rect", 1},
        {"RECT", 0},
        {"SVG", 0},
        {"DIV", 1},
        {"div[DATA-X]", 1}
    };

    size_t cases_length = sizeof(cases) / sizeof(test_case_selector_count_t);

    document = lxb_html_document_create();
    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    node = lxb_dom_interface_node(lxb_html_document_body_element(document));

    for (size_t i = 0; i < cases_length; i++) {
        list = lxb_css_selectors_parse(parser, (const lxb_char_t *) cases[i].sel,
                                       strlen(cases[i].sel));
        test_ne(list, NULL);

        count = 0;
        status = lxb_selectors_find(selectors, node, list,
                                    find_callback_count, &count);
        test_eq(status, LXB_STATUS_OK);
        test_eq(count, cases[i].expected);

        lxb_css_parser_erase(parser);
    }

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_html_document_destroy(document);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
}
TEST_END

TEST_BEGIN(match_descendant_retries)
{
    size_t count;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    static const test_case_html_selector_count_t cases[] = {
        /* The inner .b fails to the left of it, the outer .b matches. */
        {"<!DOCTYPE html><div class=a><div class=b><div class=b>"
         "<p class=c></p></div></div></div>", ".a > .b .c", 1},
        {"<!DOCTYPE html><div class=a></div><div class=b><div class=b>"
         "<p class=c></p></div></div>", ".a + .b .c", 1},
        {"<!DOCTYPE html><div class=a></div><div></div><div class=b>"
         "<div class=b><p class=c></p></div></div>", ".a ~ .b .c", 1},
        /* The inner div fails within its compound, the outer one matches. */
        {"<!DOCTYPE html><div class='a b'><div class=a><p class=c></p>"
         "</div></div>", ".a.b .c", 1},
        {"<!DOCTYPE html><div class=a><div class='a d'><p class=c></p>"
         "</div></div>", ".a:not(.d) .c", 1},
        {"<!DOCTYPE html><div class=b><div class=a><p></p></div></div>",
         "div:is(.z .a, .b) p", 1},
        {"<!DOCTYPE html><div class=x><div class=y><div class=x>"
         "<p class=c></p></div></div></div>", ".x .y .x .c", 1},
        {"<!DOCTYPE html><div class=x><div class=y><div class=x>"
         "<p class=c></p></div></div></div>", ".y .x .y .c", 0},
        /* :nth-child(An+B of S) counts both the <b> and the <span>. */
        {"<!DOCTYPE html><div class=x><div class=p><div class=q><div class=q>"
         "<b class=z></b><span class=z></span></div></div></div></div>",
         ":nth-child(1 of .x > .p .q .z)", 1},
        {"<!DOCTYPE html><div class=x><div class=p><div class=q><div class=q>"
         "<b class=z></b><span class=z></span></div></div></div></div>",
         "span:nth-child(2 of .x > .p .q .z)", 1},
        /* No .z ancestor: the next selector in the list is tried. */
        {"<!DOCTYPE html><div class=a><div class=a><p class=a></p>"
         "</div></div>", ".z .a .a, .a", 3},
        {"<!DOCTYPE html><div class=a><div class=a><p class=a></p>"
         "</div></div>", ".z .a .a, .a .a", 2},
        {"<!DOCTYPE html><div class=a><div class=a><p class=a></p>"
         "</div></div>", ":is(.z .a .a, p)", 1},
        {"<!DOCTYPE html><div class=a><div class=a><p class=a></p>"
         "</div></div>", ":not(.z .a .a, div)", 1},
        {"<!DOCTYPE html><div class=a><div class=a><p class=a></p>"
         "</div></div>", ":nth-child(1 of .z .a .a, p)", 1},
        {"<!DOCTYPE html><div class=a><div class=a><p class=a></p>"
         "</div></div>", "div:has(> p:is(.z .a, .a))", 1}
    };

    size_t cases_length = sizeof(cases)
                          / sizeof(test_case_html_selector_count_t);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    for (size_t i = 0; i < cases_length; i++) {
        document = lxb_html_document_create();
        status = lxb_html_document_parse(document,
                                (const lxb_char_t *) cases[i].html,
                                strlen(cases[i].html));
        test_eq(status, LXB_STATUS_OK);

        node = lxb_dom_interface_node(lxb_html_document_body_element(document));

        list = lxb_css_selectors_parse(parser,
                                       (const lxb_char_t *) cases[i].sel,
                                       strlen(cases[i].sel));
        test_ne(list, NULL);

        count = 0;
        status = lxb_selectors_find(selectors, node, list,
                                    find_callback_count, &count);
        test_eq(status, LXB_STATUS_OK);
        test_eq(count, cases[i].expected);

        count = 0;
        status = match_node_count(selectors, node, list, &count);
        test_eq(status, LXB_STATUS_OK);
        test_eq(count, cases[i].expected);

        lxb_css_parser_erase(parser);
        lxb_html_document_destroy(document);
    }

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
}
TEST_END

TEST_BEGIN(match_descendant_deep)
{
    size_t count, root_len, tag_len, length;
    lxb_char_t *html;
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_selectors_t *selectors;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;
    lxb_html_document_t *document;

    /*
     * Up to a thousand ancestors match every compound but the first one,
     * far too many to try their combinations for every element.
     */
    static const test_case_nested_selector_count_t cases[] = {
        {"", "<div class=a>", 1000, ".z .a .a .a .a", 0},
        {"", "<div class=a>", 1000, ".z .a .a .a .a, .a", 1000},
        {"", "<div class=a>", 1000, ":is(.z .a .a .a .a)", 0},
        {"", "<div class=a>", 1000, "div:not(.z .a .a .a .a)", 1000},
        {"", "<div class=a>", 1000, ":nth-child(1 of .z .a .a .a .a)", 0},
        {"", "<span>t", 1000, ".z span span span", 0},
        {"<div class=z>", "<div class=a>", 1000, ".z .a .a .a .a", 997},
        {"<div class=z>", "<div class=a>", 1000, ":is(.z .a .a .a .a)", 997},
        {"<div class=z>", "<div class=a>", 1000, "div:not(.z .a .a .a .a)", 4},
        {"<div class=z>", "<div class=a>", 1000,
         ":nth-child(1 of .z .a .a .a .a)", 997},
        {"<div class=z>", "<span>t", 1000, ".z span span span", 998}
    };

    size_t cases_length = sizeof(cases)
                          / sizeof(test_case_nested_selector_count_t);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    selectors = lxb_selectors_create();
    status = lxb_selectors_init(selectors);
    test_eq(status, LXB_STATUS_OK);

    for (size_t i = 0; i < cases_length; i++) {
        root_len = strlen(cases[i].root);
        tag_len = strlen(cases[i].tag);
        length = root_len + tag_len * cases[i].depth;

        html = lexbor_malloc(length);
        test_ne(html, NULL);

        memcpy(html, cases[i].root, root_len);

        for (size_t d = 0; d < cases[i].depth; d++) {
            memcpy(&html[root_len + d * tag_len], cases[i].tag, tag_len);
        }

        document = lxb_html_document_create();
        status = lxb_html_document_parse(document, html, length);
        test_eq(status, LXB_STATUS_OK);

        (void) lexbor_free(html);

        node = lxb_dom_interface_node(lxb_html_document_body_element(document));

        list = lxb_css_selectors_parse(parser,
                                       (const lxb_char_t *) cases[i].sel,
                                       strlen(cases[i].sel));
        test_ne(list, NULL);

        count = 0;
        status = lxb_selectors_find(selectors, node, list,
                                    find_callback_count, &count);
        test_eq(status, LXB_STATUS_OK);
        test_eq(count, cases[i].expected);

        count = 0;
        status = match_node_count(selectors, node, list, &count);
        test_eq(status, LXB_STATUS_OK);
        test_eq(count, cases[i].expected);

        lxb_css_parser_erase(parser);
        lxb_html_document_destroy(document);
    }

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_selectors_destroy(selectors, true);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(lexbor_selectors_list);
    TEST_ADD(depth);
    TEST_ADD(match_root);
    TEST_ADD(match_root_document);
    TEST_ADD(match_root_fragment);
    TEST_ADD(match_first);
    TEST_ADD(match_id_class_case);
    TEST_ADD(match_non_ascii_ident_class);
    TEST_ADD(match_attribute_include_empty);
    TEST_ADD(match_eof_attribute_selector);
    TEST_ADD(match_html_case_insensitive_attributes);
    TEST_ADD(match_foreign_case_sensitive_names);
    TEST_ADD(match_descendant_retries);
    TEST_ADD(match_descendant_deep);

    TEST_RUN("lexbor/selectors/selectors");
    TEST_RELEASE();
}
