/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/html/html.h>
#include <lexbor/html/interfaces/option_element.h>


typedef struct {
    size_t length;
    char   data[64];
}
select_state_t;


static lexbor_action_t
select_state_cb(lxb_dom_node_t *node, void *ctx)
{
    select_state_t *state = ctx;
    lxb_html_option_element_t *option;

    if (node->local_name != LXB_TAG_OPTION || node->ns != LXB_NS_HTML) {
        return LEXBOR_ACTION_OK;
    }

    if (state->length >= sizeof(state->data) - 1) {
        return LEXBOR_ACTION_STOP;
    }

    option = lxb_html_interface_option(node);

    state->data[state->length++]
        = lxb_html_option_element_selectedness(option) ? '1' : '0';

    return LEXBOR_ACTION_OK;
}

static void
select_state(lxb_dom_node_t *root, select_state_t *state)
{
    memset(state, 0x00, sizeof(select_state_t));

    lxb_dom_node_simple_walk(root, select_state_cb, state);
}

TEST_BEGIN_ARGS(select_parse, const char *html, const char *need)
{
    lxb_status_t status;
    select_state_t state;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, (const lxb_char_t *) html,
                                     strlen(html));
    test_eq(status, LXB_STATUS_OK);

    select_state(lxb_dom_interface_node(document), &state);
    test_eq_str(state.data, need);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(select_list_of_options)
{
    TEST_CALL_ARGS(select_parse, "<select><option>a<option>b</select>", "10");

    TEST_CALL_ARGS(select_parse,
                   "<select><optgroup><option>a<option>b</optgroup>"
                   "<option>c</select>", "100");

    TEST_CALL_ARGS(select_parse,
                   "<select><optgroup><option selected>a<option selected>b"
                   "</optgroup></select>", "01");

    TEST_CALL_ARGS(select_parse,
                   "<select><div><option>a<option selected>b</div>"
                   "<option>c</select>", "010");

    TEST_CALL_ARGS(select_parse,
                   "<select><optgroup disabled><option>a</optgroup>"
                   "<optgroup><option>b</optgroup></select>", "01");

    TEST_CALL_ARGS(select_parse,
                   "<select><optgroup><div><optgroup><option>a</optgroup>"
                   "</div></optgroup><option>b</select>", "01");

    TEST_CALL_ARGS(select_parse,
                   "<select><svg><foreignObject><option>a<option selected>b"
                   "</foreignObject></svg></select>", "01");

    TEST_CALL_ARGS(select_parse,
                   "<select><option>a</option><marquee><select>"
                   "<option selected>b</option></select></marquee>"
                   "<option selected>c</option></select>", "011");

    TEST_CALL_ARGS(select_parse,
                   "<select><datalist><option>a</option></datalist>"
                   "<option>b</select>", "01");

    TEST_CALL_ARGS(select_parse,
                   "<select><selectedcontent><option selected>a</option>"
                   "</selectedcontent></select>", "1");
}
TEST_END

int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(select_list_of_options);

    TEST_RUN("lexbor/html/select");
    TEST_RELEASE();
}
