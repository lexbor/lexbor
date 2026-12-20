/*
 * Copyright (C) 2025 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>
#include <lexbor/url/url.h>


typedef struct {
    const lxb_char_t *input;
}
empty_host_error_t;

typedef struct {
    lxb_url_error_type_t id;
    size_t               offset;
}
log_entry_t;

typedef struct {
    const lxb_char_t *input;
    size_t           length;
    log_entry_t      entries[3];
}
log_position_t;


TEST_BEGIN(use_log_after_free)
{
    lxb_status_t status;
    lxb_url_parser_t parser;
    lexbor_plog_entry_t *error;
    static const lexbor_str_t input = lexbor_str("x://:\n/");

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    (void) lxb_url_parse(&parser, NULL, input.data, input.length);

    while ((error = lexbor_array_obj_pop(&parser.log->list)) != NULL) {
        printf("error: %d at %s\n", error->id, error->data);
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(empty_host_after_userinfo)
{
    size_t length;
    lxb_status_t status;
    lxb_url_parser_t parser;
    lexbor_plog_entry_t *error;
    static const empty_host_error_t entries[] = {
        {(const lxb_char_t *) "https://user:pass@"},
        {(const lxb_char_t *) "https://user@"},
        {(const lxb_char_t *) "https://@"},
        {(const lxb_char_t *) "https://user:pass@/"},
        {(const lxb_char_t *) "https://user:pass@?x"},
        {(const lxb_char_t *) "https://user:pass@#x"}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (size_t i = 0; i < sizeof(entries) / sizeof(empty_host_error_t); i++) {
        length = strlen((const char *) entries[i].input);

        status = lxb_url_parse_basic(&parser, NULL, NULL, entries[i].input,
                                     length, LXB_URL_STATE__UNDEF,
                                     LXB_ENCODING_AUTO);
        test_eq(status, LXB_STATUS_ERROR_UNEXPECTED_DATA);
        test_ne(parser.log, NULL);
        test_eq_size(lexbor_plog_length(parser.log), 2UL);

        error = lexbor_array_obj_get(&parser.log->list, 0);
        test_ne(error, NULL);
        test_eq(error->id, LXB_URL_ERROR_TYPE_INVALID_CREDENTIALS);

        error = lexbor_array_obj_get(&parser.log->list, 1);
        test_ne(error, NULL);
        test_eq(error->id, LXB_URL_ERROR_TYPE_HOST_MISSING);

        lxb_url_parser_clean(&parser);
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN_ARGS(log_positions, lxb_url_parser_t *parser,
                const lxb_char_t *input, const log_position_t *pos)
{
    lexbor_plog_entry_t *error;

    test_ne(parser->log, NULL);
    test_eq_size(lexbor_plog_length(parser->log), pos->length);

    for (size_t i = 0; i < pos->length; i++) {
        error = lexbor_array_obj_get(&parser->log->list, i);

        test_eq(error->id, pos->entries[i].id);
        test_eq(error->data, input + pos->entries[i].offset);
    }
}
TEST_END

TEST_BEGIN(host_log_positions)
{
    size_t length;
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;
    static const log_position_t entries[] = {
        {(const lxb_char_t *) "http://0x7f.0.0.1/", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_NON_DECIMAL_PART, 7}}},
        {(const lxb_char_t *) "http://1.2.3.4.5/", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_TOO_MANY_PARTS, 15}}},
        {(const lxb_char_t *) "http://1.0x100.0.1/", 2,
         {{LXB_URL_ERROR_TYPE_IPV4_NON_DECIMAL_PART, 9},
          {LXB_URL_ERROR_TYPE_IPV4_OUT_OF_RANGE_PART, 9}}},
        {(const lxb_char_t *) "http://%31.0x%61.0.1/", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_NON_DECIMAL_PART, 11}}},
        {(const lxb_char_t *) "http://1.\xef\xbc\x90x\xef\xbc\x97" "f.0.1/", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_NON_DECIMAL_PART, 7}}},
        {(const lxb_char_t *) "http://a<b/", 1,
         {{LXB_URL_ERROR_TYPE_DOMAIN_INVALID_CODE_POINT, 8}}},
        {(const lxb_char_t *) "http://EXA%23mple.org/", 1,
         {{LXB_URL_ERROR_TYPE_DOMAIN_INVALID_CODE_POINT, 10}}}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (size_t i = 0; i < sizeof(entries) / sizeof(log_position_t); i++) {
        length = strlen((const char *) entries[i].input);

        url = lxb_url_parse(&parser, NULL, entries[i].input, length);

        TEST_CALL_ARGS(log_positions, &parser, entries[i].input, &entries[i]);

        lxb_url_destroy(url);
        lxb_url_parser_clean(&parser);
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(hostname_set_log_position)
{
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;
    static const lexbor_str_t input = lexbor_str("http://example.org/");
    static const log_position_t pos = {
        (const lxb_char_t *) "a<b", 1,
        {{LXB_URL_ERROR_TYPE_DOMAIN_INVALID_CODE_POINT, 1}}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, input.data, input.length);
    test_ne(url, NULL);

    lxb_url_parser_clean(&parser);

    status = lxb_url_api_hostname_set(url, &parser, pos.input,
                                      strlen((const char *) pos.input));
    test_eq(status, LXB_STATUS_ERROR_UNEXPECTED_DATA);

    TEST_CALL_ARGS(log_positions, &parser, pos.input, &pos);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(tab_newline_log_positions)
{
    size_t length;
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;
    static const log_position_t entries[] = {
        {(const lxb_char_t *) "http://a\tb/\\c", 2,
         {{LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 8},
          {LXB_URL_ERROR_TYPE_INVALID_REVERSE_SOLIDUS, 11}}},
        {(const lxb_char_t *) "http://a/\t\\b\t\t\\c", 3,
         {{LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 9},
          {LXB_URL_ERROR_TYPE_INVALID_REVERSE_SOLIDUS, 10},
          {LXB_URL_ERROR_TYPE_INVALID_REVERSE_SOLIDUS, 14}}},
        {(const lxb_char_t *) "ht\r\ntp://a/\\\n", 3,
         {{LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 12},
          {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 2},
          {LXB_URL_ERROR_TYPE_INVALID_REVERSE_SOLIDUS, 11}}},
        {(const lxb_char_t *) "http://1.2.\t3.4.5/", 2,
         {{LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 11},
          {LXB_URL_ERROR_TYPE_IPV4_TOO_MANY_PARTS, 16}}},
        {(const lxb_char_t *) "h\tttp://ex%23\nample/", 2,
         {{LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 1},
          {LXB_URL_ERROR_TYPE_DOMAIN_INVALID_CODE_POINT, 10}}}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (size_t i = 0; i < sizeof(entries) / sizeof(log_position_t); i++) {
        length = strlen((const char *) entries[i].input);

        url = lxb_url_parse(&parser, NULL, entries[i].input, length);

        TEST_CALL_ARGS(log_positions, &parser, entries[i].input, &entries[i]);

        lxb_url_destroy(url);
        lxb_url_parser_clean(&parser);
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(tab_newline_many_runs)
{
    size_t i;
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;
    lexbor_plog_entry_t *error;
    lxb_char_t input[9 + 2 * 40];

    memcpy(input, "http://a/", 9);

    for (i = 0; i < 40; i++) {
        input[9 + 2 * i] = (i % 2 == 0) ? '\n' : '\t';
        input[10 + 2 * i] = '\\';
    }

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, input, sizeof(input));
    test_ne(url, NULL);

    test_ne(parser.log, NULL);
    test_eq_size(lexbor_plog_length(parser.log), 41UL);

    error = lexbor_array_obj_get(&parser.log->list, 0);
    test_eq(error->id, LXB_URL_ERROR_TYPE_INVALID_URL_UNIT);
    test_eq(error->data, input + 9);

    for (i = 1; i <= 40; i++) {
        error = lexbor_array_obj_get(&parser.log->list, i);

        test_eq(error->id, LXB_URL_ERROR_TYPE_INVALID_REVERSE_SOLIDUS);
        test_eq(error->data, input + 8 + 2 * i);
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(control_bytes_log_positions)
{
    size_t i;
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;
    lexbor_plog_entry_t *error;
    static const lexbor_str_t input = lexbor_str("http://a/\x01" "b\x0b\tc\x0c"
                                                 "\\d\x07" "e\x08\x08\x08\x08"
                                                 "\x08\x08\x08\x08\x08\nf");
    static const lexbor_str_t path = lexbor_str("/%01b%0Bc%0C/d%07e%08%08%08%08"
                                                "%08%08%08%08%08f");
    static const log_entry_t entries[] = {
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 12},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 9},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 11},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 14},
        {LXB_URL_ERROR_TYPE_INVALID_REVERSE_SOLIDUS, 15},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 17},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 19},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 20},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 21},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 22},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 23},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 24},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 25},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 26},
        {LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 27}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, input.data, input.length);
    test_ne(url, NULL);

    test_eq_u_str_n(url->path.str.data, url->path.str.length,
                    path.data, path.length);

    test_ne(parser.log, NULL);
    test_eq_size(lexbor_plog_length(parser.log),
                 sizeof(entries) / sizeof(log_entry_t));

    for (i = 0; i < sizeof(entries) / sizeof(log_entry_t); i++) {
        error = lexbor_array_obj_get(&parser.log->list, i);

        test_eq(error->id, entries[i].id);
        test_eq(error->data, input.data + entries[i].offset);
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(port_set_log_position)
{
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;
    static const lexbor_str_t input = lexbor_str("http://example.org/");
    static const log_position_t pos = {
        (const lxb_char_t *) "9\t9999\t", 2,
        {{LXB_URL_ERROR_TYPE_INVALID_URL_UNIT, 1},
         {LXB_URL_ERROR_TYPE_PORT_OUT_OF_RANGE, 7}}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    url = lxb_url_parse(&parser, NULL, input.data, input.length);
    test_ne(url, NULL);

    lxb_url_parser_clean(&parser);

    status = lxb_url_api_port_set(url, &parser, pos.input,
                                  strlen((const char *) pos.input));
    test_eq(status, LXB_STATUS_ERROR_UNEXPECTED_DATA);

    TEST_CALL_ARGS(log_positions, &parser, pos.input, &pos);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(failed_host_memory)
{
    size_t count;
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;
    static const lexbor_str_t input = lexbor_str("http://example.org/");
    static const lexbor_str_t host = lexbor_str("a<b");
    static const char *entries[] = {
        "http://a<b/",
        "http://EXA%23mple.org/",
        "http://\xd0\xbf\xd1\x80<.com/",
        "http://\xc2\xad/",
        "http://%C2%AD/",
        "http://\xf4\x8f\xbf\xbf/"
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        url = lxb_url_parse(&parser, NULL, (const lxb_char_t *) entries[i],
                            strlen(entries[i]));
        test_eq(url, NULL);

        lxb_url_parser_clean(&parser);

        test_eq_size(lexbor_mraw_reference_count(parser.mraw), 0UL);
    }

    url = lxb_url_parse(&parser, NULL, input.data, input.length);
    test_ne(url, NULL);

    count = lexbor_mraw_reference_count(parser.mraw);

    status = lxb_url_api_hostname_set(url, &parser, host.data, host.length);
    test_eq(status, LXB_STATUS_ERROR_UNEXPECTED_DATA);

    test_eq_size(lexbor_mraw_reference_count(parser.mraw), count);

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(ipv4_large_part)
{
    size_t length;
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;
    static const log_position_t entries[] = {
        {(const lxb_char_t *) "https://99999999999999999999z.1.2.3", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_NON_NUMERIC_PART, 8}}},
        {(const lxb_char_t *) "https://0x1ffffffffg.1.2.3", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_NON_NUMERIC_PART, 8}}},
        {(const lxb_char_t *) "https://0777777777779.1.2.3", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_NON_NUMERIC_PART, 8}}},
        {(const lxb_char_t *) "https://99999999999999999999.1.2.3", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_OUT_OF_RANGE_PART, 8}}},
        {(const lxb_char_t *) "https://1.2.3.99999999999999999999", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_OUT_OF_RANGE_PART, 14}}}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (size_t i = 0; i < sizeof(entries) / sizeof(log_position_t); i++) {
        length = strlen((const char *) entries[i].input);

        url = lxb_url_parse(&parser, NULL, entries[i].input, length);
        test_eq(url, NULL);

        TEST_CALL_ARGS(log_positions, &parser, entries[i].input, &entries[i]);

        lxb_url_parser_clean(&parser);
    }

    lxb_url_parser_memory_destroy(&parser);
    lxb_url_parser_destroy(&parser, false);
}
TEST_END

TEST_BEGIN(ipv4_out_of_range_logged_once)
{
    size_t length;
    lxb_url_t *url;
    lxb_status_t status;
    lxb_url_parser_t parser;

    static const log_position_t failed[] = {
        {(const lxb_char_t *) "https://256.256.256.256/", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_OUT_OF_RANGE_PART, 8}}},
        {(const lxb_char_t *) "https://1.256.300.4/", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_OUT_OF_RANGE_PART, 10}}},
        {(const lxb_char_t *) "https://256.1.65536/", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_OUT_OF_RANGE_PART, 8}}},
        {(const lxb_char_t *) "https://256.x.1/", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_NON_NUMERIC_PART, 12}}},
        {(const lxb_char_t *) "https://256.1.1.1.1/", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_TOO_MANY_PARTS, 18}}},
        {(const lxb_char_t *) "https://256.0x1.1.1/", 2,
         {{LXB_URL_ERROR_TYPE_IPV4_NON_DECIMAL_PART, 12},
          {LXB_URL_ERROR_TYPE_IPV4_OUT_OF_RANGE_PART, 8}}}
    };

    static const log_position_t parsed[] = {
        {(const lxb_char_t *) "https://1.65536/", 1,
         {{LXB_URL_ERROR_TYPE_IPV4_OUT_OF_RANGE_PART, 10}}}
    };

    status = lxb_url_parser_init(&parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    for (size_t i = 0; i < sizeof(failed) / sizeof(log_position_t); i++) {
        length = strlen((const char *) failed[i].input);

        url = lxb_url_parse(&parser, NULL, failed[i].input, length);
        test_eq(url, NULL);

        TEST_CALL_ARGS(log_positions, &parser, failed[i].input, &failed[i]);

        lxb_url_parser_clean(&parser);
    }

    for (size_t i = 0; i < sizeof(parsed) / sizeof(log_position_t); i++) {
        length = strlen((const char *) parsed[i].input);

        url = lxb_url_parse(&parser, NULL, parsed[i].input, length);
        test_ne(url, NULL);
        test_eq(url->host.type, LXB_URL_HOST_TYPE_IPV4);
        test_eq(url->host.u.ipv4, 0x01010000);

        TEST_CALL_ARGS(log_positions, &parser, parsed[i].input, &parsed[i]);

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

    TEST_ADD(use_log_after_free);
    TEST_ADD(empty_host_after_userinfo);
    TEST_ADD(host_log_positions);
    TEST_ADD(hostname_set_log_position);
    TEST_ADD(tab_newline_log_positions);
    TEST_ADD(tab_newline_many_runs);
    TEST_ADD(control_bytes_log_positions);
    TEST_ADD(port_set_log_position);
    TEST_ADD(failed_host_memory);
    TEST_ADD(ipv4_large_part);
    TEST_ADD(ipv4_out_of_range_logged_once);

    TEST_RUN("lexbor/url/errors");
    TEST_RELEASE();
}
