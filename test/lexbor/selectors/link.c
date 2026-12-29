/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: youdie006 <https://github.com/youdie006>
 */

#include "helper.h"


static const test_selector_case_t cases[] = {
    {
        "<!doctype html>"
        "<link id=a rel=stylesheet href=u><base id=b href=u>"
        "<a id=c href=u></a><a id=d href></a><a id=e name=u></a>"
        "<map id=f href=u><area id=g href=u><area id=h></map>",
        ":link",
        {{"c", 0}, {"d", 0}, {"g", 0}}
    },
    {
        "<!doctype html>"
        "<link id=a rel=stylesheet href=u><base id=b href=u>"
        "<a id=c href=u></a><a id=d href></a><a id=e name=u></a>"
        "<map id=f href=u><area id=g href=u><area id=h></map>",
        ":any-link",
        {{"c", 0}, {"d", 0}, {"g", 0}}
    },
    {
        "<!doctype html>"
        "<svg><a id=a href=u></a><a id=b xlink:href=u></a>"
        "<area id=c href=u></area></svg>"
        "<math><a id=d href=u></a><area id=e href=u></area>"
        "<a id=f xlink:href=u></a><a id=g xlink:href=u href=u></a>"
        "<a id=h></a><mrow id=i href=u></mrow></math>",
        ":link",
        {{"a", 0}, {"b", 0}, {"d", 0}, {"g", 0}}
    },
    {
        "<!doctype html>"
        "<svg><a id=a href=u></a><a id=b xlink:href=u></a>"
        "<area id=c href=u></area></svg>"
        "<math><a id=d href=u></a><area id=e href=u></area>"
        "<a id=f xlink:href=u></a><a id=g xlink:href=u href=u></a>"
        "<a id=h></a><mrow id=i href=u></mrow></math>",
        ":any-link",
        {{"a", 0}, {"b", 0}, {"d", 0}, {"g", 0}}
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

    TEST_RUN("lexbor/selectors/link");
    TEST_RELEASE();
}
