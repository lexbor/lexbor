/*
 * Copyright (C) 2023 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/css/css.h>


typedef struct {
    const lxb_char_t *data;
    size_t           length;
    size_t           offset;
}
expect_t;

typedef struct {
    size_t       calls;
    size_t       fail_at;
    lxb_status_t status;
}
fail_t;


static lxb_status_t
callback(const lxb_char_t *data, size_t len, void *ctx)
{
    return LXB_STATUS_OK;
}

static lxb_status_t
expect_cb(const lxb_char_t *data, size_t len, void *ctx)
{
    expect_t *expect = ctx;

    if (len > expect->length - expect->offset
        || memcmp(&expect->data[expect->offset], data, len) != 0)
    {
        return LXB_STATUS_ERROR_UNEXPECTED_RESULT;
    }

    expect->offset += len;

    return LXB_STATUS_OK;
}

static lxb_status_t
fail_cb(const lxb_char_t *data, size_t len, void *ctx)
{
    fail_t *fail = ctx;

    if (fail->calls++ == fail->fail_at) {
        return fail->status;
    }

    return LXB_STATUS_OK;
}

static lxb_char_t *
repeat(lxb_char_t *pos, const char *str, size_t count)
{
    size_t length = strlen(str);

    while (count-- > 0) {
        memcpy(pos, str, length);
        pos += length;
    }

    return pos;
}

TEST_BEGIN_ARGS(nested_serialize, const char *open, const char *close,
                const char *need_open, const char *need_last,
                const char *need_close, size_t depth)
{
    size_t name_length;
    lxb_char_t *input, *need, *end;
    lxb_status_t status;
    lxb_css_rule_t *first;
    lxb_css_rule_at_t *at;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;
    expect_t expect;

    input = lexbor_malloc((strlen(open) + strlen(close)) * depth);
    test_ne(input, NULL);

    end = repeat(input, open, depth);
    end = repeat(end, close, depth);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input,
                                      (size_t) (end - input));
    test_eq(status, LXB_STATUS_OK);
    test_ne(sst->root, NULL);

    need = lexbor_malloc(strlen(need_open) * (depth - 1) + strlen(need_last)
                         + strlen(need_close) * depth);
    test_ne(need, NULL);

    end = repeat(need, need_open, depth - 1);
    end = repeat(end, need_last, 1);
    end = repeat(end, need_close, depth);

    expect.data = need;
    expect.length = (size_t) (end - need);
    expect.offset = 0;

    status = lxb_css_rule_serialize(sst->root, expect_cb, &expect);
    test_eq(status, LXB_STATUS_OK);
    test_eq_size(expect.offset, expect.length);

    expect.offset = 0;

    status = lxb_css_rule_list_serialize(lxb_css_rule_list(sst->root),
                                         expect_cb, &expect);
    test_eq(status, LXB_STATUS_OK);
    test_eq_size(expect.offset, expect.length);

    first = lxb_css_rule_list(sst->root)->first;
    test_ne(first, NULL);

    expect.offset = 0;

    status = lxb_css_rule_serialize_chain(first, expect_cb, &expect);
    test_eq(status, LXB_STATUS_OK);
    test_eq_size(expect.offset, expect.length);

    if (first->type == LXB_CSS_RULE_STYLE) {
        expect.offset = 0;

        status = lxb_css_rule_style_serialize(lxb_css_rule_style(first),
                                              expect_cb, &expect);
        test_eq(status, LXB_STATUS_OK);
        test_eq_size(expect.offset, expect.length);
    }
    else {
        at = lxb_css_rule_at(first);
        expect.offset = 0;

        status = lxb_css_rule_at_serialize(at, expect_cb, &expect);
        test_eq(status, LXB_STATUS_OK);
        test_eq_size(expect.offset, expect.length);

        name_length = 0;

        status = lxb_css_rule_at_serialize_name(at, lexbor_serialize_length_cb,
                                                &name_length);
        test_eq(status, LXB_STATUS_OK);

        expect.offset = name_length + 1;

        status = lxb_css_at_rule_serialize(at->u.user, at->type,
                                           expect_cb, &expect);
        test_eq(status, LXB_STATUS_OK);
        test_eq_size(expect.offset, expect.length);
    }

    (void) lxb_css_stylesheet_destroy(sst, true);
    (void) lxb_css_parser_destroy(parser, true);

    lexbor_free(need);
    lexbor_free(input);
}
TEST_END

TEST_BEGIN(deep_selectors)
{
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;

    const lexbor_str_t input = lexbor_str(
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not(:not("
    ":not(:not(:not(:not(:not(:not(:not(abc");

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input.data, input.length);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_css_rule_serialize(sst->root, callback, NULL);
    test_eq(status, LXB_STATUS_OK);

    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_css_stylesheet_destroy(sst, true);
}
TEST_END

TEST_BEGIN(prepared_token)
{
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;

    const lexbor_str_t input = lexbor_str(
    "2.2-.2-.2-.2-2-.2-.2-.2-.2-.2-.2-2-2-.2-.2-.2-2-.2-.2-.2-."
    "2-.2-.2-2-.2-.2-.2-2.2-.2-.2-.2-.2-.2-2-22-.2-.2-.2-2-.2-."
    "2-.2-.2-.2-.22-.2-.2-.2-2-.2-.2-.2-.2-.2-.2-2-.2-.2-.2-2.2"
    "-.2-.2-.2-.2-.2-2-22-.2-.2-.2-2-.2-.2-.2-.2-.2-.2-2--2-.2-.22-.2.2.23");

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input.data, input.length);
    test_eq(status, LXB_STATUS_OK);

    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_css_stylesheet_destroy(sst, true);
}
TEST_END

TEST_BEGIN(eof_offset)
{
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;

    const lexbor_str_t input = lexbor_str("url((\\");

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input.data, input.length);
    test_eq(status, LXB_STATUS_OK);

    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_css_stylesheet_destroy(sst, true);
}
TEST_END

TEST_BEGIN(colon_lookup)
{
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;

    const lexbor_str_t input = lexbor_str("div {width\\\n: 100%");

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input.data, input.length);
    test_eq(status, LXB_STATUS_OK);

    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_css_stylesheet_destroy(sst, true);
}
TEST_END

TEST_BEGIN(deep_nested)
{
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;
    lxb_css_memory_t *memory;

    const lexbor_str_t input = lexbor_str("{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{width: 2px");

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input.data, input.length);
    test_eq(status, LXB_STATUS_OK);

    memory = sst->memory;

    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_css_stylesheet_destroy(sst, false);
    (void) lxb_css_memory_destroy(memory, true);
}
TEST_END

TEST_BEGIN(parser_after_destroy)
{
    lxb_char_t *have;
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;
    lxb_css_selector_list_t *list;

    const lexbor_str_t input = lexbor_str("a > b {color: red}");

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input.data, input.length);
    test_eq(status, LXB_STATUS_OK);

    (void) lxb_css_stylesheet_destroy(sst, true);

    list = lxb_css_selectors_parse(parser, (const lxb_char_t *) "c d", 3);
    test_ne(list, NULL);

    have = lxb_css_selector_serialize_list_chain_char(list, NULL);
    test_eq_str(have, "c d");
    lexbor_free(have);

    lxb_css_selector_list_destroy_memory(list);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input.data, input.length);
    test_eq(status, LXB_STATUS_OK);

    (void) lxb_css_stylesheet_destroy(sst, true);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input.data, input.length);
    test_eq(status, LXB_STATUS_OK);

    (void) lxb_css_stylesheet_destroy(sst, true);
    (void) lxb_css_parser_destroy(parser, true);
}
TEST_END

TEST_BEGIN(destroy_frees_all_rules)
{
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;
    lxb_css_memory_t *memory;

    const lexbor_str_t input = lexbor_str("a {color: red} b {color: blue}"
                                          "@media screen { c {color: green} }"
                                          "@font-face {font-family: x}"
                                          "@weird { d {color: pink} }");

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input.data, input.length);
    test_eq(status, LXB_STATUS_OK);

    memory = sst->memory;

    test_ne_size(lexbor_mraw_reference_count(memory->tree), 0);

    (void) lxb_css_stylesheet_destroy(sst, false);

    test_eq_size(lexbor_mraw_reference_count(memory->tree), 0);

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_css_parser_destroy(parser, true);
}
TEST_END

TEST_BEGIN(destroy_frees_at_rules)
{
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;
    lxb_css_memory_t *memory;

    const lexbor_str_t input = lexbor_str("@x; @x y; @x y {a {color: red}} "
                                          "@font-face {font-family: x} "
                                          "@font-face x {} @font-face; "
                                          "@namespace {b {}} @namespace x; "
                                          "@media screen {c {}} @media {} "
                                          "@media screen;");

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input.data, input.length);
    test_eq(status, LXB_STATUS_OK);

    memory = sst->memory;

    test_ne_size(lexbor_mraw_reference_count(memory->mraw), 0);
    test_ne_size(lexbor_mraw_reference_count(memory->tree), 0);

    (void) lxb_css_stylesheet_destroy(sst, false);

    test_eq_size(lexbor_mraw_reference_count(memory->mraw), 0);
    test_eq_size(lexbor_mraw_reference_count(memory->tree), 0);

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_css_parser_destroy(parser, true);
}
TEST_END

TEST_BEGIN_ARGS(destroy_first_at_rule, const char *css)
{
    lxb_status_t status;
    lxb_css_rule_t *rule;
    lxb_css_rule_list_t *root;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;
    lxb_css_memory_t *memory;

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, (const lxb_char_t *) css,
                                      strlen(css));
    test_eq(status, LXB_STATUS_OK);

    memory = sst->memory;
    root = lxb_css_rule_list(sst->root);
    rule = root->first;

    test_ne(rule, NULL);
    test_eq(rule->type, LXB_CSS_RULE_AT_RULE);

    root->first = rule->next;

    if (root->last == rule) {
        root->last = NULL;
    }

    if (rule->next != NULL) {
        rule->next->prev = NULL;
    }

    rule->next = NULL;
    rule->parent = NULL;

    (void) lxb_css_rule_destroy(rule, true);
    (void) lxb_css_stylesheet_destroy(sst, false);

    test_eq_size(lexbor_mraw_reference_count(memory->mraw), 0);
    test_eq_size(lexbor_mraw_reference_count(memory->tree), 0);

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_css_parser_destroy(parser, true);
}
TEST_END

TEST_BEGIN(destroy_at_rule_frees_block)
{
    TEST_CALL_ARGS(destroy_first_at_rule,
                   "@x y {a {color: red} b {width: 1px}} c {}");
    TEST_CALL_ARGS(destroy_first_at_rule, "@x {@y {a {}} @z;} c {}");
    TEST_CALL_ARGS(destroy_first_at_rule, "@font-face {font-family: x} c {}");
    TEST_CALL_ARGS(destroy_first_at_rule,
                   "@media screen {a {color: red}} c {}");
    TEST_CALL_ARGS(destroy_first_at_rule, "@namespace {a {color: red}} c {}");
}
TEST_END

TEST_BEGIN(serialize_nested_style)
{
    TEST_CALL_ARGS(nested_serialize, "a{", "}", "a; ", "a", "", 200000);
}
TEST_END

TEST_BEGIN(serialize_nested_at_rule)
{
    TEST_CALL_ARGS(nested_serialize, "@x{", "}", "@x {", "@x {", "}",
                   200000);
}
TEST_END

TEST_BEGIN(serialize_nested_font_face)
{
    TEST_CALL_ARGS(nested_serialize, "@font-face{", "}", "@font-face {",
                   "@font-face {", "}", 200000);
}
TEST_END

TEST_BEGIN(serialize_nested_namespace)
{
    TEST_CALL_ARGS(nested_serialize, "@namespace{", "}", "@namespace {",
                   "@namespace {", "}", 200000);
}
TEST_END

TEST_BEGIN(serialize_nested_mixed)
{
    TEST_CALL_ARGS(nested_serialize, "a{@x{", "}}", "a; @x {", "a; @x {", "}",
                   100000);
}
TEST_END

TEST_BEGIN(serialize_error_stops)
{
    size_t i, total;
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_stylesheet_t *sst;
    fail_t fail;

    const lexbor_str_t input = lexbor_str("a {color: red; b {color: blue} "
                                          "@x y {c {} d {width: 1px}}} "
                                          "@font-face {font-family: x} "
                                          "@namespace {e {}} f {} "
                                          "!g {color: red} "
                                          "@media screen {h {}} @y;");

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    sst = lxb_css_stylesheet_create(NULL);
    status = lxb_css_stylesheet_parse(sst, parser, input.data, input.length);
    test_eq(status, LXB_STATUS_OK);

    fail.calls = 0;
    fail.fail_at = SIZE_MAX;
    fail.status = LXB_STATUS_ERROR_TOO_SMALL_SIZE;

    status = lxb_css_rule_serialize(sst->root, fail_cb, &fail);
    test_eq(status, LXB_STATUS_OK);
    test_ne_size(fail.calls, 0);

    total = fail.calls;

    for (i = 0; i < total; i++) {
        fail.calls = 0;
        fail.fail_at = i;

        status = lxb_css_rule_serialize(sst->root, fail_cb, &fail);
        test_eq(status, LXB_STATUS_ERROR_TOO_SMALL_SIZE);
        test_eq_size(fail.calls, i + 1);
    }

    (void) lxb_css_stylesheet_destroy(sst, true);
    (void) lxb_css_parser_destroy(parser, true);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(deep_selectors);
    TEST_ADD(prepared_token);
    TEST_ADD(eof_offset);
    TEST_ADD(colon_lookup);
    TEST_ADD(deep_nested);
    TEST_ADD(parser_after_destroy);
    TEST_ADD(destroy_frees_all_rules);
    TEST_ADD(destroy_frees_at_rules);
    TEST_ADD(destroy_at_rule_frees_block);
    TEST_ADD(serialize_nested_style);
    TEST_ADD(serialize_nested_at_rule);
    TEST_ADD(serialize_nested_font_face);
    TEST_ADD(serialize_nested_namespace);
    TEST_ADD(serialize_nested_mixed);
    TEST_ADD(serialize_error_stops);

    TEST_RUN("lexbor/css/stylesheet");
    TEST_RELEASE();
}
