/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>
#include <lexbor/url/url.h>


#define MEMORY_HOLD 7
#define MEMORY_ROUNDS 16000


typedef enum {
    MEMORY_NONE = 0,
    MEMORY_PATH,
    MEMORY_SEARCH,
    MEMORY_HOST,
    MEMORY_USER,
    MEMORY_PROTOCOL,
    MEMORY_HREF,
    MEMORY_CLONE,
    MEMORY_LAST
}
memory_change_t;

typedef struct {
    lxb_char_t data[1024];
    size_t     length;
}
memory_buf_t;

typedef struct {
    lxb_char_t before[16];
    lxb_url_t  url;
    lxb_char_t after[16];
}
memory_url_t;


static const lexbor_str_t memory_urls[] =
{
    lexbor_str("https://www.example.com/path/to/page.html?x=1&y=2#top"),
    lexbor_str("http://foo.org/a/b"),
    lexbor_str("https://example.com/a[1]/b?x={1}|2&{}{}{}{}{}{}{}{}{}{}{}{}"),
    lexbor_str("//cdn.example.net/x.js"),
    lexbor_str("../../img/a.png"),
    lexbor_str("https://user:pw@h.com/a"),
    lexbor_str("https://b\xc3\xbc" "cher.de/\xc3\xbc"),
    lexbor_str("mailto:a@b.c"),
    lexbor_str("http://[::1]/a"),
    lexbor_str("?q=1"),
    lexbor_str("#f"),
    lexbor_str(""),
    lexbor_str("C|/x"),
    lexbor_str("file:///C|/a/../b"),
    lexbor_str("https://example.com/a/../b/../c/../d/../e/../f"),
    lexbor_str("foo:bar baz ?q")
};

static const lexbor_str_t memory_bases[] =
{
    lexbor_str("https://base.example.org/a/b/c?q#f"),
    lexbor_str("file:///D:/a/b?q")
};


static lxb_status_t
memory_cb(const lxb_char_t *data, size_t length, void *ctx)
{
    memory_buf_t *buf = ctx;

    if (length > sizeof(buf->data) - buf->length) {
        return LXB_STATUS_ERROR_SMALL_BUFFER;
    }

    memcpy(&buf->data[buf->length], data, length);
    buf->length += length;

    return LXB_STATUS_OK;
}

static size_t
memory_size(const lexbor_mraw_t *mraw)
{
    size_t size;
    const lexbor_mem_chunk_t *chunk;

    size = 0;

    for (chunk = mraw->mem->chunk; chunk != NULL; chunk = chunk->prev) {
        size += chunk->size;
    }

    return size;
}

static lxb_url_t *
memory_change(lxb_url_t *url, lxb_url_parser_t *parser, memory_change_t change,
              size_t round)
{
    lxb_url_t *clone;
    const lexbor_str_t *href;

    static const lexbor_str_t text = lexbor_str("/looooooooooooooooooooooooong"
                                                "/pathname/xxxxxxxxxxxxxxxxx");
    static const lexbor_str_t host = lexbor_str("a-longer-host.example.org");
    static const lexbor_str_t ipv4 = lexbor_str("127.0.0.1");
    static const lexbor_str_t port = lexbor_str("81");
    static const lexbor_str_t https = lexbor_str("https:");

    switch (change) {
        case MEMORY_PATH:
            lxb_url_api_pathname_set(url, parser, text.data, text.length);
            break;

        case MEMORY_SEARCH:
            lxb_url_api_hash_set(url, parser, text.data, text.length);
            lxb_url_api_search_set(url, parser, text.data, text.length);
            lxb_url_api_hash_set(url, parser, NULL, 0);
            break;

        case MEMORY_HOST:
            lxb_url_api_hostname_set(url, parser, host.data, host.length);
            lxb_url_api_hostname_set(url, parser, ipv4.data, ipv4.length);
            lxb_url_api_hostname_set(url, parser, host.data, host.length);
            break;

        case MEMORY_USER:
            lxb_url_api_username_set(url, text.data, text.length);
            lxb_url_api_password_set(url, text.data, text.length);
            lxb_url_api_username_set(url, NULL, 0);
            break;

        case MEMORY_PROTOCOL:
            lxb_url_api_port_set(url, parser, port.data, port.length);
            lxb_url_api_protocol_set(url, parser, https.data, https.length);
            break;

        case MEMORY_HREF:
            href = &memory_urls[round % 3];
            lxb_url_api_href_set(url, parser, href->data, href->length);
            break;

        case MEMORY_CLONE:
            clone = lxb_url_clone(url->mraw, url);
            lxb_url_destroy(url);
            return clone;

        default:
            break;
    }

    return url;
}

TEST_BEGIN_ARGS(churn_change, memory_change_t change, const lxb_url_t *base)
{
    size_t i, n, size;
    lxb_url_t *url, *urls[MEMORY_HOLD] = {0};
    lxb_status_t status;
    memory_buf_t buf;
    lxb_url_parser_t parser;
    memory_buf_t *need;
    const lexbor_str_t *input;

    size = 0;

    need = lexbor_calloc(MEMORY_HOLD, sizeof(memory_buf_t));
    test_ne(need, NULL);

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < MEMORY_ROUNDS; i++) {
        if (i == MEMORY_ROUNDS / 2) {
            size = memory_size(parser.mraw);
        }

        n = i % MEMORY_HOLD;
        input = &memory_urls[(i * 7 + i / 5)
                             % (sizeof(memory_urls) / sizeof(lexbor_str_t))];

        if (urls[n] != NULL) {
            buf.length = 0;

            status = lxb_url_serialize(urls[n], memory_cb, &buf, false);
            test_eq(status, LXB_STATUS_OK);
            test_eq_u_str_n(buf.data, buf.length,
                            need[n].data, need[n].length);

            urls[n] = lxb_url_destroy(urls[n]);
        }

        lxb_url_parser_clean(&parser);

        url = lxb_url_parse(&parser, base, input->data, input->length);
        test_ne(url, NULL);

        url = memory_change(url, &parser, change, i);
        test_ne(url, NULL);

        need[n].length = 0;

        status = lxb_url_serialize(url, memory_cb, &need[n], false);
        test_eq(status, LXB_STATUS_OK);

        urls[n] = url;
    }

    test_eq_size(memory_size(parser.mraw), size);

    for (n = 0; n < MEMORY_HOLD; n++) {
        lxb_url_destroy(urls[n]);
    }

    test_eq_size(lexbor_mraw_reference_count(parser.mraw), 0UL);

    lexbor_free(need);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(churn)
{
    size_t i;
    unsigned change;
    lxb_url_t *base;
    lxb_status_t status;
    lxb_url_parser_t parser;

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < sizeof(memory_bases) / sizeof(lexbor_str_t); i++) {
        base = lxb_url_parse(&parser, NULL, memory_bases[i].data,
                             memory_bases[i].length);
        test_ne(base, NULL);

        for (change = MEMORY_NONE; change < MEMORY_LAST; change++) {
            TEST_CALL_ARGS(churn_change, (memory_change_t) change, base);
        }
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(erase_own_struct)
{
    size_t i, k;
    lxb_url_t *base;
    lxb_status_t status;
    memory_url_t own;
    lxb_url_parser_t parser, base_parser;
    const lexbor_str_t *input;

    status = lxb_url_parser_init(&base_parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    base = lxb_url_parse(&base_parser, NULL, memory_bases[0].data,
                         memory_bases[0].length);
    test_ne(base, NULL);

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < sizeof(memory_urls) / sizeof(lexbor_str_t); i++) {
        input = &memory_urls[i];

        memset(&own, 0x00, sizeof(memory_url_t));
        memset(own.before, 'b', sizeof(own.before));
        memset(own.after, 'a', sizeof(own.after));

        own.url.mraw = parser.mraw;

        status = lxb_url_parse_basic(&parser, &own.url, base, input->data,
                                     input->length, LXB_URL_STATE__UNDEF,
                                     LXB_ENCODING_AUTO);
        test_eq(status, LXB_STATUS_OK);

        test_eq(memory_change(&own.url, &parser, MEMORY_PATH, i), &own.url);
        test_eq(memory_change(&own.url, &parser, MEMORY_SEARCH, i), &own.url);

        lxb_url_erase(&own.url);
        lxb_url_erase(&own.url);

        test_eq(own.url.path.str.data, NULL);
        test_eq(own.url.query.data, NULL);
        test_eq_size(lexbor_mraw_reference_count(parser.mraw), 0UL);

        for (k = 0; k < sizeof(own.before); k++) {
            test_eq(own.before[k], 'b');
            test_eq(own.after[k], 'a');
        }

        lxb_url_parser_clean(&parser);
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);

    lxb_url_parser_memory_destroy(&base_parser);
    lxb_url_parser_destroy(&base_parser, false);
}
TEST_END

TEST_BEGIN(failed_url)
{
    size_t i;
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;

    static const lexbor_str_t inputs[] =
    {
        lexbor_str("https://a b/"),
        lexbor_str("https://a.b:99999/"),
        lexbor_str("https://user:password@[::1/"),
        lexbor_str("https://1.2.3.4.5/"),
        lexbor_str("https://xn--a^b/"),
        lexbor_str("foo://a b/"),
        lexbor_str("/a/b/c"),
        lexbor_str("")
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < sizeof(inputs) / sizeof(lexbor_str_t); i++) {
        url = lxb_url_parse(&parser, NULL, inputs[i].data, inputs[i].length);
        test_eq(url, NULL);
        test_eq(lxb_url_get(&parser), NULL);
        test_eq_size(lexbor_mraw_reference_count(parser.mraw), 0UL);

        lxb_url_parser_clean(&parser);
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(churn);
    TEST_ADD(erase_own_struct);
    TEST_ADD(failed_url);

    TEST_RUN("lexbor/url/memory");
    TEST_RELEASE();
}
