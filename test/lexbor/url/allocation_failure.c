/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>
#include <lexbor/url/url.h>


static size_t url_fail_at;
static size_t url_count;
static bool   url_reached;


static bool
url_fail(void)
{
    if (url_count++ != url_fail_at) {
        return false;
    }

    url_reached = true;

    return true;
}

static void *
url_fail_malloc(size_t size)
{
    return url_fail() ? NULL : malloc(size);
}

static void *
url_fail_realloc(void *dst, size_t size)
{
    return url_fail() ? NULL : realloc(dst, size);
}

static void *
url_fail_calloc(size_t num, size_t size)
{
    return url_fail() ? NULL : calloc(num, size);
}

TEST_BEGIN_ARGS(parse_failing, lxb_url_parser_t *parser,
                const lexbor_str_t *input)
{
    lxb_url_t *url;
    lxb_status_t status;

    url_count = 0;
    url_reached = false;

    status = lexbor_memory_setup(url_fail_malloc, url_fail_realloc,
                                 url_fail_calloc, free);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(parser, NULL, input->data, input->length);

    status = lexbor_memory_setup(malloc, realloc, calloc, free);
    test_eq(status, LXB_STATUS_OK);

    lxb_url_destroy(url);
    lxb_url_parser_clean(parser);
}
TEST_END

TEST_BEGIN(log_after_failure)
{
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;
    lexbor_plog_entry_t *error;
    static const lexbor_str_t input = lexbor_str("http://a/\\b");

    url_fail_at = 0;

    do {
        status = lxb_url_parser_init(&parser, NULL);
        test_eq(status, LXB_STATUS_OK);

        TEST_CALL_ARGS(parse_failing, &parser, &input);

        url = lxb_url_parse(&parser, NULL, input.data, input.length);
        test_ne(url, NULL);

        test_ne(parser.log, NULL);
        test_eq_size(lexbor_plog_length(parser.log), 1UL);

        error = lexbor_array_obj_get(&parser.log->list, 0);
        test_eq(error->id, LXB_URL_ERROR_TYPE_INVALID_REVERSE_SOLIDUS);
        test_eq(error->data, input.data + 9);

        lxb_url_parser_memory_destroy(&parser);
        lxb_url_parser_destroy(&parser, false);

        url_fail_at += 1;
    }
    while (url_reached);
}
TEST_END

TEST_BEGIN(idna_after_failure)
{
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;
    static const lexbor_str_t input = lexbor_str("http://\xc3\xa4.com/");
    static const lexbor_str_t host = lexbor_str("xn--4ca.com");

    url_fail_at = 0;

    do {
        status = lxb_url_parser_init(&parser, NULL);
        test_eq(status, LXB_STATUS_OK);

        TEST_CALL_ARGS(parse_failing, &parser, &input);

        url = lxb_url_parse(&parser, NULL, input.data, input.length);
        test_ne(url, NULL);

        test_eq(url->host.type, LXB_URL_HOST_TYPE_DOMAIN);
        test_eq_u_str_n(url->host.u.domain.data, url->host.u.domain.length,
                        host.data, host.length);

        lxb_url_parser_memory_destroy(&parser);
        lxb_url_parser_destroy(&parser, false);

        url_fail_at += 1;
    }
    while (url_reached);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(log_after_failure);
    TEST_ADD(idna_after_failure);

    TEST_RUN("lexbor/url/allocation_failure");
    TEST_RELEASE();
}
