/*
 * Copyright (C) 2018 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <lexbor/html/parser.h>
#include <lexbor/html/serialize.h>
#include <lexbor/html/interfaces/document.h>

#include <unit/test.h>


TEST_BEGIN(document)
{
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_html_document_t *document;

    lxb_char_t data[] = "<html><head></head><body><sometag><p><button>"
                        "</button></p></sometag></body></html>";
    size_t len = sizeof(data) - 1;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_serialize_tree_str(lxb_dom_interface_node(document),
                                         &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq(str.length, len);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(document_three)
{
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_html_document_t *document;

    lxb_char_t data[] = "<html><head></head><body><sometag><p><button>"
                        "</button></p></sometag></body></html>";
    size_t len = sizeof(data) - 1;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_parse(document, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_parse(document, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_serialize_tree_str(lxb_dom_interface_node(document),
                                         &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq(str.length, len);

    lxb_html_document_destroy(document);
}
TEST_END


TEST_BEGIN(document_chunk)
{
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_html_document_t *document;

    lxb_char_t data[] = "<html><head></head><body><sometag><p><button>"
                        "</button></p></sometag></body></html>";
    size_t len = sizeof(data) - 1;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse_chunk_begin(document);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_parse_chunk(document, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_parse_chunk_end(document);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_serialize_tree_str(lxb_dom_interface_node(document),
                                         &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq(str.length, len);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(document_chunk_three)
{
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_html_document_t *document;

    lxb_char_t data[] = "<html><head></head><body><sometag><p><button>"
                        "</button></p></sometag></body></html>";
    size_t len = sizeof(data) - 1;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    /* One */
    status = lxb_html_document_parse_chunk_begin(document);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_parse_chunk(document, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_parse_chunk_end(document);
    test_eq(status, LXB_STATUS_OK);

    /* Two */
    status = lxb_html_document_parse_chunk_begin(document);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_parse_chunk(document, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_parse_chunk_end(document);
    test_eq(status, LXB_STATUS_OK);

    /* Three */
    status = lxb_html_document_parse_chunk_begin(document);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_parse_chunk(document, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_document_parse_chunk_end(document);
    test_eq(status, LXB_STATUS_OK);

    /* Serialization */
    status = lxb_html_serialize_tree_str(lxb_dom_interface_node(document),
                                         &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq(str.length, len);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(parser)
{
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_html_parser_t *parser;
    lxb_html_document_t *document;

    lxb_char_t data[] = "<html><head></head><body><sometag><p><button>"
                        "</button></p></sometag></body></html>";
    size_t len = sizeof(data) - 1;

    parser = lxb_html_parser_create();
    status = lxb_html_parser_init(parser);
    test_eq(status, LXB_STATUS_OK);

    document = lxb_html_parse(parser, data, len);
    test_ne(document, NULL);

    status = lxb_html_serialize_tree_str(lxb_dom_interface_node(document),
                                         &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq(str.length, len);

    lxb_html_parser_destroy(parser);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(parser_three)
{
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_html_parser_t *parser;
    lxb_html_document_t *document;

    lxb_char_t data[] = "<html><head></head><body><sometag><p><button>"
                        "</button></p></sometag></body></html>";
    size_t len = sizeof(data) - 1;

    parser = lxb_html_parser_create();
    status = lxb_html_parser_init(parser);
    test_eq(status, LXB_STATUS_OK);

    document = lxb_html_parse(parser, data, len);
    test_ne(document, NULL);
    lxb_html_document_destroy(document);

    document = lxb_html_parse(parser, data, len);
    test_ne(document, NULL);
    lxb_html_document_destroy(document);

    document = lxb_html_parse(parser, data, len);
    test_ne(document, NULL);

    status = lxb_html_serialize_tree_str(lxb_dom_interface_node(document),
                                         &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq(str.length, len);

    lxb_html_parser_destroy(parser);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(parser_chunk)
{
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_html_parser_t *parser;
    lxb_html_document_t *document;

    lxb_char_t data[] = "<html><head></head><body><sometag><p><button>"
                        "</button></p></sometag></body></html>";
    size_t len = sizeof(data) - 1;

    parser = lxb_html_parser_create();
    status = lxb_html_parser_init(parser);
    test_eq(status, LXB_STATUS_OK);

    document = lxb_html_parse_chunk_begin(parser);
    test_ne(document, NULL);

    status = lxb_html_parse_chunk_process(parser, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_parse_chunk_end(parser);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_serialize_tree_str(lxb_dom_interface_node(document),
                                         &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq(str.length, len);

    lxb_html_parser_destroy(parser);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(parser_chunk_three)
{
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_html_parser_t *parser;
    lxb_html_document_t *document;

    lxb_char_t data[] = "<html><head></head><body><sometag><p><button>"
                        "</button></p></sometag></body></html>";
    size_t len = sizeof(data) - 1;

    parser = lxb_html_parser_create();
    status = lxb_html_parser_init(parser);
    test_eq(status, LXB_STATUS_OK);

    /* One */
    document = lxb_html_parse_chunk_begin(parser);
    test_ne(document, NULL);

    status = lxb_html_parse_chunk_process(parser, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_parse_chunk_end(parser);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_document_destroy(document);

    /* Two */
    document = lxb_html_parse_chunk_begin(parser);
    test_ne(document, NULL);

    status = lxb_html_parse_chunk_process(parser, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_parse_chunk_end(parser);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_document_destroy(document);

    /* Three */
    document = lxb_html_parse_chunk_begin(parser);
    test_ne(document, NULL);

    status = lxb_html_parse_chunk_process(parser, data, len);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_parse_chunk_end(parser);
    test_eq(status, LXB_STATUS_OK);

    /* Serialization */
    status = lxb_html_serialize_tree_str(lxb_dom_interface_node(document),
                                         &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq(str.length, len);

    lxb_html_parser_destroy(parser);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(document_clean_collection)
{
    int i = 5;
    lxb_status_t status;
    lxb_html_document_t *document;
    lxb_dom_element_t *body;
    lxb_dom_collection_t *collection;

    lxb_char_t data[] = "<a href=/wiki>123</a>";
    size_t len = sizeof(data) - 1;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    collection = lxb_dom_collection_make(lxb_dom_interface_document(document),
                                         128);
    test_ne(collection, NULL);

    do {
        status = lxb_html_document_parse(document, data, len);
        test_eq(status, LXB_STATUS_OK);

        body = lxb_dom_interface_element(document->body);
        status = lxb_dom_elements_by_attr_begin(body, collection,
                                                (const lxb_char_t *) "href", 4,
                                                (const lxb_char_t *) "/wiki", 5,
                                                true);
        test_eq(status, LXB_STATUS_OK);
        test_eq(lxb_dom_collection_length(collection), 1);

        lxb_dom_collection_clean(collection);
        lxb_html_document_clean(document);
    }
    while (i--);

    lxb_dom_collection_destroy(collection, true);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(token_attributes)
{
    size_t i;
    lxb_status_t status;
    lexbor_dobject_t *attrs;
    lxb_html_parser_t *parser;
    lxb_html_document_t *document;

    static const lxb_char_t head[] =
        "<!DOCTYPE html PUBLIC \"-//W3C//DTD HTML 4.01//EN\" "
        "\"http://www.w3.org/TR/html4/strict.dtd\">"
        "<html lang=en><head a=b><body class=a id=b>";

    static const lxb_char_t data[] =
        "<p class=a id=b title=c>text</p>"
        "<br clear=all></br clear=all></p class=a><head a=b>"
        "<html lang=de><body class=c dir=ltr>"
        "<svg width=1><font color=red>a</font></svg>"
        "<math definitionurl=a><mi xlink:href=b></mi></math>"
        "<table><input type=hidden name=a><tr x=y></table>"
        "<a href=b href=c>link</a>";

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse_chunk_begin(document);
    test_eq(status, LXB_STATUS_OK);

    parser = document->dom_document.parser;
    attrs = parser->tkz->dobj_token_attr;

    status = lxb_html_document_parse_chunk(document, head, sizeof(head) - 1);
    test_eq(status, LXB_STATUS_OK);

    test_eq_size(lexbor_dobject_allocated(attrs), 2UL);

    for (i = 0; i < 100; i++) {
        status = lxb_html_document_parse_chunk(document, data,
                                               sizeof(data) - 1);
        test_eq(status, LXB_STATUS_OK);

        test_eq_size(lexbor_dobject_allocated(attrs), 2UL);
    }

    status = lxb_html_document_parse_chunk_end(document);
    test_eq(status, LXB_STATUS_OK);

    test_eq_size(lexbor_dobject_allocated(attrs), 2UL);

    lxb_html_document_destroy(document);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(document);
    TEST_ADD(document_three);
    TEST_ADD(document_chunk);
    TEST_ADD(document_chunk_three);

    TEST_ADD(parser);
    TEST_ADD(parser_three);
    TEST_ADD(parser_chunk);
    TEST_ADD(parser_chunk_three);

    TEST_ADD(document_clean_collection);
    TEST_ADD(token_attributes);

    TEST_RUN("lexbor/html/parse");
    TEST_RELEASE();
}
