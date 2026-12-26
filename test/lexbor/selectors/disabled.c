/*
 * Copyright (C) 2026 Alexander Borisov
 */

#include "helper.h"


static const test_selector_case_t cases[] = {
    {
        "<!doctype html>"
        "<form id=f><button id=a></button><button id=b disabled>"
        "</button><input id=c><input id=d disabled><select id=e>"
        "</select><select id=g disabled></select><textarea id=h>"
        "</textarea><textarea id=i disabled></textarea><fieldset id=j>"
        "</fieldset><fieldset id=k disabled></fieldset></form>",
        ":disabled",
        {{"b", 0}, {"d", 0}, {"g", 0}, {"i", 0}, {"k", 0}}
    },
    {
        "<!doctype html>"
        "<form id=f><button id=a></button><button id=b disabled>"
        "</button><input id=c><input id=d disabled><select id=e>"
        "</select><select id=g disabled></select><textarea id=h>"
        "</textarea><textarea id=i disabled></textarea><fieldset id=j>"
        "</fieldset><fieldset id=k disabled></fieldset></form>",
        ":enabled",
        {{"a", 0}, {"c", 0}, {"e", 0}, {"h", 0}, {"j", 0}}
    },
    {
        "<!doctype html>"
        "<div id=a><p id=b disabled></p><a id=c href=x disabled></a>"
        "</div><fieldset id=d disabled><p id=e disabled></p></fieldset>",
        ":disabled",
        {{"d", 0}}
    },
    {
        "<!doctype html>"
        "<div id=a><p id=b disabled></p><a id=c href=x disabled></a>"
        "</div><fieldset id=d disabled><p id=e disabled></p></fieldset>",
        ":enabled",
        {{0}}
    },
    {
        "<!doctype html>"
        "<select id=s><option id=a><option id=b disabled>"
        "<optgroup id=c><option id=d><option id=e disabled></optgroup>"
        "<optgroup id=g disabled><option id=h></optgroup></select>"
        "<datalist id=l><option id=i><option id=j disabled></datalist>",
        ":disabled",
        {{"b", 0}, {"e", 0}, {"g", 0}, {"h", 0}, {"j", 0}}
    },
    {
        "<!doctype html>"
        "<select id=s><option id=a><option id=b disabled>"
        "<optgroup id=c><option id=d><option id=e disabled></optgroup>"
        "<optgroup id=g disabled><option id=h></optgroup></select>"
        "<datalist id=l><option id=i><option id=j disabled></datalist>",
        ":enabled",
        {{"s", 0}, {"a", 0}, {"c", 0}, {"d", 0}, {"i", 0}}
    },
    {
        "<!doctype html>"
        "<select id=s disabled><option id=a><optgroup id=b>"
        "<option id=c></optgroup></select>",
        ":disabled",
        {{"s", 0}, {"a", 0}, {"b", 0}, {"c", 0}}
    },
    {
        "<!doctype html>"
        "<select id=s disabled><option id=a><optgroup id=b>"
        "<option id=c></optgroup></select>",
        ":enabled",
        {{0}}
    },
    {
        "<!doctype html>"
        "<fieldset id=a disabled><legend id=b><input id=c>"
        "<fieldset id=d><input id=e></fieldset></legend><legend id=g>"
        "<input id=h></legend><div id=i><input id=j><textarea id=k>"
        "</textarea></div><fieldset id=l><legend id=m><button id=n>"
        "</button></legend></fieldset><select id=o><option id=p>"
        "</select></fieldset>",
        ":disabled",
        {{"a", 0}, {"h", 0}, {"j", 0}, {"k", 0}, {"l", 0}, {"n", 0},
         {"o", 0}, {"p", 0}}
    },
    {
        "<!doctype html>"
        "<fieldset id=a disabled><legend id=b><input id=c>"
        "<fieldset id=d><input id=e></fieldset></legend><legend id=g>"
        "<input id=h></legend><div id=i><input id=j><textarea id=k>"
        "</textarea></div><fieldset id=l><legend id=m><button id=n>"
        "</button></legend></fieldset><select id=o><option id=p>"
        "</select></fieldset>",
        ":enabled",
        {{"c", 0}, {"d", 0}, {"e", 0}}
    },
    {
        "<!doctype html>"
        "<fieldset id=a disabled><p id=b>text</p><!--c--><legend id=c>"
        "<input id=d></legend><input id=e></fieldset>",
        ":disabled",
        {{"a", 0}, {"e", 0}}
    },
    {
        "<!doctype html>"
        "<fieldset id=a disabled><p id=b>text</p><!--c--><legend id=c>"
        "<input id=d></legend><input id=e></fieldset>",
        ":enabled",
        {{"d", 0}}
    },
    {
        "<!doctype html>"
        "<fieldset id=a><input id=b><fieldset id=c disabled>"
        "<legend id=d><input id=e></legend><input id=g></fieldset>"
        "</fieldset>",
        ":disabled",
        {{"c", 0}, {"g", 0}}
    },
    {
        "<!doctype html>"
        "<fieldset id=a><input id=b><fieldset id=c disabled>"
        "<legend id=d><input id=e></legend><input id=g></fieldset>"
        "</fieldset>",
        ":enabled",
        {{"a", 0}, {"b", 0}, {"e", 0}}
    },
    {
        "<!doctype html>"
        "<fieldset id=a disabled><fieldset id=b disabled><legend id=c>"
        "<input id=d></legend></fieldset></fieldset>",
        ":disabled",
        {{"a", 0}, {"b", 0}, {"d", 0}}
    },
    {
        "<!doctype html>"
        "<fieldset id=a disabled><fieldset id=b disabled><legend id=c>"
        "<input id=d></legend></fieldset></fieldset>",
        ":enabled",
        {{0}}
    },
    {
        "<!doctype html>"
        "<x-a id=a></x-a><x-a id=b disabled></x-a>",
        ":disabled",
        {{0}}
    },
    {
        "<!doctype html>"
        "<x-a id=a></x-a><x-a id=b disabled></x-a>",
        ":enabled",
        {{0}}
    },
    {
        "<!doctype html>"
        "<select id=s disabled><datalist id=l><option id=o></datalist>"
        "</select>",
        ":disabled",
        {{"s", 0}}
    },
    {
        "<!doctype html>"
        "<select id=s disabled><datalist id=l><option id=o></datalist>"
        "</select>",
        ":enabled",
        {{"o", 0}}
    },
    {
        "<!doctype html>"
        "<select id=s disabled><option id=a><div><option id=b></div>"
        "</select>",
        ":disabled",
        {{"s", 0}, {"a", 0}}
    },
    {
        "<!doctype html>"
        "<select id=s disabled><option id=a><div><option id=b></div>"
        "</select>",
        ":enabled",
        {{"b", 0}}
    },
    {
        "<!doctype html>"
        "<select id=s disabled><optgroup id=a><div><optgroup id=b>"
        "<option id=c></optgroup></div></optgroup></select>",
        ":disabled",
        {{"s", 0}, {"a", 0}, {"b", 0}}
    },
    {
        "<!doctype html>"
        "<select id=s disabled><optgroup id=a><div><optgroup id=b>"
        "<option id=c></optgroup></div></optgroup></select>",
        ":enabled",
        {{"c", 0}}
    },
    {
        "<!doctype html>"
        "<svg><fieldset id=a disabled><input id=b disabled></input>"
        "<foreignObject><input id=c></foreignObject></fieldset></svg>",
        ":disabled",
        {{0}}
    },
    {
        "<!doctype html>"
        "<svg><fieldset id=a disabled><input id=b disabled></input>"
        "<foreignObject><input id=c></foreignObject></fieldset></svg>",
        ":enabled",
        {{"c", 0}}
    },
    {
        "<!doctype html>"
        "<svg><fieldset id=a disabled><input id=b disabled></input>"
        "<foreignObject><input id=c></foreignObject></fieldset></svg>",
        ":read-write",
        {{"c", 0}}
    },
    {
        "<!doctype html>"
        "<fieldset id=a disabled><legend id=b><input id=c>"
        "<fieldset id=d><input id=e></fieldset></legend><legend id=g>"
        "<input id=h></legend><div id=i><input id=j><textarea id=k>"
        "</textarea></div><fieldset id=l><legend id=m><button id=n>"
        "</button></legend></fieldset><select id=o><option id=p>"
        "</select></fieldset>",
        "input:read-write, textarea:read-write",
        {{"c", 0}, {"e", 0}}
    },
    {
        "<!doctype html>"
        "<fieldset id=a disabled><legend id=b><input id=c>"
        "<fieldset id=d><input id=e></fieldset></legend><legend id=g>"
        "<input id=h></legend><div id=i><input id=j><textarea id=k>"
        "</textarea></div><fieldset id=l><legend id=m><button id=n>"
        "</button></legend></fieldset><select id=o><option id=p>"
        "</select></fieldset>",
        "input:read-only, textarea:read-only",
        {{"h", 0}, {"j", 0}, {"k", 1}}
    },
    {
        "<!doctype html>"
        "<form id=f><button id=a></button><button id=b disabled>"
        "</button><input id=c><input id=d disabled><select id=e>"
        "</select><select id=g disabled></select><textarea id=h>"
        "</textarea><textarea id=i disabled></textarea><fieldset id=j>"
        "</fieldset><fieldset id=k disabled></fieldset></form>",
        "button:not(:disabled)",
        {{"a", 0}}
    },
    {
        "<!doctype html>"
        "<form id=f><button id=a></button><button id=b disabled>"
        "</button><input id=c><input id=d disabled><select id=e>"
        "</select><select id=g disabled></select><textarea id=h>"
        "</textarea><textarea id=i disabled></textarea><fieldset id=j>"
        "</fieldset><fieldset id=k disabled></fieldset></form>",
        "form:has(:disabled) > input:enabled",
        {{"c", 0}}
    }
};


TEST_BEGIN(disabled_enabled)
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

    TEST_ADD(disabled_enabled);

    TEST_RUN("lexbor/selectors/disabled");
    TEST_RELEASE();
}
