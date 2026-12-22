/*
 * Copyright (C) 2022-2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <lexbor/html/html.h>
#include <lexbor/dom/interfaces/character_data.h>

#include <unit/test.h>

static lexbor_action_t
remove_attrs(lxb_dom_node_t *node, void *ctx)
{
    lxb_dom_element_t *elem;
    lxb_dom_attr_t *attr, *next;

    if (node->type != LXB_DOM_NODE_TYPE_ELEMENT) {
        return LEXBOR_ACTION_OK;
    }

    elem = lxb_dom_interface_element(node);
    attr = lxb_dom_element_first_attribute(elem);

    while (attr) {
        next = lxb_dom_element_next_attribute(attr);

        lxb_dom_attr_remove(attr);
        lxb_dom_attr_interface_destroy(attr);

        attr = next;
    }

    return LEXBOR_ACTION_OK;
}

TEST_BEGIN(fixed_svg_tags)
{
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_html_document_t *document;

    static const lxb_char_t html[] = "<svg><a xlink:title>";
    static const size_t length = sizeof(html) - 1;

    static const lxb_char_t res[] = "<svg><a xlink:title=\"\"></a></svg>";
    static const size_t res_length = sizeof(res) - 1;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html, length);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_serialize_deep_str(lxb_dom_interface_node(document->body),
                                         &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq(str.length, res_length); /* "abc\n" */
    test_eq_str(str.data, res);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(bad_html_remove_attributes)
{
    lxb_status_t status;
    lexbor_str_t str;
    lxb_dom_node_t *root;
    lxb_html_document_t *document;

    static const lxb_char_t html[] = "<a target=\"x\"><div></a>";
    static const lxb_char_t res[] = "<html><head></head><body><a></a>"
                                    "<div><a></a></div></body></html>";

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html, sizeof(html));
    test_eq(status, LXB_STATUS_OK);

    root = lxb_dom_document_root(lxb_dom_interface_document(document));

    lxb_dom_node_simple_walk(root, remove_attrs, NULL);

    str.data = NULL;
    lxb_html_serialize_tree_str(root, &str);

    test_eq(str.length, sizeof(res) - 1);
    test_eq_str(str.data, res);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(duplicate_attributes_svg_namespace)
{
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_html_document_t *document;

    static const lxb_char_t html[] = "<svg>"
    "<use xmlns:xlink=\"http://www.w3.org/1999/xlink\" "
    "xmlns:xlink=\"http://www.w3.org/1999/xlink\">";
    static const size_t length = sizeof(html) - 1;

    static const lxb_char_t res[] = "<svg>"
    "<use xmlns:xlink=\"http://www.w3.org/1999/xlink\"></use></svg>";
    static const size_t res_length = sizeof(res) - 1;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html, length);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_serialize_deep_str(lxb_dom_interface_node(document->body),
                                         &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq(str.length, res_length); /* "abc\n" */
    test_eq_str(str.data, res);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(select_size_value_attribute_is_null)
{
    lxb_status_t status;
    lxb_html_document_t *document;

    static const lxb_char_t html[] = "<!doctype html><select size>"
        "<option>a</option></select>";
    static const size_t length = sizeof(html) - 1;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html, length);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(select_size_selectedness)
{
    lxb_status_t status;
    lxb_dom_node_t *select, *node;
    lxb_html_option_element_t *first, *second;
    lxb_html_document_t *document;

    static const lxb_char_t html[] = "<!doctype html><select size=2>"
        "<option selected>a</option><option selected>b</option></select>";
    static const size_t length = sizeof(html) - 1;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html, length);
    test_eq(status, LXB_STATUS_OK);

    select = lxb_dom_interface_node(document->body)->first_child;
    test_ne(select, NULL);
    test_eq(select->local_name, LXB_TAG_SELECT);

    node = select->first_child;
    test_ne(node, NULL);
    test_eq(node->local_name, LXB_TAG_OPTION);

    first = lxb_html_interface_option(node);

    node = node->next;
    test_ne(node, NULL);
    test_eq(node->local_name, LXB_TAG_OPTION);

    second = lxb_html_interface_option(node);

    test_eq(lxb_html_option_element_selectedness(first), false);
    test_eq(lxb_html_option_element_selectedness(second), true);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN_ARGS(select_size_first_option, const char *html, bool need)
{
    lxb_status_t status;
    lxb_dom_node_t *select, *node;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, (const lxb_char_t *) html,
                                     strlen(html));
    test_eq(status, LXB_STATUS_OK);

    select = lxb_dom_interface_node(document->body)->first_child;
    test_ne(select, NULL);
    test_eq(select->local_name, LXB_TAG_SELECT);

    node = select->first_child;
    test_ne(node, NULL);
    test_eq(node->local_name, LXB_TAG_OPTION);

    test_eq(lxb_html_option_element_selectedness(lxb_html_interface_option(node)),
            need);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(select_size_overflow)
{
    TEST_CALL_ARGS(select_size_first_option,
                   "<select size=1><option>a<option>b</select>", true);

    TEST_CALL_ARGS(select_size_first_option,
                   "<select size=2><option>a<option>b</select>", false);

    TEST_CALL_ARGS(select_size_first_option,
                   "<select size=4294967297><option>a<option>b</select>",
                   false);

    TEST_CALL_ARGS(select_size_first_option,
                   "<select size=18446744073709551617>"
                   "<option>a<option>b</select>", false);

    TEST_CALL_ARGS(select_size_first_option,
                   "<select size=-9223372036854775808>"
                   "<option>a<option>b</select>", true);

    TEST_CALL_ARGS(select_size_first_option,
                   "<select size=-9223372036854775809>"
                   "<option>a<option>b</select>", true);

    TEST_CALL_ARGS(select_size_first_option,
                   "<select size=-99999999999999999999>"
                   "<option>a<option>b</select>", true);
}
TEST_END

static lxb_status_t
parsing_integer(const char *str, int64_t *result)
{
    return lxb_html_common_parsing_integer((const lxb_char_t *) str,
                                           strlen(str), result);
}

static lxb_status_t
parsing_nonneg_integer(const char *str, int64_t *result)
{
    return lxb_html_common_parsing_nonneg_integer((const lxb_char_t *) str,
                                                  strlen(str), result);
}

TEST_BEGIN(parsing_integer_limits)
{
    int64_t num;

    test_eq(parsing_integer(" +12x", &num), LXB_STATUS_OK);
    test_eq(num, 12);
    test_eq(parsing_integer("-0", &num), LXB_STATUS_OK);
    test_eq(num, 0);
    test_eq(parsing_integer("-", &num), LXB_STATUS_ERROR);

    test_eq(parsing_integer("9223372036854775807", &num), LXB_STATUS_OK);
    test_eq(num, INT64_MAX);
    test_eq(parsing_integer("9223372036854775808", &num), LXB_STATUS_OK);
    test_eq(num, INT64_MAX);
    test_eq(parsing_integer("+92233720368547758070", &num), LXB_STATUS_OK);
    test_eq(num, INT64_MAX);
    test_eq(parsing_integer("18446744073709551617", &num), LXB_STATUS_OK);
    test_eq(num, INT64_MAX);

    test_eq(parsing_integer("-9223372036854775807", &num), LXB_STATUS_OK);
    test_eq(num, -INT64_MAX);
    test_eq(parsing_integer("-9223372036854775808", &num), LXB_STATUS_OK);
    test_eq(num, INT64_MIN);
    test_eq(parsing_integer("-9223372036854775809", &num), LXB_STATUS_OK);
    test_eq(num, INT64_MIN);
    test_eq(parsing_integer("-99999999999999999999", &num), LXB_STATUS_OK);
    test_eq(num, INT64_MIN);

    test_eq(parsing_nonneg_integer("18446744073709551617", &num),
            LXB_STATUS_OK);
    test_eq(num, INT64_MAX);
    test_eq(parsing_nonneg_integer("-9223372036854775809", &num),
            LXB_STATUS_ERROR);
}
TEST_END

TEST_BEGIN(ruby_rp_rt)
{
    lxb_status_t status;
    lxb_html_parser_t *parser;
    lexbor_array_obj_t *arr;
    lxb_html_document_t *document;

    static const lxb_char_t html[] = "<!DOCTYPE html><ruby><rp></rp><rt></rt></ruby>";
    size_t html_len = sizeof(html) - 1;

    /* Initialization */
    parser = lxb_html_parser_create();
    status = lxb_html_parser_init(parser);
    test_eq(status, LXB_STATUS_OK);

    /* Parse */
    document = lxb_html_parse(parser, html, html_len);
    test_ne(document, NULL);

    arr = parser->tree->parse_errors;

    test_eq(arr->length, 0);

    /* Destroy parser */
    lxb_html_parser_destroy(parser);
    /* Destroy document */
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(rp_rt)
{
    lxb_status_t status;
    lxb_html_parser_t *parser;
    lexbor_array_obj_t *arr;
    lxb_html_document_t *document;

    static const lxb_char_t html[] = "<!DOCTYPE html><rp></rp><rt></rt>";
    size_t html_len = sizeof(html) - 1;

    /* Initialization */
    parser = lxb_html_parser_create();
    status = lxb_html_parser_init(parser);
    test_eq(status, LXB_STATUS_OK);

    /* Parse */
    document = lxb_html_parse(parser, html, html_len);
    test_ne(document, NULL);

    arr = parser->tree->parse_errors;

    test_eq(arr->length, 2);

    /* Destroy parser */
    lxb_html_parser_destroy(parser);
    /* Destroy document */
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(in_table_anything_else)
{
    size_t i;
    lxb_status_t status;
    lxb_html_parser_t *parser;
    lexbor_array_obj_t *arr;
    lxb_html_tree_error_t *error;
    lxb_html_document_t *document;

    static const struct {
        const char *html;
        size_t     count;
    }
    entries[] = {
        {"<!DOCTYPE html><table><foo></foo></table>", 2},
        {"<!DOCTYPE html><table><image></table>", 3},
        {"<!DOCTYPE html><table><b> </table>", 2},
        {"<!DOCTYPE html><table><tr><span></span></table>", 2}
    };

    for (i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        parser = lxb_html_parser_create();
        status = lxb_html_parser_init(parser);
        test_eq(status, LXB_STATUS_OK);

        document = lxb_html_parse(parser, (const lxb_char_t *) entries[i].html,
                                  strlen(entries[i].html));
        test_ne(document, NULL);

        arr = parser->tree->parse_errors;

        test_eq(lexbor_array_obj_length(arr), entries[i].count);

        for (size_t j = 0; j < lexbor_array_obj_length(arr); j++) {
            error = lexbor_array_obj_get(arr, j);
            test_eq(error->id, LXB_HTML_RULES_ERROR_UNTO);
        }

        lxb_html_parser_destroy(parser);
        lxb_html_document_destroy(document);
    }
}
TEST_END

TEST_BEGIN(after_after_frameset_text)
{
    size_t i;
    lxb_status_t status;
    lexbor_str_t *str;
    lxb_dom_node_t *node;
    lxb_dom_element_t *root;
    lxb_html_parser_t *parser;
    lexbor_array_obj_t *arr;
    lxb_html_tree_error_t *error;
    lxb_html_document_t *document;

    static const struct {
        const char *html;
        const char *text;
        size_t     count;
    }
    entries[] = {
        {"<!DOCTYPE html><frameset></frameset></html> ", " ", 0},
        {"<!DOCTYPE html><frameset></frameset></html>x ", " ", 1},
        {"<!DOCTYPE html><frameset></frameset></html> x", " ", 1},
        {"<!DOCTYPE html><frameset></frameset></html>a b\tc\nd", " \t\n", 1},
        {"<!DOCTYPE html><frameset></frameset></html> <!--c--> ", "  ", 0},
        {"<!DOCTYPE html><frameset></frameset></html>x <!--c--> y", "  ", 2},
        {"<!DOCTYPE html><frameset></frameset></html>abc", NULL, 1}
    };

    for (i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        parser = lxb_html_parser_create();
        status = lxb_html_parser_init(parser);
        test_eq(status, LXB_STATUS_OK);

        document = lxb_html_parse(parser, (const lxb_char_t *) entries[i].html,
                                  strlen(entries[i].html));
        test_ne(document, NULL);

        arr = parser->tree->parse_errors;

        test_eq(lexbor_array_obj_length(arr), entries[i].count);

        for (size_t j = 0; j < lexbor_array_obj_length(arr); j++) {
            error = lexbor_array_obj_get(arr, j);
            test_eq(error->id, LXB_HTML_RULES_ERROR_UNTO);
        }

        root = lxb_dom_document_element(&document->dom_document);
        test_ne(root, NULL);

        node = lxb_dom_node_last_child(lxb_dom_interface_node(root));
        test_ne(node, NULL);

        if (entries[i].text == NULL) {
            test_eq(node->local_name, LXB_TAG_FRAMESET);
        }
        else {
            test_eq(node->local_name, LXB_TAG__TEXT);

            str = &lxb_dom_interface_character_data(node)->data;

            test_eq_str_n(str->data, str->length, entries[i].text,
                          strlen(entries[i].text));
            test_eq(str->data[str->length], 0x00);
        }

        lxb_html_parser_destroy(parser);
        lxb_html_document_destroy(document);
    }
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(fixed_svg_tags);
    TEST_ADD(bad_html_remove_attributes);
    TEST_ADD(duplicate_attributes_svg_namespace);
    TEST_ADD(select_size_value_attribute_is_null);
    TEST_ADD(select_size_selectedness);
    TEST_ADD(select_size_overflow);
    TEST_ADD(parsing_integer_limits);
    TEST_ADD(ruby_rp_rt);
    TEST_ADD(rp_rt);
    TEST_ADD(in_table_anything_else);
    TEST_ADD(after_after_frameset_text);

    TEST_RUN("lexbor/html/other");
    TEST_RELEASE();
}
