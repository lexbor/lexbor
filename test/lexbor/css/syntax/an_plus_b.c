/*
 * Copyright (C) 2021 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <lexbor/css/css.h>

#include <unit/test.h>


typedef lxb_css_selector_t *
(*lxb_test_flat_handler_f)(lxb_css_parser_t *parser,
                           const lxb_char_t *data, size_t length);

typedef lxb_css_selector_list_t *
(*lxb_test_list_handler_f)(lxb_css_parser_t *parser,
                           const lxb_char_t *data, size_t length);

typedef struct {
    char *test;
    char *result;
    char *errors;
}
lxb_test_entry_t;

static const lxb_test_entry_t selectors_list[] =
{
    {"odd",
     "2n+1",
     ""},

    {"2n+1",
     "2n+1",
     ""},

    {"2n-1",
     "2n-1",
     ""},

    {"2n",
     "2n",
     ""},

    {"2n+0",
     "2n",
     ""},

    {"2n-0",
     "2n",
     ""},

    {"3n",
     "3n",
     ""},

    {"-2n",
     "-2n",
     ""},

    {"+0n+0",
     "0",
     ""},

    {"0n+0",
     "0",
     ""},

    {"-0n+0",
     "0",
     ""},

    {"-0n-0",
     "0",
     ""},

    {"+0n-0",
     "0",
     ""},

    {"-n",
     "-n",
     ""},

    {"+n",
     "n",
     ""},

    {"1n",
     "n",
     ""},

    {"-1n",
     "-n",
     ""},

    {"1n-1",
     "n-1",
     ""},

    {"1n- 1",
     "n-1",
     ""},

    {"1n -1",
     "n-1",
     ""},

    {"1n - 1",
     "n-1",
     ""},

    {"1n+1",
     "n+1",
     ""},

    {"1n+ 1",
     "n+1",
     ""},

    {"1n + 1",
     "n+1",
     ""},

    {"1n-+1",
     "",
     "Syntax error. An+B. Unexpected token: 1"},

    {"1n--1",
     "",
     "Syntax error. An+B. Unexpected token: 1n--1"},

    {"n--0",
     "",
     "Syntax error. An+B. Unexpected token: n--0"},

    {"-n--0",
     "",
     "Syntax error. An+B. Unexpected token: -n--0"},

    {"1n--0",
     "",
     "Syntax error. An+B. Unexpected token: 1n--0"},

    {"1n+-1",
     "",
     "Syntax error. An+B. Unexpected token: -1"},

    {"1n++1",
     "",
     "Syntax error. An+B. Unexpected token: 1"},

    {"-1n++1",
     "",
     "Syntax error. An+B. Unexpected token: 1"},

    {"1.1n+1",
     "",
     "Syntax error. An+B. Unexpected token: 1.1n"},

    {"1n+1.2",
     "",
     "Syntax error. An+B. Unexpected token: 1.2"},

    {"1n-1%",
     "",
     "Syntax error. An+B. Unexpected token: %"},

    {"+ n+1",
     "",
     "Syntax error. An+B. Unexpected token:  "},

    {"- n+1",
     "",
     "Syntax error. An+B. Unexpected token: -"},

    {"even",
     "2n",
     ""},

    {"EVEN",
     "2n",
     ""},

    {"ODD",
     "2n+1",
     ""},

    {"5",
     "5",
     ""},

    {"+5",
     "5",
     ""},

    {"-5",
     "-5",
     ""},

    {"0",
     "0",
     ""},

    {"0n+5",
     "5",
     ""},

    {"0n-5",
     "-5",
     ""},

    {"-2n+1",
     "-2n+1",
     ""},

    {"100000n+100000",
     "100000n+100000",
     ""},

    {"n-36893488147419103240",
     "",
     "Syntax error. An+B. Unexpected token: n-36893488147419103240"},

    {"-n-36893488147419103240",
     "",
     "Syntax error. An+B. Unexpected token: -n-36893488147419103240"},

    {"2n-36893488147419103240",
     "",
     "Syntax error. An+B. Unexpected token: 2n-36893488147419103240"},
};

static const lxb_test_entry_t long_64_list[] =
{
    {"36893488147419103240",
     "9223372036854775807",
     ""},

    {"-36893488147419103240",
     "-9223372036854775808",
     ""},

    {"36893488147419103240n+36893488147419103240",
     "9223372036854775807n+9223372036854775807",
     ""},

    {"-36893488147419103240n- 36893488147419103240",
     "-9223372036854775808n-9223372036854775807",
     ""},

    {"1152921504606846976n+1152921504606846976",
     "1152921504606846976n+1152921504606846976",
     ""},

    {"-1152921504606846976n-1",
     "-1152921504606846976n-1",
     ""},
};

static const lxb_test_entry_t long_32_list[] =
{
    {"36893488147419103240",
     "2147483647",
     ""},

    {"-36893488147419103240",
     "-2147483648",
     ""},

    {"36893488147419103240n+36893488147419103240",
     "2147483647n+2147483647",
     ""},

    {"-36893488147419103240n- 36893488147419103240",
     "-2147483648n-2147483647",
     ""},

    {"1152921504606846976n+1152921504606846976",
     "2147483647n+2147483647",
     ""},

    {"-1152921504606846976n-1",
     "-2147483648n-1",
     ""},
};


TEST_BEGIN_ARGS(an_plus_b_list, const lxb_test_entry_t *list,
                size_t entries_length)
{
    char *test, *have, *need, *erro, *log;
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_syntax_anb_t anb;

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);

    test_eq(status, LXB_STATUS_OK);

    TEST_PRINT("\n");

    for (unsigned i = 0; i < entries_length; i++) {
        test = list[i].test;
        need = list[i].result;
        erro = list[i].errors;

        TEST_PRINTLN("%u. %s", i, test);
        TEST_PRINTLN("Need Result: %s", need);
        TEST_PRINTLN("Need Log: %s", erro);

        anb = lxb_css_syntax_anb_parse(parser,
                                       (lxb_char_t *) test, strlen(test));

        if (parser->status == LXB_STATUS_OK) {
            have = (char *) lxb_css_syntax_anb_serialize_char(&anb, NULL);
        }
        else {
            have = (char *) lxb_css_syntax_anb_serialize_char(NULL, NULL);
        }

        test_eq_str(have, need);

        if (have != NULL) {
            lexbor_free(have);
        }

        log = (char *) lxb_css_log_serialize_char(parser->log, NULL, NULL, 0);
        test_eq_str(log, erro);

        if (log != NULL) {
            lexbor_free(log);
        }
    }

    lxb_css_parser_destroy(parser, true);
}
TEST_END

TEST_BEGIN(lexbor_an_plus_b)
{
    TEST_CALL_ARGS(an_plus_b_list, selectors_list,
                   sizeof(selectors_list) / sizeof(lxb_test_entry_t));
}
TEST_END

TEST_BEGIN(lexbor_an_plus_b_long)
{
    if (LONG_MAX == INT64_MAX) {
        TEST_CALL_ARGS(an_plus_b_list, long_64_list,
                       sizeof(long_64_list) / sizeof(lxb_test_entry_t));
    }
    else {
        TEST_CALL_ARGS(an_plus_b_list, long_32_list,
                       sizeof(long_32_list) / sizeof(lxb_test_entry_t));
    }
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(lexbor_an_plus_b);
    TEST_ADD(lexbor_an_plus_b_long);

    TEST_RUN("lexbor/css/syntax/an_plus_b");
    TEST_RELEASE();
}
