/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: youdie006 <https://github.com/youdie006>
 */

#include "helper.h"


static const test_selector_case_t cases[] = {
    {
        "<!doctype html>"
        "<input id=a required><input id=b required type=checkbox>"
        "<input id=c required type=FILE><input id=d required type=x>"
        "<input id=e required type=hidden><input id=f required type=range>"
        "<input id=g required type=Color><input id=h required type=submit>"
        "<input id=i required type=image><input id=j required type=reset>"
        "<input id=k required type=button>",
        ":required",
        {{"a", 0}, {"b", 0}, {"c", 0}, {"d", 0}}
    },
    {
        "<!doctype html>"
        "<select id=a required></select><select id=b></select>"
        "<textarea id=c required></textarea><textarea id=d></textarea>"
        "<button id=e required></button><p id=f required></p>"
        "<svg><input id=g required></input><select id=h></select></svg>",
        ":required",
        {{"a", 0}, {"c", 0}}
    },
    {
        "<!doctype html>"
        "<select id=a required></select><select id=b></select>"
        "<textarea id=c required></textarea><textarea id=d></textarea>"
        "<button id=e required></button><p id=f required></p>"
        "<svg><input id=g required></input><select id=h></select></svg>",
        ":optional",
        {{"b", 0}, {"d", 0}}
    },
    {
        "<!doctype html>"
        "<input id=a><input id=b type=checkbox>"
        "<input id=c type=FILE><input id=d type=x>"
        "<input id=e type=hidden><input id=f type=range>"
        "<input id=g type=Color><input id=h type=submit>"
        "<input id=i type=image><input id=j type=reset>"
        "<input id=k type=button><input id=l required>"
        "<input id=m required type=hidden>",
        ":optional",
        {{"a", 0}, {"b", 0}, {"c", 0}, {"d", 0}}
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

    TEST_RUN("lexbor/selectors/required");
    TEST_RELEASE();
}
