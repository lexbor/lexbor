/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include "helper.h"


static const test_selector_case_t cases[] = {
    {
        "<!doctype html>"
        "<input id=a type=hidden><input id=b type=range>"
        "<input id=c type=color><input id=d type=checkbox>"
        "<input id=e type=radio><input id=f type=file>"
        "<input id=g type=submit><input id=h type=image>"
        "<input id=i type=reset><input id=j type=button>"
        "<input id=k type=CheckBox>",
        ":read-write",
        {{0}}
    },
    {
        "<!doctype html>"
        "<input id=a type=hidden><input id=b type=range>"
        "<input id=c type=color><input id=d type=checkbox>"
        "<input id=e type=radio><input id=f type=file>"
        "<input id=g type=submit><input id=h type=image>"
        "<input id=i type=reset><input id=j type=button>"
        "<input id=k type=CheckBox>",
        "input:read-only",
        {{"a", 0}, {"b", 0}, {"c", 0}, {"d", 0}, {"e", 0}, {"f", 0},
         {"g", 0}, {"h", 0}, {"i", 0}, {"j", 0}, {"k", 0}}
    },
    {
        "<!doctype html>"
        "<input id=a><input id=b type><input id=c type=text>"
        "<input id=d type=search><input id=e type=tel>"
        "<input id=f type=url><input id=g type=email>"
        "<input id=h type=password><input id=i type=date>"
        "<input id=j type=month><input id=k type=week>"
        "<input id=l type=time><input id=m type=datetime-local>"
        "<input id=n type=NUMBER><input id=o type=checkboxes>",
        ":read-write",
        {{"a", 0}, {"b", 0}, {"c", 0}, {"d", 0}, {"e", 0}, {"f", 0},
         {"g", 0}, {"h", 0}, {"i", 0}, {"j", 0}, {"k", 0}, {"l", 0},
         {"m", 0}, {"n", 0}, {"o", 0}}
    },
    {
        "<!doctype html>"
        "<input id=a><input id=b type><input id=c type=text>"
        "<input id=d type=search><input id=e type=tel>"
        "<input id=f type=url><input id=g type=email>"
        "<input id=h type=password><input id=i type=date>"
        "<input id=j type=month><input id=k type=week>"
        "<input id=l type=time><input id=m type=datetime-local>"
        "<input id=n type=NUMBER><input id=o type=checkboxes>",
        "input:read-only",
        {{0}}
    },
    {
        "<!doctype html>"
        "<input id=a readonly><input id=b disabled>"
        "<textarea id=c></textarea><textarea id=d readonly></textarea>"
        "<textarea id=e disabled></textarea>",
        ":read-write",
        {{"c", 0}}
    },
    {
        "<!doctype html>"
        "<input id=a readonly><input id=b disabled>"
        "<textarea id=c></textarea><textarea id=d readonly></textarea>"
        "<textarea id=e disabled></textarea>",
        "input:read-only, textarea:read-only",
        {{"a", 0}, {"b", 0}, {"d", 1}, {"e", 1}}
    },
    {
        "<!doctype html>"
        "<div id=a contenteditable></div><div id=b contenteditable=TRUE></div>"
        "<div id=c contenteditable=plaintext-only></div>"
        "<div id=d contenteditable=false></div>"
        "<div id=e contenteditable=foo></div><div id=f></div>",
        ":read-write",
        {{"a", 0}, {"b", 0}, {"c", 0}}
    },
    {
        "<!doctype html>"
        "<div id=a contenteditable></div><div id=b contenteditable=TRUE></div>"
        "<div id=c contenteditable=plaintext-only></div>"
        "<div id=d contenteditable=false></div>"
        "<div id=e contenteditable=foo></div><div id=f></div>",
        "div:read-only",
        {{"d", 0}, {"e", 0}, {"f", 0}}
    },
    {
        "<!doctype html>"
        "<div id=a contenteditable><p id=b><i id=c></i></p>"
        "<p id=d contenteditable=false><i id=e></i>"
        "<b id=f contenteditable></b></p><p id=g contenteditable=foo></p>"
        "</div><p id=h></p>",
        ":read-write",
        {{"a", 0}, {"b", 0}, {"c", 0}, {"f", 0}, {"g", 0}}
    },
    {
        "<!doctype html>"
        "<div id=a contenteditable><p id=b><i id=c></i></p>"
        "<p id=d contenteditable=false><i id=e></i>"
        "<b id=f contenteditable></b></p><p id=g contenteditable=foo></p>"
        "</div><p id=h></p>",
        ":read-only:not(html, head, body)",
        {{"d", 0}, {"e", 0}, {"h", 0}}
    },
    {
        "<!doctype html>"
        "<div id=a contenteditable><input id=b><input id=c readonly>"
        "<input id=d type=checkbox><textarea id=e disabled></textarea>"
        "<button id=f></button></div>"
        "<input id=g type=checkbox contenteditable>"
        "<textarea id=h contenteditable readonly></textarea>",
        ":read-write",
        {{"a", 0}, {"b", 0}, {"f", 0}}
    },
    {
        "<!doctype html>"
        "<div id=a contenteditable><input id=b><input id=c readonly>"
        "<input id=d type=checkbox><textarea id=e disabled></textarea>"
        "<button id=f></button></div>"
        "<input id=g type=checkbox contenteditable>"
        "<textarea id=h contenteditable readonly></textarea>",
        ":read-only:not(html, head, body)",
        {{"c", 0}, {"d", 0}, {"e", 0}, {"g", 0}, {"h", 0}}
    },
    {
        "<!doctype html>"
        "<x-a id=a></x-a><x-a id=b contenteditable readonly disabled></x-a>",
        ":read-write",
        {{"b", 0}}
    },
    {
        "<!doctype html>"
        "<x-a id=a></x-a><x-a id=b contenteditable readonly disabled></x-a>",
        "x-a:read-only",
        {{"a", 0}}
    },
    {
        "<!doctype html>"
        "<div id=a contenteditable><svg id=b><g id=c></g><foreignObject id=d>"
        "<p id=e></p><p id=f contenteditable></p></foreignObject></svg>"
        "<math id=g><mi id=h></mi></math></div>"
        "<svg id=i contenteditable></svg><svg id=j></svg>",
        ":read-write",
        {{"a", 0}, {"b", 0}, {"f", 0}, {"g", 0}}
    },
    {
        "<!doctype html>"
        "<div id=a contenteditable><svg id=b><g id=c></g><foreignObject id=d>"
        "<p id=e></p><p id=f contenteditable></p></foreignObject></svg>"
        "<math id=g><mi id=h></mi></math></div>"
        "<svg id=i contenteditable></svg><svg id=j></svg>",
        ":read-only:not(html, head, body)",
        {{"e", 0}}
    }
};


TEST_BEGIN(read_write_read_only)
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

    TEST_ADD(read_write_read_only);

    TEST_RUN("lexbor/selectors/read_write");
    TEST_RELEASE();
}
