/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: KainanP <https://github.com/KainanP>
 */

#include <lexbor/html/parser.h>
#include <lexbor/html/interfaces/document.h>
#include <lexbor/dom/interfaces/character_data.h>

#include <unit/test.h>


typedef struct {
    const char *html;
    const char *comment;
}
test_comment_entry_t;


/*
 * Text followed by a markup declaration that turns into a bogus comment.
 * The expected values follow the tokenizer of the HTML specification.
 */
static const test_comment_entry_t comment_entries[] = {
    {"hello<!", ""},
    {"hello<![", "["},
    {"hello<![CD", "[CD"},
    {"hello<![CDATA", "[CDATA"},
    {"hello<![CDATA[", "[CDATA["},
    {"hello<![CDX>", "[CDX"},
    {"hello<![CDATA[x]]>", "[CDATA[x]]"},
    {"hello<!-", "-"},
    {"hello<!DOC", "DOC"},
    {"hello<!x>", "x"}
};


static lxb_html_document_t *
parse_split(lxb_html_parser_t *parser, const char *html, size_t split)
{
    size_t len;
    lxb_status_t status;
    lxb_html_document_t *document;

    len = strlen(html);

    document = lxb_html_parse_chunk_begin(parser);
    if (document == NULL) {
        return NULL;
    }

    status = lxb_html_parse_chunk_process(parser, (const lxb_char_t *) html,
                                          split);
    if (status != LXB_STATUS_OK) {
        return lxb_html_document_destroy(document);
    }

    if (split < len) {
        status = lxb_html_parse_chunk_process(parser,
                                              (const lxb_char_t *) html + split,
                                              len - split);
        if (status != LXB_STATUS_OK) {
            return lxb_html_document_destroy(document);
        }
    }

    status = lxb_html_parse_chunk_end(parser);
    if (status != LXB_STATUS_OK) {
        return lxb_html_document_destroy(document);
    }

    return document;
}

static bool
check_text(lxb_dom_node_t *node, lxb_dom_node_type_t type, const char *need)
{
    lxb_dom_character_data_t *ch_data;

    if (node == NULL || node->type != type) {
        TEST_PRINTLN("Unexpected node");
        return false;
    }

    ch_data = lxb_dom_interface_character_data(node);

    if (ch_data->data.length != strlen(need)
        || memcmp(ch_data->data.data, need, ch_data->data.length) != 0)
    {
        TEST_PRINTLN("Have: \"%.*s\"; Need: \"%s\"",
                     (int) ch_data->data.length,
                     (const char *) ch_data->data.data, need);
        return false;
    }

    return true;
}

static bool
check_comment(lxb_html_parser_t *parser, const test_comment_entry_t *entry,
              size_t split)
{
    bool res;
    lxb_dom_node_t *node;
    lxb_html_document_t *document;

    document = parse_split(parser, entry->html, split);
    if (document == NULL || document->body == NULL) {
        TEST_PRINTLN("Failed to parse: \"%s\"", entry->html);
        return false;
    }

    node = lxb_dom_interface_node(document->body)->first_child;

    res = check_text(node, LXB_DOM_NODE_TYPE_TEXT, "hello")
          && check_text(node->next, LXB_DOM_NODE_TYPE_COMMENT, entry->comment)
          && node->next->next == NULL;

    if (!res) {
        TEST_PRINTLN("Input: \"%s\"; first chunk: "LEXBOR_FORMAT_Z" bytes",
                     entry->html, split);
    }

    lxb_html_document_destroy(document);

    return res;
}

static bool
check_foreign_cdata(lxb_html_parser_t *parser, const char *html, size_t split)
{
    bool res;
    lxb_dom_node_t *node;
    lxb_html_document_t *document;

    document = parse_split(parser, html, split);
    if (document == NULL || document->body == NULL) {
        TEST_PRINTLN("Failed to parse: \"%s\"", html);
        return false;
    }

    node = lxb_dom_interface_node(document->body)->first_child;

    res = node != NULL && node->local_name == LXB_TAG_SVG
          && check_text(node->first_child, LXB_DOM_NODE_TYPE_TEXT, "x")
          && node->first_child->next == NULL;

    if (!res) {
        TEST_PRINTLN("Input: \"%s\"; first chunk: "LEXBOR_FORMAT_Z" bytes",
                     html, split);
    }

    lxb_html_document_destroy(document);

    return res;
}

TEST_BEGIN(comment_after_text)
{
    size_t i, split, len;
    lxb_status_t status;
    lxb_html_parser_t *parser;
    const test_comment_entry_t *entry;

    parser = lxb_html_parser_create();
    status = lxb_html_parser_init(parser);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < sizeof(comment_entries) / sizeof(comment_entries[0]); i++) {
        entry = &comment_entries[i];
        len = strlen(entry->html);

        /* The whole input, then two chunks split at every position. */
        for (split = len; split > 0; split--) {
            test_eq(check_comment(parser, entry, split), true);
        }
    }

    lxb_html_parser_destroy(parser);
}
TEST_END

TEST_BEGIN(cdata_in_foreign_content)
{
    size_t split, len;
    lxb_status_t status;
    lxb_html_parser_t *parser;

    static const char html[] = "<svg><![CDATA[x]]></svg>";

    parser = lxb_html_parser_create();
    status = lxb_html_parser_init(parser);
    test_eq(status, LXB_STATUS_OK);

    len = sizeof(html) - 1;

    for (split = len; split > 0; split--) {
        test_eq(check_foreign_cdata(parser, html, split), true);
    }

    lxb_html_parser_destroy(parser);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(comment_after_text);
    TEST_ADD(cdata_in_foreign_content);

    TEST_RUN("lexbor/html/markup_declaration");
    TEST_RELEASE();
}
