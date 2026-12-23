/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>
#include <lexbor/url/url.h>


#define UNITS_LENGTH 40


typedef enum {
    UNITS_PATH = 0,
    UNITS_QUERY,
    UNITS_FRAGMENT
}
units_part_t;

typedef struct {
    lxb_char_t data[256];
    size_t     length;
}
units_buf_t;


static void
units_add(units_buf_t *buf, const char *data)
{
    size_t length = strlen(data);

    memcpy(&buf->data[buf->length], data, length);
    buf->length += length;
}

static void
units_add_n(units_buf_t *buf, lxb_char_t c, size_t length)
{
    memset(&buf->data[buf->length], c, length);
    buf->length += length;
}

static void
units_add_percent(units_buf_t *buf, unsigned c)
{
    static const char hex[] = "0123456789ABCDEF";

    units_add_n(buf, '%', 1);
    units_add_n(buf, hex[c >> 4], 1);
    units_add_n(buf, hex[c & 0x0F], 1);
}

static bool
units_in(const char *set, unsigned c)
{
    return c != 0 && c < 0x80 && strchr(set, (int) c) != NULL;
}

static bool
units_is_alphanumeric(unsigned c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')
           || (c >= 'a' && c <= 'z');
}

static bool
units_is_encoded(units_part_t part, unsigned c)
{
    if (c <= 0x20 || c >= 0x7F) {
        return true;
    }

    switch (part) {
        case UNITS_PATH:
            return units_in("\"#<>?^`{}", c);

        case UNITS_QUERY:
            return units_in("\"#<>'", c);

        case UNITS_FRAGMENT:
            return units_in("\"<>`", c);
    }

    return false;
}

TEST_BEGIN_ARGS(units_parse, lxb_url_parser_t *parser, const units_buf_t *in,
                const lxb_url_t *base, lxb_url_t **out)
{
    lxb_char_t *data;

    data = lexbor_malloc(in->length);
    test_ne(data, NULL);

    memcpy(data, in->data, in->length);

    lxb_url_parser_clean(parser);
    *out = lxb_url_parse(parser, base, data, in->length);

    lexbor_free(data);
}
TEST_END

TEST_BEGIN_ARGS(units_check, const lexbor_str_t *str, const units_buf_t *need)
{
    test_ne(str->data, NULL);
    test_eq_u_str_n(str->data, str->length, need->data, need->length);
    test_eq(str->data[str->length], 0x00);
}
TEST_END

TEST_BEGIN_ARGS(units_log, lxb_url_parser_t *parser, int type)
{
    size_t length;
    lexbor_plog_entry_t *entry;

    length = (parser->log != NULL) ? lexbor_plog_length(parser->log) : 0;

    if (type < 0) {
        test_eq_size(length, 0UL);
        return NULL;
    }

    test_eq_size(length, 1UL);

    entry = lexbor_array_obj_get(&parser->log->list, 0);
    test_eq(entry->id, (unsigned) type);
}
TEST_END

TEST_BEGIN_ARGS(units_every_byte, units_part_t part, bool relative)
{
    int type;
    size_t i, tail, segments;
    unsigned c;
    lxb_url_t *url, *base;
    lxb_status_t status;
    units_buf_t in, need, query, fragment;
    lxb_url_parser_t parser, base_parser;
    const lexbor_str_t *str;

    static const lexbor_str_t base_str = lexbor_str("https://a.b/");
    static const char *prefix[] = {"/", "/?", "/#"};

    status = lxb_url_parser_init(&base_parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    base = lxb_url_parse(&base_parser, NULL, base_str.data, base_str.length);
    test_ne(base, NULL);

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < UNITS_LENGTH; i++) {
        for (c = 0; c < 256; c++) {
            tail = UNITS_LENGTH - i;

            in.length = 0;
            need.length = 0;
            query.length = 0;
            fragment.length = 0;
            type = -1;

            units_add(&in, (relative) ? "" : "https://a.b");
            units_add(&in, prefix[part]);
            units_add_n(&in, 'x', i);
            units_add_n(&in, (lxb_char_t) c, 1);
            units_add_n(&in, 'y', tail);

            if (relative && part == UNITS_PATH && i == 0
                && (c == '/' || c == '\\'))
            {
                continue;
            }

            if (part == UNITS_PATH) {
                units_add(&need, "/");
            }

            units_add_n(&need, 'x', i);

            if (c == '\t' || c == '\n' || c == '\r') {
                type = LXB_URL_ERROR_TYPE_INVALID_URL_UNIT;
            }
            else if (part == UNITS_PATH && c == '\\') {
                units_add(&need, "/");
                type = LXB_URL_ERROR_TYPE_INVALID_REVERSE_SOLIDUS;
            }
            else if (part == UNITS_PATH && c == '?') {
                units_add_n(&query, 'y', tail);
                tail = 0;
            }
            else if (part != UNITS_FRAGMENT && c == '#') {
                units_add_n(&fragment, 'y', tail);
                tail = 0;
            }
            else if (c >= 0x80) {
                units_add(&need, "%EF%BF%BD");
            }
            else {
                if (units_is_encoded(part, c)) {
                    units_add_percent(&need, c);
                }
                else {
                    units_add_n(&need, (lxb_char_t) c, 1);
                }

                if (!units_is_alphanumeric(c)
                    && !units_in("!$&'()*+,-./:;=?@_~", c))
                {
                    type = LXB_URL_ERROR_TYPE_INVALID_URL_UNIT;
                }
            }

            units_add_n(&need, 'y', tail);

            TEST_CALL_ARGS(units_parse, &parser, &in, base, &url);
            test_ne(url, NULL);

            str = (part == UNITS_PATH) ? &url->path.str
                  : (part == UNITS_QUERY) ? &url->query : &url->fragment;

            TEST_CALL_ARGS(units_check, str, &need);
            TEST_CALL_ARGS(units_log, &parser, type);

            if (part == UNITS_PATH && c == '?') {
                TEST_CALL_ARGS(units_check, &url->query, &query);
            }

            if (part != UNITS_FRAGMENT && c == '#') {
                TEST_CALL_ARGS(units_check, &url->fragment, &fragment);
            }

            if (part == UNITS_PATH) {
                segments = (c == '/' || c == '\\') ? 2 : 1;
                test_eq_size(url->path.length, segments);
            }

            lxb_url_destroy(url);
        }
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);

    lxb_url_parser_memory_destroy(&base_parser);
    lxb_url_parser_destroy(&base_parser, false);
}
TEST_END

TEST_BEGIN(path_every_byte)
{
    TEST_CALL_ARGS(units_every_byte, UNITS_PATH, false);
    TEST_CALL_ARGS(units_every_byte, UNITS_PATH, true);
}
TEST_END

TEST_BEGIN(query_every_byte)
{
    TEST_CALL_ARGS(units_every_byte, UNITS_QUERY, false);
    TEST_CALL_ARGS(units_every_byte, UNITS_QUERY, true);
}
TEST_END

TEST_BEGIN(fragment_every_byte)
{
    TEST_CALL_ARGS(units_every_byte, UNITS_FRAGMENT, false);
    TEST_CALL_ARGS(units_every_byte, UNITS_FRAGMENT, true);
}
TEST_END

TEST_BEGIN(host_every_byte)
{
    int type;
    size_t i;
    unsigned c;
    lxb_url_t *url;
    lxb_status_t status;
    units_buf_t in, need;
    lxb_url_parser_t parser;

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (i = 1; i < UNITS_LENGTH; i++) {
        for (c = 0; c < 128; c++) {
            if (units_in("/?#\\@", c)) {
                continue;
            }

            in.length = 0;
            need.length = 0;
            type = -1;

            units_add(&in, "https://");
            units_add_n(&in, 'a', i);
            units_add_n(&in, (lxb_char_t) c, 1);
            units_add_n(&in, 'g', UNITS_LENGTH - i);
            units_add(&in, "/");

            units_add_n(&need, 'a', i);

            if (c == '\t' || c == '\n' || c == '\r') {
                type = LXB_URL_ERROR_TYPE_INVALID_URL_UNIT;
            }
            else if (c >= 'A' && c <= 'Z') {
                units_add_n(&need, (lxb_char_t) (c + 0x20), 1);
            }
            else {
                units_add_n(&need, (lxb_char_t) c, 1);

                if (!units_is_alphanumeric(c) && c != '-' && c != '.') {
                    type = LXB_URL_ERROR_TYPE_DOMAIN_TO_ASCII;
                }
            }

            units_add_n(&need, 'g', UNITS_LENGTH - i);

            TEST_CALL_ARGS(units_parse, &parser, &in, NULL, &url);

            if ((c <= 0x20 && c != '\t' && c != '\n' && c != '\r')
                || c == 0x7F || units_in("%:<>[]^|", c))
            {
                test_eq(url, NULL);
                continue;
            }

            test_ne(url, NULL);
            test_eq(url->host.type, LXB_URL_HOST_TYPE_DOMAIN);

            TEST_CALL_ARGS(units_check, &url->host.u.domain, &need);
            TEST_CALL_ARGS(units_log, &parser, type);

            lxb_url_destroy(url);
        }
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(host_labels)
{
    size_t i, k;
    lxb_url_t *url;
    lxb_status_t status;
    units_buf_t in, need;
    lxb_url_parser_t parser;

    static const struct {
        const char *data;
        bool       valid;
    }
    labels[] =
    {
        {".", true}, {"..", false}, {".-", false}, {"-.", false},
        {".-a.", false}, {".a-.", false}, {".a-b.", true}, {".ab--c.", false},
        {".a--b.", true}, {".abc--d.", true}, {".a_b.", false}, {".0.", true}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (i = 1; i < UNITS_LENGTH; i++) {
        for (k = 0; k < sizeof(labels) / sizeof(labels[0]); k++) {
            in.length = 0;
            need.length = 0;

            units_add_n(&need, 'a', i);
            units_add(&need, labels[k].data);
            units_add_n(&need, 'g', UNITS_LENGTH - i);

            units_add(&in, "https://");
            memcpy(&in.data[in.length], need.data, need.length);
            in.length += need.length;

            TEST_CALL_ARGS(units_parse, &parser, &in, NULL, &url);
            test_ne(url, NULL);

            TEST_CALL_ARGS(units_check, &url->host.u.domain, &need);
            TEST_CALL_ARGS(units_log, &parser, (labels[k].valid) ? -1
                                    : LXB_URL_ERROR_TYPE_DOMAIN_TO_ASCII);

            lxb_url_destroy(url);
        }
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(path_segments)
{
    int type;
    size_t i, k;
    lxb_url_t *url;
    lxb_status_t status;
    units_buf_t in, need;
    lxb_url_parser_t parser;

    static const struct {
        const char *data;
        const char *need;
        size_t     length;
        bool       parent;
        bool       valid;
    }
    segments[] =
    {
        {"/../", "", 1, true, true}, {"/./", "/", 2, false, true},
        {"/%2e%2E/", "", 1, true, true}, {"/%2E/", "/", 2, false, true},
        {"/.%2e/", "", 1, true, true}, {"/%2e./", "", 1, true, true},
        {"/.../", "/.../", 3, false, true}, {"/..a/", "/..a/", 3, false, true},
        {"/.a/", "/.a/", 3, false, true}, {"/a./", "/a./", 3, false, true},
        {"/%2ea/", "/%2ea/", 3, false, true}, {"%2e", "%2e", 1, false, true},
        {"/a/../", "/", 2, false, true}, {"//", "//", 3, false, true},
        {"%41", "%41", 1, false, true}, {"%4", "%4", 1, false, false},
        {"%zz", "%zz", 1, false, false}, {"%", "%", 1, false, false}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (i = 1; i < UNITS_LENGTH; i++) {
        for (k = 0; k < sizeof(segments) / sizeof(segments[0]); k++) {
            in.length = 0;
            need.length = 0;

            units_add(&in, "https://a.b/");
            units_add_n(&in, 'x', i);
            units_add(&in, segments[k].data);
            units_add_n(&in, 'y', UNITS_LENGTH - i);

            units_add(&need, "/");
            units_add_n(&need, 'x', (segments[k].parent) ? 0 : i);
            units_add(&need, segments[k].need);
            units_add_n(&need, 'y', UNITS_LENGTH - i);

            type = (segments[k].valid) ? -1
                                       : LXB_URL_ERROR_TYPE_INVALID_URL_UNIT;

            TEST_CALL_ARGS(units_parse, &parser, &in, NULL, &url);
            test_ne(url, NULL);

            TEST_CALL_ARGS(units_check, &url->path.str, &need);
            TEST_CALL_ARGS(units_log, &parser, type);
            test_eq_size(url->path.length, segments[k].length);

            lxb_url_destroy(url);
        }
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(path_every_byte);
    TEST_ADD(query_every_byte);
    TEST_ADD(fragment_every_byte);
    TEST_ADD(host_every_byte);
    TEST_ADD(host_labels);
    TEST_ADD(path_segments);

    TEST_RUN("lexbor/url/units");
    TEST_RELEASE();
}
