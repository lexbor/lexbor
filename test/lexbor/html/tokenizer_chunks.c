/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <lexbor/html/parser.h>
#include <lexbor/html/interfaces/document.h>
#include <lexbor/dom/interfaces/character_data.h>

#include <unit/test.h>


typedef struct {
    const char *first;
    const char *second;
    const char *comment;
}
test_cdata_entry_t;


static const test_cdata_entry_t cdata_entries[] = {
    {"<svg><![c", "data[x]]></svg>", "[cdata[x]]"},
    {"<svg><![cd", "ata[x]]></svg>", "[cdata[x]]"},
    {"<svg><![cda", "ta[x]]></svg>", "[cdata[x]]"},
    {"<svg><![cdat", "a[x]]></svg>", "[cdata[x]]"},
    {"<svg><![cdata", "[x]]></svg>", "[cdata[x]]"},
    {"<svg><![CDATa", "[x]]></svg>", "[CDATa[x]]"},
    {"<math><![CdAtA", "[x]]></math>", "[CdAtA[x]]"}
};


static lxb_html_document_t *
parse_chunks(lxb_html_parser_t *parser,
             const lxb_char_t *first, size_t first_len,
             const lxb_char_t *second, size_t second_len)
{
    lxb_status_t status;
    lxb_html_document_t *document;

    document = lxb_html_parse_chunk_begin(parser);
    if (document == NULL) {
        return NULL;
    }

    status = lxb_html_parse_chunk_process(parser, first, first_len);
    if (status != LXB_STATUS_OK) {
        return lxb_html_document_destroy(document);
    }

    status = lxb_html_parse_chunk_process(parser, second, second_len);
    if (status != LXB_STATUS_OK) {
        return lxb_html_document_destroy(document);
    }

    status = lxb_html_parse_chunk_end(parser);
    if (status != LXB_STATUS_OK) {
        return lxb_html_document_destroy(document);
    }

    return document;
}

TEST_BEGIN(cdata_case)
{
    size_t i, length;
    lxb_status_t status;
    lxb_dom_node_t *element, *comment;
    lxb_dom_character_data_t *ch_data;
    lxb_html_parser_t *parser;
    lxb_html_document_t *document;
    const test_cdata_entry_t *entry;

    parser = lxb_html_parser_create();
    status = lxb_html_parser_init(parser);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < sizeof(cdata_entries) / sizeof(test_cdata_entry_t); i++) {
        entry = &cdata_entries[i];

        document = parse_chunks(parser,
                                (const lxb_char_t *) entry->first,
                                strlen(entry->first),
                                (const lxb_char_t *) entry->second,
                                strlen(entry->second));
        test_ne(document, NULL);

        element = lxb_dom_interface_node(document->body)->first_child;
        test_ne(element, NULL);
        test_eq(element->next, NULL);

        comment = element->first_child;
        test_ne(comment, NULL);
        test_eq(comment->type, LXB_DOM_NODE_TYPE_COMMENT);
        test_eq(comment->next, NULL);

        ch_data = lxb_dom_interface_character_data(comment);
        length = strlen(entry->comment);

        test_eq_size(ch_data->data.length, length);
        test_eq(memcmp(ch_data->data.data, entry->comment, length), 0);

        lxb_html_document_destroy(document);
    }

    lxb_html_parser_destroy(parser);
}
TEST_END

int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(cdata_case);

    TEST_RUN("lexbor/html/tokenizer_chunks");
    TEST_RELEASE();
}
