/*
 * Copyright (C) 2025 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>
#include <lexbor/url/url.h>


typedef struct {
    const char *base;
    const char *input;
    const char *path;
    size_t     length;
}
test_path_length_t;

typedef struct {
    const char *prefix;
    const char *suffix;
}
test_path_grow_t;

typedef struct {
    const char *input;
    size_t     offset;
    const char *query;
    const char *fragment;
}
test_own_value_t;

typedef struct {
    const char *input;
    const char *href;
}
test_href_t;


lxb_status_t
callback(const lxb_char_t *data, size_t len, void *ctx)
{
    lexbor_str_t *str = ctx;

    memcpy(&str->data[str->length], data, len);

    str->length += len;
    str->data[str->length] = '\0';

    return LXB_STATUS_OK;
}

TEST_BEGIN(url_clone)
{
    lxb_status_t status;
    lxb_url_t *url, *cloned;
    lxb_url_parser_t parser;
    lexbor_str_t str;

    static const lexbor_str_t input = lexbor_str("https://192.168.0.1/");

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, input.data, input.length);
    test_ne(url, NULL);

    cloned = lxb_url_clone(parser.mraw, url);
    test_ne(cloned, NULL);

    str.length = 0;
    str.data = lexbor_malloc(1024);
    test_ne(str.data, NULL);

    status = lxb_url_serialize(cloned, callback, &str, false);
    test_eq(status, LXB_STATUS_OK);

    test_eq_str(str.data, input.data);

    lexbor_free(str.data);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(url_path_mem_error)
{
    lxb_status_t status;
    lxb_url_t *url, *before;
    lexbor_mraw_t mraw;
    lxb_url_parser_t parser;

    const lexbor_str_t input = lexbor_str("ftp:a\\aaaaaaaaaaaaaaaaaaaaaa\\\\\\");

    status = lexbor_mraw_init(&mraw, 8192);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_url_parser_init(&parser, &mraw);
    test_eq(status, LXB_STATUS_OK);

    before = NULL;

    for (size_t i = 0; i < 100; i++) {
        url = lxb_url_parse(&parser, NULL, input.data, input.length);
        test_ne(url, NULL);

        if (before != NULL) {
            lxb_url_destroy(before);
        }

        before = url;

        lxb_url_parser_clean(&parser);
    }

    lxb_url_parser_destroy(&parser, false);
    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(url_file_change_hostname)
{
    lxb_status_t status;
    lxb_url_t *url;
    lexbor_mraw_t mraw;
    lxb_url_parser_t parser;
    lxb_char_t *hostname;

    const lexbor_str_t input = lexbor_str("file:");

    status = lexbor_mraw_init(&mraw, 8192);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_url_parser_init(&parser, &mraw);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, input.data, input.length);
    test_ne(url, NULL);

    hostname = lexbor_malloc(1);

    status = lxb_url_api_hostname_set(url, &parser, hostname, 0);
    test_eq(status, LXB_STATUS_OK);

    lexbor_free(hostname);
    lxb_url_parser_destroy(&parser, false);
    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(url_search_params_append_after_tail_token)
{
    lxb_status_t status;
    lexbor_mraw_t *mraw;
    lxb_url_search_params_t *sp;
    lxb_url_search_entry_t *entry;
    lexbor_str_t str;

    static const lexbor_str_t input = lexbor_str("abc");

    mraw = lexbor_mraw_create();
    status = lexbor_mraw_init(mraw, 1024);
    test_eq(status, LXB_STATUS_OK);

    sp = lxb_url_search_params_init(mraw, input.data, input.length);
    test_ne(sp, NULL);

    entry = lxb_url_search_params_append(sp, (const lxb_char_t *) "k", 1,
                                             (const lxb_char_t *) "v", 1);
    test_ne(entry, NULL);

    str.length = 0;
    str.data = lexbor_malloc(1024);
    test_ne(str.data, NULL);

    status = lxb_url_search_params_serialize(sp, callback, &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq_str(str.data, "abc=&k=v");

    lexbor_free(str.data);
    lxb_url_search_params_destroy(sp);
    lexbor_mraw_destroy(mraw, true);
}
TEST_END

TEST_BEGIN(url_path_slow_path_grow)
{
    size_t i;
    lxb_status_t status;
    lxb_url_t *url;
    lexbor_mraw_t mraw;
    lxb_url_parser_t parser;
    lxb_char_t input[3 + 9 + 2000];

    memcpy(input, "http://a/", 9);
    memset(input + 9, '|', 2000);

    status = lexbor_mraw_init(&mraw, 8192);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_url_parser_init(&parser, &mraw);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, input, 9 + 2000);
    test_ne(url, NULL);

    test_eq(url->path.str.length, (size_t) (1 + 2000));
    test_eq(url->path.str.data[0], (lxb_char_t) '/');

    for (i = 1; i < url->path.str.length; i++) {
        test_eq(url->path.str.data[i], (lxb_char_t) '|');
    }

    lxb_url_parser_destroy(&parser, false);
    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(url_path_slow_path_grow_segment)
{
    size_t i, n, plen, slen;
    lxb_status_t status;
    lxb_url_t *url;
    lxb_url_parser_t parser;
    const test_path_grow_t *entry;
    lxb_char_t input[16 + 4096];
    lxb_char_t path[8 + 4096];

    static const test_path_grow_t entries[] = {
        {"http://a/|", ".."},
        {"file:///|", "c|"}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    path[0] = '/';
    path[1] = '|';

    for (i = 0; i < sizeof(entries) / sizeof(test_path_grow_t); i++) {
        entry = &entries[i];

        plen = strlen(entry->prefix);
        slen = strlen(entry->suffix);

        memcpy(input, entry->prefix, plen);

        for (n = 0; n <= 4096; n++) {
            memset(&input[plen], 'a', n);
            memcpy(&input[plen + n], entry->suffix, slen);

            memset(&path[2], 'a', n);
            memcpy(&path[2 + n], entry->suffix, slen);

            url = lxb_url_parse(&parser, NULL, input, plen + n + slen);
            test_ne(url, NULL);

            test_eq_str_n(url->path.str.data, url->path.str.length,
                          path, 2 + n + slen);

            lxb_url_destroy(url);
            lxb_url_parser_clean(&parser);
        }
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(url_path_length)
{
    size_t i, len;
    lxb_status_t status;
    lxb_url_t *url, *base;
    lxb_url_parser_t parser;
    const test_path_length_t *entry;

    static const test_path_length_t entries[] = {
        {NULL, "https://lexbor.com", "/", 1},
        {NULL, "https://lexbor.com/", "/", 1},
        {NULL, "https://lexbor.com/a", "/a", 1},
        {NULL, "https://lexbor.com/a/", "/a/", 2},
        {NULL, "https://lexbor.com//", "//", 2},
        {NULL, "https://lexbor.com/a\\", "/a/", 2},
        {NULL, "https://lexbor.com/a/.", "/a/", 2},
        {NULL, "https://lexbor.com/a/./", "/a/", 2},
        {NULL, "https://lexbor.com/a/..", "/", 1},
        {NULL, "https://lexbor.com/a/../..", "/", 1},
        {NULL, "https://lexbor.com/a/../../..?x", "/", 1},
        {NULL, "https://lexbor.com/a/b/../../../c", "/c", 1},
        {NULL, "https://lexbor.com/a/..?x", "/", 1},
        {NULL, "https://lexbor.com/a/.#x", "/a/", 2},
        {NULL, "https://lexbor.com//./c", "//c", 2},
        {NULL, "https://lexbor.com//\u00E9", "//%C3%A9", 2},
        {NULL, "https://lexbor.com/\u00E9/", "/%C3%A9/", 2},
        {NULL, "https://lexbor.com/\u00E9/.", "/%C3%A9/", 2},
        {NULL, "https://lexbor.com/\u00E9/a/..", "/%C3%A9/", 2},
        {NULL, "https://lexbor.com/\u00E9/a/../..", "/", 1},
        {NULL, "https://lexbor.com/\u00E9/a/..?x", "/%C3%A9/", 2},
        {NULL, "https://lexbor.com/a/b/../../../c/\u00E9/../../x", "/x", 1},
        {NULL, "https://lexbor.com/%2/../x", "/x", 1},
        {NULL, "https://lexbor.com/%2/..#frag", "/", 1},
        {NULL, "https://lexbor.com/a/%2/../../x", "/x", 1},
        {NULL, "https://lexbor.com/%2/", "/%2/", 2},
        {NULL, "https://lexbor.com/%?q", "/%", 1},
        {NULL, "https://lexbor.com/%#f", "/%", 1},
        {NULL, "https://lexbor.com//%2/../x", "//x", 2},
        {NULL, "https://lexbor.com/\u00E9/%2/../x", "/%C3%A9/x", 2},
        {NULL, "https://lexbor.com/.%/../x", "/x", 1},
        {NULL, "file:///C:/..", "/C:/", 2},
        {NULL, "file:///C:/%2/../..", "/C:/", 2},
        {NULL, "file:///C:/a/../..", "/C:/", 2},
        {NULL, "file:\\\\", "/", 1},
        {NULL, "file:\\\\\\\\", "//", 2},
        {"file:///C:", "/bar", "/C:/bar", 2},
        {"file:///C:/a/b", "/", "/C:/", 2},
        {"file:///C:/a/b", "/..", "/C:/", 2},
        {"https://lexbor.com/b/c/", ".", "/b/c/", 3},
        {"https://lexbor.com/b/c/", "..", "/b/", 2},
        {"https://lexbor.com/b/c/", "../../..", "/", 1},
        {"https://lexbor.com/b//", "./x", "/b//x", 3},
        {"https://lexbor.com/b/c/", "%2/../x", "/b/c/x", 3},
        {"non-spec:/p", "..//path", "//path", 2}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < sizeof(entries) / sizeof(test_path_length_t); i++) {
        entry = &entries[i];
        base = NULL;

        if (entry->base != NULL) {
            len = strlen(entry->base);

            base = lxb_url_parse(&parser, NULL, (const lxb_char_t *) entry->base,
                                 len);
            test_ne(base, NULL);

            lxb_url_parser_clean(&parser);
        }

        len = strlen(entry->input);

        url = lxb_url_parse(&parser, base, (const lxb_char_t *) entry->input,
                            len);
        test_ne(url, NULL);

        test_eq_str(url->path.str.data, entry->path);
        test_eq_size(url->path.length, entry->length);

        lxb_url_parser_clean(&parser);
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(url_pathname_invalid_percent)
{
    size_t i;
    lxb_status_t status;
    lxb_url_t *url;
    lxb_url_parser_t parser;
    const test_path_length_t *entry;

    static const lexbor_str_t input = lexbor_str("https://lexbor.com/a?q#f");
    static const test_path_length_t entries[] = {
        {NULL, "/%2/../x", "/x", 1},
        {NULL, "/a/%2/../../x", "/x", 1},
        {NULL, "/%2/", "/%2/", 2},
        {NULL, "/%2/..#frag", "/%2/..%23frag", 2},
        {NULL, "/%2/..?query", "/%2/..%3Fquery", 2},
        {NULL, "/%\u00E9/../x", "/x", 1}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, input.data, input.length);
    test_ne(url, NULL);

    for (i = 0; i < sizeof(entries) / sizeof(test_path_length_t); i++) {
        entry = &entries[i];
        lxb_url_parser_clean(&parser);

        status = lxb_url_api_pathname_set(url, &parser,
                                          (const lxb_char_t *) entry->input,
                                          strlen(entry->input));
        test_eq(status, LXB_STATUS_OK);
        test_eq_str(url->path.str.data, entry->path);
        test_eq_size(url->path.length, entry->length);
        test_eq_str(url->query.data, "q");
        test_eq_str(url->fragment.data, "f");
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(url_search_hash_set_own_value)
{
    size_t i;
    lxb_status_t status;
    lxb_url_t *url;
    lxb_url_parser_t parser;
    const test_own_value_t *entry;

    static const test_own_value_t entries[] = {
        {"https://lexbor.com/p?query-of-the-url#fragment-of-the-url", 0,
         "query-of-the-url", "fragment-of-the-url"},
        {"https://lexbor.com/p?query-of-the-url#fragment-of-the-url", 6,
         "of-the-url", "nt-of-the-url"},
        {"https://lexbor.com/p??query-of-the-url##fragment-of-the-url", 0,
         "query-of-the-url", "fragment-of-the-url"},
        {"non-spec:/p?query%20of%20the%20url#fragment%20of%20the%20url", 0,
         "query%20of%20the%20url", "fragment%20of%20the%20url"}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < sizeof(entries) / sizeof(test_own_value_t); i++) {
        entry = &entries[i];

        url = lxb_url_parse(&parser, NULL, (const lxb_char_t *) entry->input,
                            strlen(entry->input));
        test_ne(url, NULL);

        status = lxb_url_api_search_set(url, NULL,
                                        url->query.data + entry->offset,
                                        url->query.length - entry->offset);
        test_eq(status, LXB_STATUS_OK);
        test_eq_str_n(url->query.data, url->query.length,
                      entry->query, strlen(entry->query));

        status = lxb_url_api_hash_set(url, NULL,
                                      url->fragment.data + entry->offset,
                                      url->fragment.length - entry->offset);
        test_eq(status, LXB_STATUS_OK);
        test_eq_str_n(url->fragment.data, url->fragment.length,
                      entry->fragment, strlen(entry->fragment));

        lxb_url_destroy(url);
        lxb_url_parser_clean(&parser);
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(url_set_own_value)
{
    lxb_url_t *url;
    lxb_status_t status;
    const lexbor_str_t *str;
    lxb_url_parser_t parser;

    static const lexbor_str_t input = lexbor_str("https://user-name:pass-word"
                                                 "@host.example.org/path/to%5E/"
                                                 "file?query#fragment");

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, input.data, input.length);
    test_ne(url, NULL);

    str = &url->username;
    status = lxb_url_api_username_set(url, str->data + 5, str->length - 5);
    test_eq(status, LXB_STATUS_OK);
    test_eq_str(url->username.data, "name");

    str = &url->password;
    status = lxb_url_api_password_set(url, str->data + 5, str->length - 5);
    test_eq(status, LXB_STATUS_OK);
    test_eq_str(url->password.data, "word");

    str = &url->host.u.domain;
    status = lxb_url_api_hostname_set(url, NULL, str->data + 5,
                                      str->length - 5);
    test_eq(status, LXB_STATUS_OK);
    test_eq_str(url->host.u.domain.data, "example.org");

    str = &url->path.str;
    status = lxb_url_api_pathname_set(url, NULL, str->data + 5,
                                      str->length - 5);
    test_eq(status, LXB_STATUS_OK);
    test_eq_str(url->path.str.data, "/to%5E/file");
    test_eq_size(url->path.length, 2UL);

    str = &url->query;
    status = lxb_url_api_hash_set(url, NULL, str->data, str->length);
    test_eq(status, LXB_STATUS_OK);
    test_eq_str(url->fragment.data, "query");

    str = &url->path.str;
    status = lxb_url_api_search_set(url, NULL, str->data, str->length);
    test_eq(status, LXB_STATUS_OK);
    test_eq_str(url->query.data, "/to%5E/file");
    test_eq_str(url->path.str.data, "/to%5E/file");

    lxb_url_destroy(url);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(url_host_ill_formed_utf_8)
{
    size_t i;
    lxb_status_t status;
    lxb_url_t *url;
    lxb_url_parser_t parser;

    static const lexbor_str_t inputs[] = {
        lexbor_str("http://%C1%81.com/"),
        lexbor_str("http://\xC1\x81.com/"),
        lexbor_str("http://%C0%AE%C0%AE/"),
        lexbor_str("http://%E2AB/"),
        lexbor_str("http://%C2AB.com/"),
        lexbor_str("http://a%ED%A0%80.com/"),
        lexbor_str("http://a%C3.com/")
    };

    static const lexbor_str_t valid = lexbor_str("http://%C3%A9.com/");

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < sizeof(inputs) / sizeof(lexbor_str_t); i++) {
        TEST_PRINTLN("Input: %s", (const char *) inputs[i].data);

        url = lxb_url_parse(&parser, NULL, inputs[i].data, inputs[i].length);
        test_eq(url, NULL);

        lxb_url_parser_clean(&parser);
    }

    url = lxb_url_parse(&parser, NULL, valid.data, valid.length);
    test_ne(url, NULL);
    test_eq_u_str_n(url->host.u.domain.data, url->host.u.domain.length,
                    "xn--9ca.com", 11);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(url_ill_formed_utf_8)
{
    size_t i;
    lxb_status_t status;
    lxb_url_t *url;
    lexbor_str_t str;
    lxb_url_parser_t parser;
    const test_href_t *entry;

    static const test_href_t entries[] = {
        {"http://a/\xE0?q#f", "http://a/%EF%BF%BD?q#f"},
        {"http://a/b\xE0/c\xF0\x9F?d", "http://a/b%EF%BF%BD/c%EF%BF%BD?d"},
        {"http://a/\xE2\x82", "http://a/%EF%BF%BD"},
        {"http://a/\xED\xA0\x80", "http://a/%EF%BF%BD%EF%BF%BD%EF%BF%BD"},
        {"a:\xE0?q#f", "a:%EF%BF%BD?q#f"},
        {"a:\xE0#f", "a:%EF%BF%BD#f"},
        {"http://a/?\xE0#f", "http://a/?%EF%BF%BD#f"},
        {"http://a/#\xC0\x80", "http://a/#%EF%BF%BD%EF%BF%BD"},
        {"http://a/#\xF0" "ab", "http://a/#%EF%BF%BDab"},
        {"http://\xC0\x80@a/", "http://%EF%BF%BD%EF%BF%BD@a/"},
        {"http://u:\xE0@a/", "http://u:%EF%BF%BD@a/"},
        {"foo://\xE0/x", "foo://%EF%BF%BD/x"},
        {"\xC0\x80http://a/", NULL},
        {" \xE0 ", NULL},
        {"http://a/\xC0\x80", "http://a/%EF%BF%BD%EF%BF%BD"},
        {"http://a/\xE0\x20", "http://a/%EF%BF%BD"},
        {"http://a/\xC3\xA9?\xC3\xA9#\xC3\xA9",
         "http://a/%C3%A9?%C3%A9#%C3%A9"}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    str.data = lexbor_malloc(1024);
    test_ne(str.data, NULL);

    for (i = 0; i < sizeof(entries) / sizeof(test_href_t); i++) {
        entry = &entries[i];

        TEST_PRINTLN("Entry: " LEXBOR_FORMAT_Z, i);

        url = lxb_url_parse(&parser, NULL, (const lxb_char_t *) entry->input,
                            strlen(entry->input));

        if (entry->href == NULL) {
            test_eq(url, NULL);
        }
        else {
            test_ne(url, NULL);

            str.length = 0;

            status = lxb_url_serialize(url, callback, &str, false);
            test_eq(status, LXB_STATUS_OK);

            test_eq_str(str.data, entry->href);
        }

        lxb_url_parser_clean(&parser);
    }

    lexbor_free(str.data);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(url_parse_basic_used_url)
{
    size_t i;
    lxb_url_t *url, *base;
    lxb_status_t status;
    lexbor_str_t str;
    lxb_url_parser_t parser;

    static const lexbor_str_t base_str = lexbor_str("http://u:p@h.com/a?b");
    static const lexbor_str_t url_str = lexbor_str("https://user:pass@host.com"
                                                   "/path?query");

    static const test_href_t entries[] = {
        {"", "http://u:p@h.com/a?b"},
        {"?q", "http://u:p@h.com/a?q"},
        {"x", "http://u:p@h.com/x"}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    str.data = lexbor_malloc(1024);
    test_ne(str.data, NULL);

    for (i = 0; i < sizeof(entries) / sizeof(test_href_t); i++) {
        base = lxb_url_parse(&parser, NULL, base_str.data, base_str.length);
        test_ne(base, NULL);

        url = lxb_url_parse(&parser, NULL, url_str.data, url_str.length);
        test_ne(url, NULL);

        status = lxb_url_parse_basic(&parser, url, base,
                                     (const lxb_char_t *) entries[i].input,
                                     strlen(entries[i].input),
                                     LXB_URL_STATE__UNDEF, LXB_ENCODING_AUTO);
        test_eq(status, LXB_STATUS_OK);

        str.length = 0;

        status = lxb_url_serialize(url, callback, &str, false);
        test_eq(status, LXB_STATUS_OK);

        test_eq_size(str.length, strlen(entries[i].href));
        test_eq_str(str.data, entries[i].href);

        lxb_url_parser_clean(&parser);
    }

    lexbor_free(str.data);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(url_clone);
    TEST_ADD(url_path_mem_error);
    TEST_ADD(url_file_change_hostname);
    TEST_ADD(url_search_params_append_after_tail_token);
    TEST_ADD(url_path_slow_path_grow);
    TEST_ADD(url_path_slow_path_grow_segment);
    TEST_ADD(url_path_length);
    TEST_ADD(url_pathname_invalid_percent);
    TEST_ADD(url_search_hash_set_own_value);
    TEST_ADD(url_set_own_value);
    TEST_ADD(url_host_ill_formed_utf_8);
    TEST_ADD(url_ill_formed_utf_8);
    TEST_ADD(url_parse_basic_used_url);

    TEST_RUN("lexbor/url/other");
    TEST_RELEASE();
}
