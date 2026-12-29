/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include "helper.h"


static const test_selector_case_t cases[] = {
    {
        "<!doctype html>"
        "<input id=a placeholder=hint>"
        "<input id=b placeholder=hint value=''>"
        "<input id=c type=email placeholder=hint>"
        "<input id=d type=number placeholder=hint>"
        "<textarea id=e placeholder=hint></textarea>"
        "<textarea id=f placeholder=hint>\n</textarea>",
        "[id]:placeholder-shown",
        {{"a", 0}, {"b", 0}, {"c", 0}, {"d", 0}, {"e", 0}, {"f", 0}}
    },
    {
        "<!doctype html>"
        "<input id=a placeholder=hint value=x>"
        "<input id=b value=x>"
        "<input id=c placeholder=''>"
        "<textarea id=d placeholder=hint>x</textarea>"
        "<textarea id=e placeholder=hint> </textarea>"
        "<div id=f placeholder=hint></div>",
        "[id]:placeholder-shown",
        {{NULL, 0}}
    },
    {
        "<!doctype html>"
        "<input id=a type=checkbox placeholder=hint>"
        "<input id=b type=hidden placeholder=hint>"
        "<input id=c type=date placeholder=hint>"
        "<input id=d type=submit placeholder=hint>"
        "<input id=e type=unknown placeholder=hint>",
        "[id]:placeholder-shown",
        {{"e", 0}}
    }
};


TEST_BEGIN(html)
{
    size_t length = sizeof(cases) / sizeof(test_selector_case_t);

    for (size_t i = 0; i < length; i++) {
        TEST_CALL_ARGS(test_selector_case, &cases[i]);
    }
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(html);

    TEST_RUN("lexbor/selectors/placeholder_shown");
    TEST_RELEASE();
}
