/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>
#include <lexbor/url/url.h>


typedef struct {
    lexbor_str_t input;
    lexbor_str_t fragment;
}
serialize_entry_t;

typedef struct {
    lexbor_str_t input;
    lexbor_str_t unicode;
}
serialize_idna_entry_t;

typedef struct {
    lexbor_str_t input;
    lexbor_str_t host;
}
serialize_host_entry_t;

typedef struct {
    lxb_char_t   data[128];
    size_t       length;
    size_t       calls;
    lxb_status_t status;
}
serialize_ctx_t;


static const serialize_entry_t entries[] = {
    {
        lexbor_str("https://example.org/"),
        {NULL, 0}
    },
    {
        lexbor_str("https://example.org/#"),
        lexbor_str("")
    },
    {
        lexbor_str("https://example.org/#frag"),
        lexbor_str("frag")
    },
    {
        lexbor_str("https://example.org/?"),
        {NULL, 0}
    },
    {
        lexbor_str("https://example.org/?#"),
        lexbor_str("")
    },
    {
        lexbor_str("https://example.org/?#frag"),
        lexbor_str("frag")
    },
    {
        lexbor_str("https://example.org/?q=1"),
        {NULL, 0}
    },
    {
        lexbor_str("https://example.org/?q=1#"),
        lexbor_str("")
    },
    {
        lexbor_str("https://example.org/?q=1#frag"),
        lexbor_str("frag")
    },
    {
        lexbor_str("https://example.org/#a b"),
        lexbor_str("a%20b")
    },
    {
        lexbor_str("https://example.org/#a%20b"),
        lexbor_str("a%20b")
    },
    {
        lexbor_str("https://example.org/#\xC3\xA9?x#y"),
        lexbor_str("%C3%A9?x#y")
    }
};

static const serialize_idna_entry_t idna_entries[] = {
    {
        lexbor_str("https://example.org/"),
        lexbor_str("https://example.org/")
    },
    {
        lexbor_str("https://xn--zca.example/"),
        lexbor_str("https://\xC3\x9F.example/")
    },
    {
        lexbor_str("https://\xC3\xA4.example/"),
        lexbor_str("https://\xC3\xA4.example/")
    },
    {
        lexbor_str("https://xn--/"),
        lexbor_str("https://xn--/")
    },
    {
        lexbor_str("https://xn--a-.example/"),
        lexbor_str("https://xn--a-.example/")
    },
    {
        lexbor_str("https://xn--a/"),
        lexbor_str("https://xn--a/")
    },
    {
        lexbor_str("https://xn--8i7caa.example/"),
        lexbor_str("https://xn--8i7caa.example/")
    },
    {
        lexbor_str("https://xn--a.xn--zca/"),
        lexbor_str("https://xn--a.xn--zca/")
    },
    {
        lexbor_str("https://\xC3\x9F.xn--4ca/"),
        lexbor_str("https://\xC3\x9F.\xC3\xA4/")
    },
    {
        lexbor_str("file://xn--zca/p"),
        lexbor_str("file://\xC3\x9F/p")
    },
    {
        lexbor_str("foo://xn--zca/p"),
        lexbor_str("foo://xn--zca/p")
    },
    {
        lexbor_str("foo://ABC/p"),
        lexbor_str("foo://ABC/p")
    },
    {
        lexbor_str("foo://\xC3\x9F/p"),
        lexbor_str("foo://%C3%9F/p")
    },
    {
        lexbor_str("foo://%C3%9F.xn--4ca/p"),
        lexbor_str("foo://%C3%9F.xn--4ca/p")
    },
    {
        lexbor_str("foo://user@XN--ZCA:99/p?q#f"),
        lexbor_str("foo://user@XN--ZCA:99/p?q#f")
    }
};

static const serialize_host_entry_t host_entries[] = {
    {
        lexbor_str("https://xn--zca.example/"),
        lexbor_str("\xC3\x9F.example")
    },
    {
        lexbor_str("https://1.2.3.4/"),
        lexbor_str("1.2.3.4")
    },
    {
        lexbor_str("https://[::1]/"),
        lexbor_str("[::1]")
    },
    {
        lexbor_str("foo://xn--zca/"),
        lexbor_str("xn--zca")
    },
    {
        lexbor_str("foo://ABC/"),
        lexbor_str("ABC")
    },
    {
        lexbor_str("foo://[::1]/"),
        lexbor_str("[::1]")
    },
    {
        lexbor_str("foo:///p"),
        lexbor_str("")
    }
};


static lxb_status_t
serialize_callback(const lxb_char_t *data, size_t length, void *ctx)
{
    serialize_ctx_t *context = ctx;

    context->calls++;

    if (data == NULL || length > sizeof(context->data) - context->length) {
        return LXB_STATUS_ERROR;
    }

    memcpy(context->data + context->length, data, length);
    context->length += length;

    return context->status;
}

TEST_BEGIN_ARGS(test_serialize_fragment, const serialize_entry_t *entry,
                lxb_status_t callback_status)
{
    size_t calls;
    lxb_status_t status;
    lxb_url_t *url;
    lxb_url_parser_t parser;
    serialize_ctx_t context = {0};

    TEST_PRINTLN("URL: %.*s", (int) entry->input.length, entry->input.data);

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, entry->input.data, entry->input.length);
    test_ne(url, NULL);

    context.status = callback_status;
    status = lxb_url_serialize_fragment(url, serialize_callback, &context);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);

    /* An empty fragment calls the callback; an absent fragment does not. */
    calls = (entry->fragment.data != NULL) ? 1 : 0;
    test_eq_size(context.calls, calls);
    test_eq(status, calls != 0 ? callback_status : LXB_STATUS_OK);

    if (entry->fragment.data != NULL) {
        test_eq_str_n(context.data, context.length,
                      entry->fragment.data, entry->fragment.length);
    }
    else {
        test_eq_size(context.length, 0);
    }
}
TEST_END

TEST_BEGIN(serialize_fragment)
{
    for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        TEST_CALL_ARGS(test_serialize_fragment, &entries[i], LXB_STATUS_OK);
    }
}
TEST_END

TEST_BEGIN(serialize_fragment_callback_error)
{
    for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        TEST_CALL_ARGS(test_serialize_fragment, &entries[i],
                       LXB_STATUS_ERROR_UNEXPECTED_DATA);
    }
}
TEST_END

TEST_BEGIN_ARGS(test_serialize_idna, lxb_unicode_idna_t *idna,
                const serialize_idna_entry_t *entry)
{
    lxb_status_t status;
    lxb_url_t *url;
    lxb_url_parser_t parser;
    serialize_ctx_t context = {0};

    TEST_PRINTLN("URL: %.*s", (int) entry->input.length, entry->input.data);

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, entry->input.data, entry->input.length);
    test_ne(url, NULL);

    status = lxb_url_serialize_idna(idna, url, serialize_callback,
                                    &context, false);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);

    test_eq(status, LXB_STATUS_OK);
    test_eq_str_n(context.data, context.length,
                  entry->unicode.data, entry->unicode.length);
}
TEST_END

TEST_BEGIN(serialize_idna)
{
    size_t i;
    lxb_status_t status;
    lxb_unicode_idna_t idna;

    status = lxb_unicode_idna_init(&idna);
    test_eq(status, LXB_STATUS_OK);

    /* One IDNA object for all entries: an error must not affect the next. */

    for (i = 0; i < sizeof(idna_entries) / sizeof(idna_entries[0]); i++) {
        TEST_CALL_ARGS(test_serialize_idna, &idna, &idna_entries[i]);
    }

    (void) lxb_unicode_idna_destroy(&idna, false);
}
TEST_END

TEST_BEGIN_ARGS(test_serialize_host_unicode, lxb_unicode_idna_t *idna,
                const serialize_host_entry_t *entry)
{
    lxb_status_t status;
    lxb_url_t *url;
    lxb_url_parser_t parser;
    serialize_ctx_t context = {0};

    TEST_PRINTLN("URL: %.*s", (int) entry->input.length, entry->input.data);

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, entry->input.data, entry->input.length);
    test_ne(url, NULL);

    status = lxb_url_serialize_host_unicode(idna, lxb_url_host(url),
                                            serialize_callback, &context);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);

    test_eq(status, LXB_STATUS_OK);
    test_eq_str_n(context.data, context.length,
                  entry->host.data, entry->host.length);
}
TEST_END

TEST_BEGIN(serialize_host_unicode)
{
    size_t i;
    lxb_status_t status;
    lxb_unicode_idna_t idna;

    status = lxb_unicode_idna_init(&idna);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < sizeof(host_entries) / sizeof(host_entries[0]); i++) {
        TEST_CALL_ARGS(test_serialize_host_unicode, &idna, &host_entries[i]);
    }

    (void) lxb_unicode_idna_destroy(&idna, false);
}
TEST_END


int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(serialize_fragment);
    TEST_ADD(serialize_fragment_callback_error);
    TEST_ADD(serialize_idna);
    TEST_ADD(serialize_host_unicode);

    TEST_RUN("lexbor/url/serialize");
    TEST_RELEASE();
}
