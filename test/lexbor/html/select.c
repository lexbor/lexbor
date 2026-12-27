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

typedef void
(*select_change_f)(lxb_dom_node_t *select);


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

static size_t
select_count(lxb_dom_node_t *select)
{
    size_t count = 0;
    lxb_dom_node_t *node = select->first_child;

    while (node != NULL) {
        count += lxb_html_option_element_selectedness(lxb_html_interface_option(node));
        node = node->next;
    }

    return count;
}

static void
attr_set(lxb_dom_node_t *node, const char *name)
{
    (void) lxb_dom_element_set_attribute(lxb_dom_interface_element(node),
                                         (const lxb_char_t *) name,
                                         strlen(name),
                                         (const lxb_char_t *) "", 0);
}

static void
attr_remove(lxb_dom_node_t *node, const char *name)
{
    (void) lxb_dom_element_remove_attribute(lxb_dom_interface_element(node),
                                            (const lxb_char_t *) name,
                                            strlen(name));
}

static void
first_remove(lxb_dom_node_t *select)
{
    lxb_dom_node_remove(select->first_child);
}

static void
first_destroy(lxb_dom_node_t *select)
{
    lxb_dom_node_destroy_deep(select->first_child);
}

static void
selected_group_remove(lxb_dom_node_t *select)
{
    attr_set(select->first_child->first_child, "selected");
    attr_set(select->first_child->last_child, "selected");
    lxb_dom_node_remove(select->first_child);
}

static void
first_move(lxb_dom_node_t *select)
{
    lxb_dom_node_t *option = select->first_child;

    lxb_dom_node_remove(option);
    lxb_dom_node_insert_child(select, option);
}

static void
last_remove(lxb_dom_node_t *select)
{
    lxb_dom_node_remove(select->last_child);
}

static void
all_remove(lxb_dom_node_t *select)
{
    while (select->first_child != NULL) {
        lxb_dom_node_remove(select->first_child);
    }
}

static void
first_selected_remove(lxb_dom_node_t *select)
{
    attr_remove(select->first_child, "selected");
}

static void
first_disabled_remove(lxb_dom_node_t *select)
{
    attr_remove(select->first_child, "disabled");
}

static void
first_selected_set(lxb_dom_node_t *select)
{
    attr_set(select->first_child, "selected");
}

static void
first_disabled_set(lxb_dom_node_t *select)
{
    attr_set(select->first_child, "disabled");
}

static void
last_selected_set(lxb_dom_node_t *select)
{
    attr_set(select->last_child, "selected");
}

static void
last_selected_remove(lxb_dom_node_t *select)
{
    attr_remove(select->last_child, "selected");
}

static void
size_one_set(lxb_dom_node_t *select)
{
    (void) lxb_dom_element_set_attribute(lxb_dom_interface_element(select),
                                         (const lxb_char_t *) "size", 4,
                                         (const lxb_char_t *) "1", 1);
}

static void
size_remove(lxb_dom_node_t *select)
{
    attr_remove(select, "size");
}

static void
multiple_set(lxb_dom_node_t *select)
{
    attr_set(select, "multiple");
}

static void
multiple_remove(lxb_dom_node_t *select)
{
    attr_remove(select, "multiple");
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

TEST_BEGIN_ARGS(select_change, const char *html, select_change_f change,
                const char *need)
{
    lxb_status_t status;
    select_state_t state;
    lxb_dom_node_t *select;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, (const lxb_char_t *) html,
                                     strlen(html));
    test_eq(status, LXB_STATUS_OK);

    select = lxb_dom_interface_node(document->body)->first_child;
    test_ne(select, NULL);
    test_eq(select->local_name, LXB_TAG_SELECT);

    change(select);

    select_state(select, &state);
    test_eq_str(state.data, need);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(select_remove_selected)
{
    TEST_CALL_ARGS(select_change, "<select><option selected>a<option>b"
                   "<option>c</select>", first_remove, "10");

    TEST_CALL_ARGS(select_change, "<select><option>a<option>b</select>",
                   first_destroy, "1");

    TEST_CALL_ARGS(select_change, "<select><option>a<option>b"
                   "<option selected>c</select>", last_remove, "10");

    TEST_CALL_ARGS(select_change, "<select><option>a<option>b"
                   "<option selected>c</select>", first_remove, "01");

    TEST_CALL_ARGS(select_change, "<select><option selected>a"
                   "<option disabled>b<option>c</select>", first_remove, "01");

    TEST_CALL_ARGS(select_change, "<select><option selected>a"
                   "<optgroup disabled><option>b</optgroup><option>c</select>",
                   first_remove, "01");

    TEST_CALL_ARGS(select_change, "<select><option selected>a"
                   "<option disabled>b</select>", first_remove, "0");

    TEST_CALL_ARGS(select_change, "<select size=2><option selected>a"
                   "<option>b</select>", first_remove, "0");

    TEST_CALL_ARGS(select_change, "<select multiple><option selected>a"
                   "<option>b</select>", first_remove, "0");

    TEST_CALL_ARGS(select_change, "<select><option selected>a<option>b"
                   "<option>c</select>", first_move, "001");

    TEST_CALL_ARGS(select_change, "<select><option>a<option>b</select>",
                   all_remove, "");
}
TEST_END

TEST_BEGIN(select_remove_group)
{
    TEST_CALL_ARGS(select_change, "<select><optgroup><option>a<option selected>"
                   "b</optgroup><option>c<option>d</select>", first_remove,
                   "10");

    TEST_CALL_ARGS(select_change, "<select><div><optgroup><option selected>a"
                   "</optgroup></div><option>b</select>", first_destroy, "1");

    TEST_CALL_ARGS(select_change, "<select><optgroup><option>a</optgroup>"
                   "<option>b<option selected>c</select>", first_remove, "01");

    TEST_CALL_ARGS(select_change, "<select><datalist><option selected>a"
                   "</datalist><option>b<option selected>c</select>",
                   first_remove, "01");

    TEST_CALL_ARGS(select_change, "<select><div><option>a<option>b</div>"
                   "<option>c<option selected>d</select>", selected_group_remove,
                   "01");
}
TEST_END

TEST_BEGIN(select_option_attributes)
{
    TEST_CALL_ARGS(select_change, "<select><option>a<option selected>b"
                   "</select>", last_selected_remove, "10");

    TEST_CALL_ARGS(select_change, "<select><option selected>a<option>b"
                   "</select>", first_selected_remove, "10");

    TEST_CALL_ARGS(select_change, "<select><option selected>a"
                   "<option selected>b</select>", first_selected_remove, "01");

    TEST_CALL_ARGS(select_change, "<select><option disabled>a<option>b"
                   "<option selected>c</select>", last_selected_remove, "010");

    TEST_CALL_ARGS(select_change, "<select><option selected>a<option>b"
                   "</select>", last_selected_set, "01");

    TEST_CALL_ARGS(select_change, "<select><option>a<option selected>b"
                   "</select>", first_selected_set, "01");

    TEST_CALL_ARGS(select_change, "<select><option selected>a"
                   "<option selected>b</select>", first_selected_set, "01");

    TEST_CALL_ARGS(select_change, "<select size=2><option selected>a<option>b"
                   "</select>", first_selected_remove, "00");

    TEST_CALL_ARGS(select_change, "<select multiple><option selected>a"
                   "<option>b</select>", last_selected_set, "11");

    TEST_CALL_ARGS(select_change, "<select><option disabled>a"
                   "<option disabled>b</select>", first_disabled_remove, "10");

    TEST_CALL_ARGS(select_change, "<select><option disabled>a<option>b"
                   "</select>", first_disabled_remove, "01");

    TEST_CALL_ARGS(select_change, "<select><option>a<option>b</select>",
                   first_disabled_set, "10");

    TEST_CALL_ARGS(select_change, "<select><optgroup disabled><option>a"
                   "<option>b</optgroup></select>", first_disabled_remove,
                   "10");

    TEST_CALL_ARGS(select_change, "<select><optgroup><option>a</optgroup>"
                   "<option>b</select>", first_disabled_set, "10");
}
TEST_END

TEST_BEGIN(select_attributes)
{
    TEST_CALL_ARGS(select_change, "<select size=2><option>a<option>b"
                   "</select>", size_remove, "10");

    TEST_CALL_ARGS(select_change, "<select size=2><option disabled>a<option>b"
                   "</select>", size_one_set, "01");

    TEST_CALL_ARGS(select_change, "<select size=2><option>a<option selected>b"
                   "</select>", size_one_set, "01");

    TEST_CALL_ARGS(select_change, "<select><option>a<option>b</select>",
                   multiple_set, "10");

    TEST_CALL_ARGS(select_change, "<select multiple><option>a<option selected>b"
                   "<option selected>c</select>", multiple_remove, "010");

    TEST_CALL_ARGS(select_change, "<select multiple><option>a<option>b"
                   "</select>", multiple_remove, "10");

    TEST_CALL_ARGS(select_change, "<select multiple size=2><option>a<option>b"
                   "</select>", multiple_remove, "00");
}
TEST_END

TEST_BEGIN_ARGS(select_append, const char *html, select_change_f change,
                const char *attr, const char *need)
{
    lxb_status_t status;
    select_state_t state;
    lxb_dom_node_t *select, *option;
    lxb_html_document_t *document;

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, (const lxb_char_t *) html,
                                     strlen(html));
    test_eq(status, LXB_STATUS_OK);

    select = lxb_dom_interface_node(document->body)->first_child;
    test_ne(select, NULL);
    test_eq(select->local_name, LXB_TAG_SELECT);

    change(select);

    option = lxb_dom_interface_node(lxb_html_document_create_element(document,
                                     (const lxb_char_t *) "option", 6, NULL));
    test_ne(option, NULL);

    if (attr != NULL) {
        attr_set(option, attr);
    }

    lxb_dom_node_insert_child(select, option);

    select_state(select, &state);
    test_eq_str(state.data, need);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(select_append_after_change)
{
    TEST_CALL_ARGS(select_append, "<select><option selected>a<option>b"
                   "<option>c</select>", first_remove, NULL, "100");

    TEST_CALL_ARGS(select_append, "<select><option selected>a<option>b"
                   "<option>c</select>", first_destroy, "disabled", "100");

    TEST_CALL_ARGS(select_append, "<select><option>a<option selected>b"
                   "<option>c</select>", first_remove, NULL, "100");

    TEST_CALL_ARGS(select_append, "<select><optgroup><option selected>a"
                   "</optgroup><option>b</select>", first_remove, NULL, "10");

    TEST_CALL_ARGS(select_append, "<select><div><optgroup><option selected>a"
                   "</optgroup></div><option>b</select>", first_destroy, NULL,
                   "10");

    TEST_CALL_ARGS(select_append, "<select><option selected>a<option>b"
                   "</select>", first_selected_remove, NULL, "100");

    TEST_CALL_ARGS(select_append, "<select><option disabled>a</select>",
                   first_disabled_remove, "disabled", "10");

    TEST_CALL_ARGS(select_append, "<select><optgroup disabled><option>a"
                   "</optgroup></select>", first_disabled_remove, "disabled",
                   "10");

    TEST_CALL_ARGS(select_append, "<select><option selected>a<option>b"
                   "</select>", last_selected_set, NULL, "010");

    TEST_CALL_ARGS(select_append, "<select><option selected>a<option>b"
                   "</select>", last_selected_set, "selected", "001");

    TEST_CALL_ARGS(select_append, "<select size=2><option>a<option>b"
                   "</select>", size_remove, NULL, "100");

    TEST_CALL_ARGS(select_append, "<select><option>a<option>b</select>",
                   multiple_set, "selected", "101");

    TEST_CALL_ARGS(select_append, "<select multiple><option selected>a"
                   "<option selected>b</select>", multiple_remove, NULL,
                   "100");
}
TEST_END

TEST_BEGIN(select_insert_first)
{
    lxb_status_t status;
    select_state_t state;
    lxb_dom_node_t *select, *option;
    lxb_html_document_t *document;

    static const lxb_char_t html[] = "<select><option>a<option selected>b"
                                     "<option>c</select>";

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    select = lxb_dom_interface_node(document->body)->first_child;
    test_ne(select, NULL);

    option = lxb_dom_interface_node(lxb_html_document_create_element(document,
                                     (const lxb_char_t *) "option", 6, NULL));
    test_ne(option, NULL);

    attr_set(option, "selected");

    lxb_dom_node_insert_before(select->first_child, option);

    select_state(select, &state);
    test_eq_str(state.data, "0010");

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN_ARGS(select_many, const char *tag, bool last)
{
    size_t length;
    lxb_char_t *html;
    lxb_status_t status;
    lxb_dom_node_t *select, *node, *body;
    lxb_html_element_t *element;
    lxb_html_document_t *document;

    static const size_t count = 50000;

    length = strlen(tag);

    html = lexbor_malloc(length * count);
    test_ne(html, NULL);

    for (size_t i = 0; i < count; i++) {
        memcpy(html + i * length, tag, length);
    }

    document = lxb_html_document_create();
    test_ne(document, NULL);

    status = lxb_html_document_parse(document,
                                     (const lxb_char_t *) "<select></select>",
                                     17);
    test_eq(status, LXB_STATUS_OK);

    body = lxb_dom_interface_node(document->body);
    select = body->first_child;
    test_ne(select, NULL);

    element = lxb_html_element_inner_html_set(lxb_html_interface_element(select),
                                              html, length * count);
    test_ne(element, NULL);

    node = last ? select->last_child : select->first_child;
    test_eq(lxb_html_option_element_selectedness(lxb_html_interface_option(node)),
            true);
    test_eq(select_count(select), 1);

    select = lxb_dom_node_clone(select, true);
    test_ne(select, NULL);

    lxb_dom_node_insert_child(body, select);

    node = last ? select->last_child : select->first_child;
    test_eq(lxb_html_option_element_selectedness(lxb_html_interface_option(node)),
            true);
    test_eq(select_count(select), 1);

    all_remove(select);
    lxb_dom_node_destroy_deep(body->first_child);
    test_eq(body->first_child, select);

    lexbor_free(html);
    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(select_many_options)
{
    TEST_CALL_ARGS(select_many, "<option>", false);
    TEST_CALL_ARGS(select_many, "<option selected>", true);
}
TEST_END

int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(select_list_of_options);
    TEST_ADD(select_remove_selected);
    TEST_ADD(select_remove_group);
    TEST_ADD(select_option_attributes);
    TEST_ADD(select_attributes);
    TEST_ADD(select_append_after_change);
    TEST_ADD(select_insert_first);
    TEST_ADD(select_many_options);

    TEST_RUN("lexbor/html/select");
    TEST_RELEASE();
}
