
/*
 * Copyright (C) 2021 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <lexbor/css/css.h>

#include <unit/test.h>

typedef lxb_css_selector_list_t *
(*lxb_test_list_handler_f)(lxb_css_parser_t *parser,
                           const lxb_char_t *data, size_t length);

typedef struct {
    char *test;
    char *result;
    char *errors;
    lxb_test_list_handler_f handler;
}
lxb_test_entry_t;

typedef struct {
    const char *selector;
}
lxb_test_destroy_entry_t;

static const lxb_test_entry_t selectors_list[] =
{
    {"a",
     "a",
     "",
     lxb_css_selectors_parse},

    {".super",
     ".super",
     "",
     lxb_css_selectors_parse},

    {".\xC3\x9C" "ber",
     ".\xC3\x9C" "ber",
     "",
     lxb_css_selectors_parse},

    {".a\xC2\xB7" "b",
     ".a\xC2\xB7" "b",
     "",
     lxb_css_selectors_parse},

    {".\xCD\xBD" "x",
     ".\xCD\xBD" "x",
     "",
     lxb_css_selectors_parse},

    {".\xC3\xB7" "x",
     "",
     "Syntax error. Selectors. Unexpected token: \xC3\xB7",
     lxb_css_selectors_parse},

    {".\xCD\xBE" "x",
     "",
     "Syntax error. Selectors. Unexpected token: \xCD\xBE",
     lxb_css_selectors_parse},

    {".;x",
     "",
     "Syntax error. Selectors. Unexpected token: ;",
     lxb_css_selectors_parse},

    {" .super ",
     ".super",
     "",
     lxb_css_selectors_parse},

    {".super 1%",
     "",
     "Syntax error. Selectors. Unexpected token: 1%",
     lxb_css_selectors_parse},

    {"#hash",
     "#hash",
     "",
     lxb_css_selectors_parse},

    {"*|*",
     "*|*",
     "",
     lxb_css_selectors_parse},

    {"*|div",
     "*|div",
     "",
     lxb_css_selectors_parse},

    {"|div",
     "|div",
     "",
     lxb_css_selectors_parse},

    {"* |div",
     "* |div",
     "",
     lxb_css_selectors_parse},

    {"html|div",
     "html|div",
     "",
     lxb_css_selectors_parse},

    {"html |div",
     "html |div",
     "",
     lxb_css_selectors_parse},

    {"[refs='link']",
     "[refs=\"link\"]",
     "",
     lxb_css_selectors_parse},

    {" [ refs = 'link' ] ",
     "[refs=\"link\"]",
     "",
     lxb_css_selectors_parse},

    {"[refs=\"link\"]",
     "[refs=\"link\"]",
     "",
     lxb_css_selectors_parse},

    {"[refs='link'i]",
     "[refs=\"link\"i]",
     "",
     lxb_css_selectors_parse},

    {"[refs='link' i]",
     "[refs=\"link\"i]",
     "",
     lxb_css_selectors_parse},

    {"[refs='link' i ]",
     "[refs=\"link\"i]",
     "",
     lxb_css_selectors_parse},

    {"[|refs]",
     "[refs]",
     "",
     lxb_css_selectors_parse},

    {"[|refs='link']",
     "[refs=\"link\"]",
     "",
     lxb_css_selectors_parse},

    {"[*|refs]",
     "[*|refs]",
     "",
     lxb_css_selectors_parse},

    {"[*|refs='link']",
     "[*|refs=\"link\"]",
     "",
     lxb_css_selectors_parse},

    {"[ *|refs = 'link' i ]",
     "[*|refs=\"link\"i]",
     "",
     lxb_css_selectors_parse},

    {"[*|refs|='en']",
     "[*|refs|=\"en\"]",
     "",
     lxb_css_selectors_parse},

    {"*|div[*|refs]",
     "*|div[*|refs]",
     "",
     lxb_css_selectors_parse},

    {"[*|refs",
     "[*|refs]",
     "Syntax error. Selectors. End Of File in attribute selector",
     lxb_css_selectors_parse},

    {"[* |refs]",
     "",
     "Syntax error. Selectors. Unexpected token:  ",
     lxb_css_selectors_parse},

    {"[*| refs]",
     "",
     "Syntax error. Selectors. Unexpected token:  ",
     lxb_css_selectors_parse},

    {"[*|*]",
     "",
     "Syntax error. Selectors. Unexpected token: *",
     lxb_css_selectors_parse},

    {"[*]",
     "",
     "Syntax error. Selectors. Unexpected token: ]",
     lxb_css_selectors_parse},

    {"[*|]",
     "",
     "Syntax error. Selectors. Unexpected token: ]",
     lxb_css_selectors_parse},

    {"[ns|refs]",
     "[ns|refs]",
     "",
     lxb_css_selectors_parse},

    {"[ns|refs='link' i]",
     "[ns|refs=\"link\"i]",
     "",
     lxb_css_selectors_parse},

    {"|div[|refs]",
     "|div[refs]",
     "",
     lxb_css_selectors_parse},

    {":nth-child(n)",
     ":nth-child(n)",
     "",
     lxb_css_selectors_parse},

    {":nth-child(+n+3)",
     ":nth-child(n+3)",
     "",
     lxb_css_selectors_parse},

    {":nth-last-child( 1n- 3 of .a)",
     ":nth-last-child(n-3 of .a)",
     "",
     lxb_css_selectors_parse},

    {":nth-child(5)",
     ":nth-child(5)",
     "",
     lxb_css_selectors_parse},

    {":nth-child(odd)",
     ":nth-child(2n+1)",
     "",
     lxb_css_selectors_parse},

    {":nth-last-child(even of .a, p)",
     ":nth-last-child(2n of .a, p)",
     "",
     lxb_css_selectors_parse},

    {":nth-of-type(-n+3)",
     ":nth-of-type(-n+3)",
     "",
     lxb_css_selectors_parse},

    {"[refs]",
     "[refs]",
     "",
     lxb_css_selectors_parse},

    {"[refs=link]",
     "[refs=\"link\"]",
     "",
     lxb_css_selectors_parse},

    {"[refs=link i]",
     "[refs=\"link\"i]",
     "",
     lxb_css_selectors_parse},

    {"[refs='a\"b\"c']",
     "[refs=\"a\\000022b\\000022c\"]",
     "",
     lxb_css_selectors_parse},

    {"[refs",
     "[refs]",
     "Syntax error. Selectors. End Of File in attribute selector",
     lxb_css_selectors_parse},

    {"[refs=link",
     "[refs=\"link\"]",
     "Syntax error. Selectors. End Of File in attribute selector",
     lxb_css_selectors_parse},

    {"[refs='a b",
     "[refs=\"a b\"]",
     "Syntax error. Selectors. End Of File in attribute selector",
     lxb_css_selectors_parse},

    {"[refs=link i",
     "[refs=\"link\"i]",
     "Syntax error. Selectors. End Of File in attribute selector",
     lxb_css_selectors_parse},

    {"div[refs",
     "div[refs]",
     "Syntax error. Selectors. End Of File in attribute selector",
     lxb_css_selectors_parse},

    {"[refs=link I]",
     "[refs=\"link\"i]",
     "",
     lxb_css_selectors_parse},

    {"[refs=link S]",
     "[refs=\"link\"s]",
     "",
     lxb_css_selectors_parse},

    {"[refs=link \\69]",
     "[refs=\"link\"i]",
     "",
     lxb_css_selectors_parse},

    {"[refs=link \\049 ]",
     "[refs=\"link\"i]",
     "",
     lxb_css_selectors_parse},

    {"[refs=link \\000073]",
     "[refs=\"link\"s]",
     "",
     lxb_css_selectors_parse},

    {"[refs=link \\53]",
     "[refs=\"link\"s]",
     "",
     lxb_css_selectors_parse},

    {"[refs=link insensitive]",
     "",
     "Syntax error. Selectors. Unexpected token: insensitive",
     lxb_css_selectors_parse},

    {"[refs=link iZZZ]",
     "",
     "Syntax error. Selectors. Unexpected token: iZZZ",
     lxb_css_selectors_parse},

    {"[refs=link sensitive]",
     "",
     "Syntax error. Selectors. Unexpected token: sensitive",
     lxb_css_selectors_parse},

    {"[refs=link Sensitive]",
     "",
     "Syntax error. Selectors. Unexpected token: Sensitive",
     lxb_css_selectors_parse},

    {"[refs=0%]",
     "",
     "Syntax error. Selectors. Unexpected token: 0%",
     lxb_css_selectors_parse},

    {"[",
     "",
     "Syntax error. Selectors. Unexpected token: END-OF-FILE",
     lxb_css_selectors_parse},

    {"[refs=",
     "",
     "Syntax error. Selectors. Unexpected token: END-OF-FILE",
     lxb_css_selectors_parse},

    {"[refs~",
     "",
     "Syntax error. Selectors. Unexpected token: END-OF-FILE",
     lxb_css_selectors_parse},

    {"[refs i]",
     "",
     "Syntax error. Selectors. Unexpected token: i",
     lxb_css_selectors_parse},

    {"['refs']",
     "",
     "Syntax error. Selectors. Unexpected token: \"refs\"",
     lxb_css_selectors_parse},

    {"div #hash [refs=abc]",
     "div #hash [refs=\"abc\"]",
     "",
     lxb_css_selectors_parse},

    {":current(div)",
     ":current(div)",
     "",
     lxb_css_selectors_parse},

    {"p:current( div,#hash,.class )",
     "p:current(div, #hash, .class)",
     "",
     lxb_css_selectors_parse},

    {":not()",
     "",
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {":not(div)",
     ":not(div)",
     "",
     lxb_css_selectors_parse},

    {":NoT(div)",
     ":not(div)",
     "",
     lxb_css_selectors_parse},

    {":not(div, #hash, .class)",
     ":not(div, #hash, .class)",
     "",
     lxb_css_selectors_parse},

    {":not( div,#hash,.class )",
     ":not(div, #hash, .class)",
     "",
     lxb_css_selectors_parse},

    {":not(div, .class 1%)",
     "",
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {":not(.class 1%, div)",
     "",
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {":not(div, .class 1%, #hash)",
     "",
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {":not(div, :not(1%), span)",
     "",
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {":not(div, :not(), span)",
     "",
     "Syntax error. Selectors. Pseudo function can't be empty: not()\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {":not(div, :not(:not(:not(:not(:not(:not(:not(:not([x])))))))), span)",
     ":not(div, :not(:not(:not(:not(:not(:not(:not(:not([x])))))))), span)",
     "",
     lxb_css_selectors_parse},

    {":not(div, :not(.class, :not([x]), #hash), span)",
     ":not(div, :not(.class, :not([x]), #hash), span)",
     "",
     lxb_css_selectors_parse},

    {":not(div, :not(.class, :not([x], #hash), span)",
     ":not(div, :not(.class, :not([x], #hash), span))",
     "Syntax error. Selectors. End Of File in pseudo function",
     lxb_css_selectors_parse},

    {":not(div, :not(div",
     ":not(div, :not(div))",
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. End Of File in pseudo function",
     lxb_css_selectors_parse},

    {":not(div, :not(",
     "",
     "Syntax error. Selectors. Unexpected token: END-OF-FILE\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {":has(div,, .class)",
     ":has(div, .class)",
     "Syntax error. Selectors. Unexpected token: ,",
     lxb_css_selectors_parse},

    {":has(,div,, .class,)",
     ":has(div, .class)",
     "Syntax error. Selectors. Unexpected token: ,\n"
     "Syntax error. Selectors. Unexpected token: ,",
     lxb_css_selectors_parse},

    {":has(div, :not(1%), .class)",
     ":has(div, .class)",
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {":has(div, .class 1%)",
     ":has(div)",
     "Syntax error. Selectors. Unexpected token: 1%",
     lxb_css_selectors_parse},

    {":has(div, .class 1%, #hash)",
     ":has(div, #hash)",
     "Syntax error. Selectors. Unexpected token: 1%",
     lxb_css_selectors_parse},

    {":godofwar(div)",
     "",
     "Syntax error. Selectors. Unexpected token: godofwar(",
     lxb_css_selectors_parse},

    {":has(div, :godofwar(div), .class)",
     ":has(div, .class)",
     "Syntax error. Selectors. Unexpected token: godofwar(",
     lxb_css_selectors_parse},

    {":has(div, :not(1% {la}, (be), [], :fun(x)), .class)",
     ":has(div, .class)",
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {":has(div, :has(1% {la}, (be), [], :fun(x)), .class)",
     ":has(div, .class)",
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. Unexpected token: (\n"
     "Syntax error. Selectors. Unexpected token: ]\n"
     "Syntax error. Selectors. Unexpected token: fun(\n"
     "Syntax error. Selectors. Pseudo function can't be empty: has()",
     lxb_css_selectors_parse},

    {":has(div, :godofwar(",
     ":has(div)",
     "Syntax error. Selectors. Unexpected token: godofwar(\n"
     "Syntax error. Selectors. End Of File in pseudo function",
     lxb_css_selectors_parse},

    {":has(div, :not(div",
     ":has(div, :not(div))",
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. End Of File in pseudo function",
     lxb_css_selectors_parse},

    {":has(div, :not(",
     ":has(div)",
     "Syntax error. Selectors. Unexpected token: END-OF-FILE\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()\n"
     "Syntax error. Selectors. End Of File in pseudo function",
     lxb_css_selectors_parse},

    {":has(div, :not(:not(",
     ":has(div)",
     "Syntax error. Selectors. Unexpected token: END-OF-FILE\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()\n"
     "Syntax error. Selectors. End Of File in pseudo function",
     lxb_css_selectors_parse},

    {":has(:not(:not(",
     "",
     "Syntax error. Selectors. Unexpected token: END-OF-FILE\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: has()",
     lxb_css_selectors_parse},

    {":has(div, :godofwar()))",
     "",
     "Syntax error. Selectors. Unexpected token: godofwar(\n"
     "Syntax error. Selectors. Unexpected token: )",
     lxb_css_selectors_parse},

    {":has(div, :godofwar(:godofwar()))",
     ":has(div)",
     "Syntax error. Selectors. Unexpected token: godofwar(",
     lxb_css_selectors_parse},

    {":has(div, :godofwar(:godofwar())))",
     "",
     "Syntax error. Selectors. Unexpected token: godofwar(\n"
     "Syntax error. Selectors. Unexpected token: )",
     lxb_css_selectors_parse},

    {"div, [refs='link'], #hash",
     "div, [refs=\"link\"], #hash",
     "",
     lxb_css_selectors_parse},

    {"div, .class 1%, #hash",
     "",
     "Syntax error. Selectors. Unexpected token: 1%",
     lxb_css_selectors_parse},

    {"div, .class >, #hash",
     "",
     "Syntax error. Selectors. Unexpected token: ,",
     lxb_css_selectors_parse},

    {"> .class",
     "",
     "Syntax error. Selectors. Unexpected token: >",
     lxb_css_selectors_parse},

    {".class >",
     "",
     "Syntax error. Selectors. Unexpected token: END-OF-FILE",
     lxb_css_selectors_parse},

    {", .class",
     "",
     "Syntax error. Selectors. Unexpected token: ,",
     lxb_css_selectors_parse},

    {".class ,",
     "",
     "Syntax error. Selectors. Unexpected token: END-OF-FILE",
     lxb_css_selectors_parse},

    {"div, > .class, #hash",
     "",
     "Syntax error. Selectors. Unexpected token: >",
     lxb_css_selectors_parse},

    {"div > .class + #hash ~ [refs=a].super || #id",
     "div > .class + #hash ~ [refs=\"a\"].super || #id",
     "",
     lxb_css_selectors_parse},

    {"div:disabled",
     "div:disabled",
     "",
     lxb_css_selectors_parse},

    {":godofwar",
     "",
     "Syntax error. Selectors. Unexpected token: godofwar",
     lxb_css_selectors_parse},

    {":has(:disabled)",
     ":has(:disabled)",
     "",
     lxb_css_selectors_parse},

    {":has(:godofwar)",
     "",
     "Syntax error. Selectors. Unexpected token: godofwar\n"
     "Syntax error. Selectors. Pseudo function can't be empty: has()",
     lxb_css_selectors_parse},

    {"::godofwar",
     "",
     "Syntax error. Selectors. Unexpected token: godofwar",
     lxb_css_selectors_parse},

    {":has(::godofwar)",
     "",
     "Syntax error. Selectors. Unexpected token: godofwar\n"
     "Syntax error. Selectors. Pseudo function can't be empty: has()",
     lxb_css_selectors_parse},

    {":has(div, ::godofwar)",
     ":has(div)",
     "Syntax error. Selectors. Unexpected token: godofwar",
     lxb_css_selectors_parse},

    {":has(div, ::godofwar, .class)",
     ":has(div, .class)",
     "Syntax error. Selectors. Unexpected token: godofwar",
     lxb_css_selectors_parse},

    {"",
     "",
     "Syntax error. Selectors. Unexpected token: END-OF-FILE",
     lxb_css_selectors_parse},

    /* Relative List. */

    {"> div.class",
     "> div.class",
     "",
     lxb_css_selectors_parse_relative_list},

    {"+ div.class",
     "+ div.class",
     "",
     lxb_css_selectors_parse_relative_list},

    {"~ div.class",
     "~ div.class",
     "",
     lxb_css_selectors_parse_relative_list},

    {"|| div.class",
     "|| div.class",
     "",
     lxb_css_selectors_parse_relative_list},

    {"> div > .class + #hash ~ [refs=a].super || #id",
     "> div > .class + #hash ~ [refs=\"a\"].super || #id",
     "",
     lxb_css_selectors_parse_relative_list},

    /* An+B */

    {":nth-child(2n+2)",
     ":nth-child(2n+2)",
     "",
     lxb_css_selectors_parse},

    {":nth-child(2n+)",
     "",
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":has(:nth-child(2n+))",
     "",
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()\n"
     "Syntax error. Selectors. Pseudo function can't be empty: has()",
     lxb_css_selectors_parse},

    {":nth-child(2n+",
     "",
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":has(div, :nth-child(2n+))",
     ":has(div)",
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":has(div, :nth-child(2n+",
     ":has(div)",
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()\n"
     "Syntax error. Selectors. End Of File in pseudo function",
     lxb_css_selectors_parse},

    {":nth-child(2n+2 of div)",
     ":nth-child(2n+2 of div)",
     "",
     lxb_css_selectors_parse},

    {":nth-child(2n+2 of div > .class + #hash ~ [refs=a].super || #id)",
     ":nth-child(2n+2 of div > .class + #hash ~ [refs=\"a\"].super || #id)",
     "",
     lxb_css_selectors_parse},

    {":nth-child(2n+2 of )",
     "",
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":nth-child(2n+2 of 1%)",
     "",
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":nth-child(2n+2 of :has(div, 1%))",
     ":nth-child(2n+2 of :has(div))",
     "Syntax error. Selectors. Unexpected token: 1%",
     lxb_css_selectors_parse},

    {":nth-child(2n+2 of :nth-child(2n+1))",
     ":nth-child(2n+2 of :nth-child(2n+1))",
     "",
     lxb_css_selectors_parse},

    {":nth-child(2n+2 of :nth-child(2n+1",
     ":nth-child(2n+2 of :nth-child(2n+1))",
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. End Of File in pseudo function",
     lxb_css_selectors_parse},

    {":nth-child(2n+2 of :nth-child(1%",
     "",
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":nth-child(2n+2 of :has(, :nth-child(1%)))",
     "",
     "Syntax error. Selectors. Unexpected token: ,\n"
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()\n"
     "Syntax error. Selectors. Pseudo function can't be empty: has()\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":nth-child(2n+2 of :has(, :nth-child(1%),))",
     "",
     "Syntax error. Selectors. Unexpected token: ,\n"
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()\n"
     "Syntax error. Selectors. Pseudo function can't be empty: has()\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":nth-child(1%)",
     "",
     "Syntax error. Selectors. Unexpected token: 1%\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":nth-child(n-36893488147419103240)",
     "",
     "Syntax error. Selectors. Unexpected token: n-36893488147419103240\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":nth-child(2n x)",
     "",
     "Syntax error. Selectors. Unexpected token: x\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":nth-last-child(2n+1 2)",
     "",
     "Syntax error. Selectors. Unexpected token: 2\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-last-child()",
     lxb_css_selectors_parse},

    {":nth-child(2n xof a)",
     "",
     "Syntax error. Selectors. Unexpected token: xof\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":nth-of-type(2n x)",
     "",
     "Syntax error. Selectors. Unexpected token: x\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-of-type()",
     lxb_css_selectors_parse},

    {":nth-last-of-type(odd odd)",
     "",
     "Syntax error. Selectors. Unexpected token: odd\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-last-of-type()",
     lxb_css_selectors_parse},

    {":is(:nth-child(2n x), a)",
     ":is(a)",
     "Syntax error. Selectors. Unexpected token: x\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":nth-child( 2n+1 ):nth-of-type( even )",
     ":nth-child(2n+1):nth-of-type(2n)",
     "",
     lxb_css_selectors_parse},

    /* Block. */

    {":has(:not(div, {}, .class), #hash)",
     ":has(#hash)",
     "Syntax error. Selectors. Unexpected token: {\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {":has(:not(div, {, .class), #hash)",
     "",
     "Syntax error. Selectors. Unexpected token: {\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: has()",
     lxb_css_selectors_parse},

    {":has(:not(div, {([([{}])])}, .class), #hash)",
     ":has(#hash)",
     "Syntax error. Selectors. Unexpected token: {\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {":has(:not(div, {([([{, .class}])])}), #hash)",
     ":has(#hash)",
     "Syntax error. Selectors. Unexpected token: {\n"
     "Syntax error. Selectors. Pseudo function can't be empty: not()",
     lxb_css_selectors_parse},

    {"div > :nth-child(2n+1):not(:has(a)),p:has(a):not([href]) span, div",
     "div > :nth-child(2n+1):not(:has(a)), p:has(a):not([href]) span, div",
     "",
     lxb_css_selectors_parse},

    {"div > :nth-child(2n+1) :not(:has(a)),p:has(a) :not([href]) span, div",
     "div > :nth-child(2n+1) :not(:has(a)), p:has(a) :not([href]) span, div",
     "",
     lxb_css_selectors_parse},

    {"div > :nth-child(2n+1) span, div",
     "div > :nth-child(2n+1) span, div",
     "",
     lxb_css_selectors_parse_complex_list},

    {"div > :nth-child(2n+1)",
     "",
     "Syntax error. Selectors. Unexpected token: >",
     lxb_css_selectors_parse_compound_list},

    {":nth-child(2n+1), div",
     ":nth-child(2n+1), div",
     "",
     lxb_css_selectors_parse_compound_list},

    {":nth-child(2n+1), div",
     ":nth-child(2n+1), div",
     "",
     lxb_css_selectors_parse_simple_list},

    {"::nth-child(2n+1)",
     "",
     "Syntax error. Selectors. Unexpected token: :",
     lxb_css_selectors_parse_simple_list},

    {"+ :nth-child(2n+1) div, > span",
     "+ :nth-child(2n+1) div, > span",
     "",
     lxb_css_selectors_parse_relative_list},

    {"div > :nth-child(2n+1) span",
     "div > :nth-child(2n+1) span",
     "",
     lxb_css_selectors_parse_complex},

    {"div > :nth-child(2n+1) span, div",
     "",
     "Syntax error. Selectors. Unexpected token: ,",
     lxb_css_selectors_parse_complex},

    {"div:nth-child(2n+1)",
     "div:nth-child(2n+1)",
     "",
     lxb_css_selectors_parse_compound},

    {"div:nth-child(2n+1), ",
     "",
     "Syntax error. Selectors. Unexpected token: ,",
     lxb_css_selectors_parse_compound},

    {"div :nth-child(2n+1)",
     "",
     "Syntax error. Selectors. Unexpected token: :",
     lxb_css_selectors_parse_compound},

    {"div > :nth-child(2n+1)",
     "",
     "Syntax error. Selectors. Unexpected token: >",
     lxb_css_selectors_parse_compound},

    {":nth-child(2n+1)",
     ":nth-child(2n+1)",
     "",
     lxb_css_selectors_parse_simple},

    {"div:nth-child(2n+1)",
     "",
     "Syntax error. Selectors. Unexpected token: :",
     lxb_css_selectors_parse_simple},

    {":nth-child(2n+1), span",
     "",
     "Syntax error. Selectors. Unexpected token: ,",
     lxb_css_selectors_parse_simple},

    {":nth-child(2n+1) > span",
     "",
     "Syntax error. Selectors. Unexpected token: >",
     lxb_css_selectors_parse_simple},

    {"+ :nth-child(2n+1)",
     "+ :nth-child(2n+1)",
     "",
     lxb_css_selectors_parse_relative},

    {"+ :nth-child(2n+1) > span",
     "",
     "Syntax error. Selectors. Unexpected token: >",
     lxb_css_selectors_parse_relative},

    {"+ :nth-child(2n+1), span",
     "",
     "Syntax error. Selectors. Unexpected token: ,",
     lxb_css_selectors_parse_relative},

    {"[lang |= en]",
     "[lang|=\"en\"]",
     "",
     lxb_css_selectors_parse},

    {"[lang|=en]",
     "[lang|=\"en\"]",
     "",
     lxb_css_selectors_parse},

    {"[lang|= en]",
     "[lang|=\"en\"]",
     "",
     lxb_css_selectors_parse},

    {"[lang |=en]",
     "[lang|=\"en\"]",
     "",
     lxb_css_selectors_parse},

    {"[lang| =en]",
     "",
     "Syntax error. Selectors. Unexpected token:  ",
     lxb_css_selectors_parse},

    {"[lang | = en]",
     "",
     "Syntax error. Selectors. Unexpected token:  ",
     lxb_css_selectors_parse},

    {"[lang |= en]",
     "[lang|=\"en\"]",
     "",
     lxb_css_selectors_parse_simple_list},

    {"[lang|=en]",
     "[lang|=\"en\"]",
     "",
     lxb_css_selectors_parse_simple_list},

    {"[lang|= en]",
     "[lang|=\"en\"]",
     "",
     lxb_css_selectors_parse_simple_list},

    {"[lang |=en]",
     "[lang|=\"en\"]",
     "",
     lxb_css_selectors_parse_simple_list},

    {"[lang| =en]",
     "",
     "Syntax error. Selectors. Unexpected token:  ",
     lxb_css_selectors_parse_simple_list},

    {"[lang | = en]",
     "",
     "Syntax error. Selectors. Unexpected token:  ",
     lxb_css_selectors_parse_simple_list},

    {":has([lang | = en])",
     "",
     "Syntax error. Selectors. Unexpected token:  \n"
     "Syntax error. Selectors. Pseudo function can't be empty: has()",
     lxb_css_selectors_parse_compound},

    {":has([lang| =en])",
     "",
     "Syntax error. Selectors. Unexpected token:  \n"
     "Syntax error. Selectors. Pseudo function can't be empty: has()",
     lxb_css_selectors_parse_compound},

    {":has([lang|=en])",
     ":has([lang|=\"en\"])",
     "",
     lxb_css_selectors_parse_compound},

    {":has([lang| =en], #id)",
     ":has(#id)",
     "Syntax error. Selectors. Unexpected token:  ",
     lxb_css_selectors_parse_compound},

    /* lexbor-contains */

    {":lexbor-contains(\"abc\")",
     ":lexbor-contains(\"abc\")",
     "",
     lxb_css_selectors_parse_simple_list},

    {":lexbor-contains(\"abc\"i)",
     ":lexbor-contains(\"abc\" i)",
     "",
     lxb_css_selectors_parse_simple_list},

    {":lexbor-contains(\"abc\" i)",
     ":lexbor-contains(\"abc\" i)",
     "",
     lxb_css_selectors_parse_simple_list},

    {":lexbor-contains(abc i)",
     ":lexbor-contains(\"abc\" i)",
     "",
    lxb_css_selectors_parse_simple_list},

    {":lexbor-contains(abc)",
     ":lexbor-contains(\"abc\")",
     "",
     lxb_css_selectors_parse_simple_list},

    {":lexbor-contains(abc s)",
     "",
     "Syntax error. Selectors. Unexpected token: s\n"
     "Syntax error. Selectors. Pseudo function can't be empty: lexbor-contains()",
     lxb_css_selectors_parse_simple_list},

    {":lexbor-contains(12345)",
     "",
     "Syntax error. Selectors. Unexpected token: 12345\n"
     "Syntax error. Selectors. Pseudo function can't be empty: lexbor-contains()",
     lxb_css_selectors_parse_simple_list},

    {":lexbor-contains(\""
     "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB" /* 64 */
     "\")",
     ":lexbor-contains(\""
     "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB"
     "\")",
     "",
     lxb_css_selectors_parse_simple_list},

    {":lexbor-contains(\""
     "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB" /* 64 */
     "\" i)",
     ":lexbor-contains(\""
     "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB"
     "\" i)",
     "",
     lxb_css_selectors_parse_simple_list},

    {":lexbor-contains(\""
     "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
     "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
     "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
     "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA" /* 200 */
     "\")",
     ":lexbor-contains(\""
     "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
     "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
     "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
     "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
     "\")",
     "",
     lxb_css_selectors_parse_simple_list},

    {":lexbor-contains(13608548869340022413\"C\" i)i)",
     "",
     "Syntax error. Selectors. Unexpected token: 13608548869340023000\n"
     "Syntax error. Selectors. Pseudo function can't be empty: lexbor-contains()",
     lxb_css_selectors_parse},

    {":lexbor-contains(1))",
     "",
     "Syntax error. Selectors. Unexpected token: 1\n"
     "Syntax error. Selectors. Pseudo function can't be empty: lexbor-contains()",
     lxb_css_selectors_parse},

    {":lexbor-contains(abc s))",
     "",
     "Syntax error. Selectors. Unexpected token: s\n"
     "Syntax error. Selectors. Pseudo function can't be empty: lexbor-contains()",
     lxb_css_selectors_parse},

    {":is():lexbor-contains(",
     "",
     "Syntax error. Selectors. Pseudo function can't be empty: is()\n"
     "Syntax error. Selectors. Unexpected token: END\n"
     "Syntax error. Selectors. End Of File in pseudo function\n"
     "Syntax error. Selectors. Pseudo function can't be empty: lexbor-contains()",
     lxb_css_selectors_parse},

    {":lexbor-contains(1):is(a)",
     "",
     "Syntax error. Selectors. Unexpected token: 1\n"
     "Syntax error. Selectors. Pseudo function can't be empty: lexbor-contains()",
     lxb_css_selectors_parse},

    {":nth-child(x):is(a)",
     "",
     "Syntax error. Selectors. Unexpected token: x\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()",
     lxb_css_selectors_parse},

    {":is(:nth-child(x))",
     "",
     "Syntax error. Selectors. Unexpected token: x\n"
     "Syntax error. Selectors. Pseudo function can't be empty: nth-child()\n"
     "Syntax error. Selectors. Pseudo function can't be empty: is()",
     lxb_css_selectors_parse},

    {":lexbor-contains(abc s):where(a)",
     "",
     "Syntax error. Selectors. Unexpected token: s\n"
     "Syntax error. Selectors. Pseudo function can't be empty: lexbor-contains()",
     lxb_css_selectors_parse},

    {":is(:lexbor-contains(1), a)",
     ":is(a)",
     "Syntax error. Selectors. Unexpected token: 1\n"
     "Syntax error. Selectors. Pseudo function can't be empty: lexbor-contains()",
     lxb_css_selectors_parse},

    {":where(:lexbor-contains(abc s), a)",
     ":where(a)",
     "Syntax error. Selectors. Unexpected token: s\n"
     "Syntax error. Selectors. Pseudo function can't be empty: lexbor-contains()",
     lxb_css_selectors_parse},

    {":is(a, :lexbor-contains(\"abc\" i x))",
     ":is(a)",
     "Syntax error. Selectors. Unexpected token: x\n"
     "Syntax error. Selectors. Pseudo function can't be empty: lexbor-contains()",
     lxb_css_selectors_parse},
};


TEST_BEGIN(lexbor_selectors_list)
{
    char *test, *have, *need,*erro, *log;
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;

    size_t entries_length = sizeof(selectors_list) / sizeof(lxb_test_entry_t);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    TEST_PRINT("\n");

    for (unsigned i = 0; i < entries_length; i++) {
        test = selectors_list[i].test;
        need = selectors_list[i].result;
        erro = selectors_list[i].errors;

        TEST_PRINTLN("%u. %s", i, test);
        TEST_PRINTLN("Need Result: %s", need);
        TEST_PRINTLN("Need Log: %s", erro);

        list = selectors_list[i].handler(parser, (lxb_char_t *)
                                         test, strlen(test));

        if (*need == '\0') {
            test_eq(list, NULL);
            test_eq(parser->status, LXB_STATUS_ERROR_UNEXPECTED_DATA);
        }
        else {
            test_ne(list, NULL);
            test_eq(parser->status, LXB_STATUS_OK);
        }

        have = (char *) lxb_css_selector_serialize_list_chain_char(list, NULL);
        test_eq_str(have, need);

        if (have != NULL) {
            lexbor_free(have);
        }

        log = (char *) lxb_css_log_serialize_char(parser->log, NULL, NULL, 0);
        test_eq_str(log, erro);

        if (log != NULL) {
            lexbor_free(log);
        }

        lxb_css_parser_erase(parser);

        TEST_PRINT("ok\n");
    }

    (void) lxb_css_memory_destroy(memory, true);
    (void) lxb_css_parser_destroy(parser, true);
}
TEST_END

TEST_BEGIN(lexbor_selectors_destroy_memory)
{
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;

    static const lxb_test_destroy_entry_t entries[] = {
        {".class"},
        {":hover"},
        {":not(.class)"},
        {":where(.class)"},
        {":current(.class, div)"},
        {":nth-child(2n+1 of .class)"},
        {":lexbor-contains(A)"},
        {":lexbor-contains(\"A\" i)"},
        {"[*|refs=\"link\"]"}
    };

    size_t entries_length = sizeof(entries) / sizeof(lxb_test_destroy_entry_t);

    memory = lxb_css_memory_create();
    test_ne(memory, NULL);

    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    test_ne(parser, NULL);

    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    for (unsigned i = 0; i < entries_length; i++) {
        for (unsigned j = 0; j < 3; j++) {
            list = lxb_css_selectors_parse(parser,
                                           (const lxb_char_t *) entries[i].selector,
                                           strlen(entries[i].selector));
            test_ne(list, NULL);
            test_eq(parser->status, LXB_STATUS_OK);

            lxb_css_selector_list_destroy(list);
            test_eq(lexbor_mraw_reference_count(memory->mraw), 0);

            lxb_css_parser_erase(parser);
        }
    }

    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_css_memory_destroy(memory, true);
}
TEST_END

TEST_BEGIN(lexbor_selectors_failed_memory)
{
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;

    static const lxb_test_destroy_entry_t entries[] = {
        {":lexbor-contains(1)"},
        {":lexbor-contains(abc s)"},
        {":lexbor-contains(1))"},
        {":lexbor-contains(1):is(a)"},
        {"a, :lexbor-contains(\"abc\" i x)"},
        {":nth-child(x):is(a)"},
        {":is(:nth-child(x))"},
        {"[* |refs]"},
        {"[*|*]"}
    };

    size_t entries_length = sizeof(entries) / sizeof(lxb_test_destroy_entry_t);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    for (unsigned i = 0; i < entries_length; i++) {
        for (unsigned j = 0; j < 3; j++) {
            list = lxb_css_selectors_parse(parser,
                                           (const lxb_char_t *) entries[i].selector,
                                           strlen(entries[i].selector));
            test_eq(list, NULL);
            test_eq(parser->status, LXB_STATUS_ERROR_UNEXPECTED_DATA);
            test_eq(lexbor_mraw_reference_count(memory->mraw), 0);

            lxb_css_parser_erase(parser);
        }
    }

    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_css_memory_destroy(memory, true);
}
TEST_END

TEST_BEGIN(lexbor_selectors_own_memory)
{
    lxb_char_t *have;
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_selector_list_t *first, *second;

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    first = lxb_css_selectors_parse(parser, (const lxb_char_t *) "a > b", 5);
    test_ne(first, NULL);

    second = lxb_css_selectors_parse(parser, (const lxb_char_t *) ".c", 2);
    test_ne(second, NULL);
    test_ne(first->memory, second->memory);

    lxb_css_selector_list_destroy_memory(first);

    have = lxb_css_selector_serialize_list_chain_char(second, NULL);
    test_eq_str(have, ".c");
    lexbor_free(have);

    lxb_css_selector_list_destroy_memory(second);

    first = lxb_css_selectors_parse(parser, (const lxb_char_t *) "#d", 2);
    test_ne(first, NULL);

    lxb_css_selector_list_destroy_memory(first);

    second = lxb_css_selectors_parse(parser, (const lxb_char_t *) "e f", 3);
    test_ne(second, NULL);

    have = lxb_css_selector_serialize_list_chain_char(second, NULL);
    test_eq_str(have, "e f");
    lexbor_free(have);

    lxb_css_selector_list_destroy_memory(second);

    (void) lxb_css_parser_destroy(parser, true);
}
TEST_END

static lxb_char_t *
lexbor_selectors_nested_make(const char *prefix, const char **opens,
                             size_t count, size_t depth, const char *tail,
                             size_t *out_length)
{
    size_t i, len, plen, tlen;
    lxb_char_t *data, *p;

    plen = strlen(prefix);
    tlen = strlen(tail);
    len = plen + depth + 1 + tlen;

    for (i = 0; i < depth; i++) {
        len += strlen(opens[i % count]);
    }

    data = lexbor_malloc(len + 1);
    if (data == NULL) {
        return NULL;
    }

    memcpy(data, prefix, plen);
    p = data + plen;

    for (i = 0; i < depth; i++) {
        memcpy(p, opens[i % count], strlen(opens[i % count]));
        p += strlen(opens[i % count]);
    }

    *p++ = 'a';

    memset(p, ')', depth);
    p += depth;

    memcpy(p, tail, tlen);
    p[tlen] = '\0';

    if (out_length != NULL) {
        *out_length = len;
    }

    return data;
}

TEST_BEGIN(lexbor_selectors_nested)
{
    size_t i, count, length;
    lxb_char_t *data, *need, *have;
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_list_t *list;

    static const char *opens[] = {
        ":is(", ":not(", ":where(", ":current(", ":nth-child(1 of "
    };

    static const size_t depth = 200000;
    static const size_t opens_length = sizeof(opens) / sizeof(const char *);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    for (i = 0; i <= opens_length; i++) {
        count = (i < opens_length) ? 1 : opens_length;

        data = lexbor_selectors_nested_make("", &opens[i % opens_length],
                                            count, depth, "", &length);
        test_ne(data, NULL);

        need = lexbor_selectors_nested_make("", &opens[i % opens_length],
                                            count, depth, "", NULL);
        test_ne(need, NULL);

        list = lxb_css_selectors_parse(parser, data, length);
        test_ne(list, NULL);
        test_eq(parser->status, LXB_STATUS_OK);

        have = lxb_css_selector_serialize_list_chain_char(list, NULL);
        test_eq_str(have, need);
        lexbor_free(have);

        lxb_css_selector_list_destroy(list);
        test_eq_size(lexbor_dobject_allocated(memory->objs), 0);
        test_eq_size(lexbor_mraw_reference_count(memory->mraw), 0);

        lxb_css_parser_erase(parser);
        lexbor_free(data);

        data = lexbor_selectors_nested_make("", &opens[i % opens_length],
                                            count, depth, " !", &length);
        test_ne(data, NULL);

        list = lxb_css_selectors_parse(parser, data, length);
        test_eq(list, NULL);
        test_eq(parser->status, LXB_STATUS_ERROR_UNEXPECTED_DATA);
        test_eq_size(lexbor_dobject_allocated(memory->objs), 0);
        test_eq_size(lexbor_mraw_reference_count(memory->mraw), 0);

        lxb_css_parser_erase(parser);
        lexbor_free(data);
        lexbor_free(need);
    }

    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_css_memory_destroy(memory, true);
}
TEST_END

TEST_BEGIN(lexbor_selectors_nested_entries)
{
    size_t i, length, have_length;
    lxb_char_t *data, *need, *full, *have;
    lxb_status_t status;
    lxb_css_parser_t *parser;
    lxb_css_memory_t *memory;
    lxb_css_selector_t *selector;
    lxb_css_selector_list_t *list;

    static const char *opens[] = {
        ":nth-child(1 of ", ":is(", ":not(:where(a), "
    };

    static const size_t depth = 200000;
    static const size_t opens_length = sizeof(opens) / sizeof(const char *);

    memory = lxb_css_memory_create();
    status = lxb_css_memory_init(memory, 128);
    test_eq(status, LXB_STATUS_OK);

    parser = lxb_css_parser_create();
    status = lxb_css_parser_init(parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    lxb_css_parser_memory_set(parser, memory);

    data = lexbor_selectors_nested_make("b > c, ", opens, opens_length,
                                        depth, "", &length);
    test_ne(data, NULL);

    need = lexbor_selectors_nested_make("", opens, opens_length,
                                        depth, "", NULL);
    test_ne(need, NULL);

    full = lexbor_selectors_nested_make("b > c, ", opens, opens_length,
                                        depth, "", NULL);
    test_ne(full, NULL);

    for (i = 0; i < 4; i++) {
        list = lxb_css_selectors_parse(parser, data, length);
        test_ne(list, NULL);
        test_ne(list->next, NULL);
        test_eq(parser->status, LXB_STATUS_OK);

        selector = list->next->first;
        test_ne(selector, NULL);
        test_eq(selector->next, NULL);

        switch (i) {
            case 0:
                have = lxb_css_selector_serialize_chain_char(selector, NULL);
                test_eq_str(have, need);
                lexbor_free(have);

                lxb_css_selector_list_destroy_chain(list);
                break;

            case 1:
                have_length = 0;

                status = lxb_css_selector_serialize(selector,
                                                    lexbor_serialize_length_cb,
                                                    &have_length);
                test_eq(status, LXB_STATUS_OK);
                test_eq_size(have_length, strlen((const char *) need));

                lxb_css_selector_destroy(selector);

                list->next->first = NULL;
                list->next->last = NULL;

                lxb_css_selector_list_destroy_chain(list);
                break;

            case 2:
                have_length = 0;

                status = lxb_css_selector_serialize_anb_of(selector->u.pseudo.data,
                                                           lexbor_serialize_length_cb,
                                                           &have_length);
                test_eq(status, LXB_STATUS_OK);
                test_eq_size(have_length, strlen((const char *) need)
                                          - strlen(":nth-child(") - 1);

                lxb_css_selector_destroy_chain(list->first);

                list->first = NULL;
                list->last = NULL;

                lxb_css_selector_list_destroy(list->next);
                lxb_css_selector_list_destroy(list);
                break;

            default:
                have = lxb_css_selector_serialize_list_chain_char(list, NULL);
                test_eq_str(have, full);
                lexbor_free(have);

                lxb_css_selector_list_destroy_chain(list);
                break;
        }

        test_eq_size(lexbor_dobject_allocated(memory->objs), 0);
        test_eq_size(lexbor_mraw_reference_count(memory->mraw), 0);

        lxb_css_parser_erase(parser);
    }

    lexbor_free(data);
    lexbor_free(need);
    lexbor_free(full);

    (void) lxb_css_parser_destroy(parser, true);
    (void) lxb_css_memory_destroy(memory, true);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(lexbor_selectors_list);
    TEST_ADD(lexbor_selectors_destroy_memory);
    TEST_ADD(lexbor_selectors_failed_memory);
    TEST_ADD(lexbor_selectors_own_memory);
    TEST_ADD(lexbor_selectors_nested);
    TEST_ADD(lexbor_selectors_nested_entries);

    TEST_RUN("lexbor/css/selectors/selectors");
    TEST_RELEASE();
}
