/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <lexbor/html/parser.h>
#include <lexbor/html/interfaces/document.h>
#include <lexbor/dom/interfaces/character_data.h>
#include <lexbor/dom/interfaces/document_type.h>

#include <unit/test.h>


typedef struct {
    const char *first;
    const char *second;
    const char *comment;
}
test_cdata_entry_t;

typedef struct {
    const char *html;
    const char *public_id;
    const char *system_id;
    size_t     errors;
}
test_doctype_entry_t;


static const test_cdata_entry_t cdata_entries[] = {
    {"<svg><![c", "data[x]]></svg>", "[cdata[x]]"},
    {"<svg><![cd", "ata[x]]></svg>", "[cdata[x]]"},
    {"<svg><![cda", "ta[x]]></svg>", "[cdata[x]]"},
    {"<svg><![cdat", "a[x]]></svg>", "[cdata[x]]"},
    {"<svg><![cdata", "[x]]></svg>", "[cdata[x]]"},
    {"<svg><![CDATa", "[x]]></svg>", "[CDATa[x]]"},
    {"<math><![CdAtA", "[x]]></math>", "[CdAtA[x]]"}
};

static const test_doctype_entry_t doctype_entries[] = {
    {"<!DOCTYPE html PUBLIC \"-//W3C//DTD HTML 4.01//EN\">",
     "-//W3C//DTD HTML 4.01//EN", "", 0},
    {"<!DOCTYPE html PUBLIC\"-//W3C//DTD HTML 4.01//EN\">",
     "-//W3C//DTD HTML 4.01//EN", "", 1},
    {"<!DOCTYPE html public '-//W3C//DTD HTML 4.01//EN' "
     "'http://www.w3.org/TR/html4/strict.dtd'>",
     "-//W3C//DTD HTML 4.01//EN", "http://www.w3.org/TR/html4/strict.dtd", 0},
    {"<!DOCTYPE html SYSTEM \"about:legacy-compat\">",
     "", "about:legacy-compat", 0},
    {"<!DOCTYPE html system'about:legacy-compat'>",
     "", "about:legacy-compat", 1}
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

static bool
data_eq(const lxb_char_t *data, size_t length, const char *need)
{
    return length == strlen(need)
           && (length == 0 || memcmp(data, need, length) == 0);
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

TEST_BEGIN(doctype_keyword)
{
    size_t i, count, split, length, name_len;
    lxb_status_t status;
    const lxb_char_t *name;
    lxb_dom_document_t *dom_document;
    lxb_dom_document_type_t *doctype;
    lxb_html_parser_t *parser;
    lxb_html_document_t *document;
    lxb_html_tokenizer_t *tkz;
    const test_doctype_entry_t *entry;

    parser = lxb_html_parser_create();
    status = lxb_html_parser_init(parser);
    test_eq(status, LXB_STATUS_OK);

    tkz = lxb_html_parser_tokenizer(parser);
    count = sizeof(doctype_entries) / sizeof(test_doctype_entry_t);

    for (i = 0; i < count; i++) {
        entry = &doctype_entries[i];
        length = strlen(entry->html);

        for (split = 1; split < length; split++) {
            document = parse_chunks(parser,
                                    (const lxb_char_t *) entry->html, split,
                                    (const lxb_char_t *) entry->html + split,
                                    length - split);
            test_ne(document, NULL);

            dom_document = lxb_dom_interface_document(document);
            test_eq(dom_document->compat_mode,
                    LXB_DOM_DOCUMENT_CMODE_NO_QUIRKS);

            doctype = dom_document->doctype;
            test_ne(doctype, NULL);

            name = lxb_dom_document_type_name(doctype, &name_len);
            test_eq(data_eq(name, name_len, "html"), true);
            test_eq(data_eq(doctype->public_id.data, doctype->public_id.length,
                            entry->public_id), true);
            test_eq(data_eq(doctype->system_id.data, doctype->system_id.length,
                            entry->system_id), true);
            test_eq_size(lexbor_array_obj_length(tkz->parse_errors),
                         entry->errors);

            lxb_html_document_destroy(document);
        }
    }

    lxb_html_parser_destroy(parser);
}
TEST_END

int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(cdata_case);
    TEST_ADD(doctype_keyword);

    TEST_RUN("lexbor/html/tokenizer_chunks");
    TEST_RELEASE();
}
