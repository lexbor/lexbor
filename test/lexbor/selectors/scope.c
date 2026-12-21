/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <lexbor/html/html.h>
#include <lexbor/css/css.h>
#include <lexbor/selectors/selectors.h>

#include <unit/test.h>


typedef struct {
    const char *node;
    const char *scope;
    const char *selector;
    const char *need;
}
scope_entry_t;

typedef struct {
    lxb_html_document_t *document;
    lxb_css_parser_t    *parser;
    lxb_selectors_t     *selectors;
}
scope_t;

typedef struct {
    size_t length;
    char   data[128];
}
scope_ids_t;


static const char scope_html[] =
    "<!doctype html><html id=html><head id=head></head><body id=body>"
    "<div id=a><b id=x></b><div id=c><b id=y></b></div></div><b id=z></b>"
    "<template id=t><p id=p1></p><div id=d1><p id=p2></p></div>"
    "<p id=p3></p></template></body></html>";


static lxb_status_t
scope_callback(lxb_dom_node_t *node, lxb_css_selector_specificity_t spec,
               void *ctx)
{
    size_t length;
    const lxb_char_t *id;
    scope_ids_t *ids = ctx;

    id = lxb_dom_element_get_attribute(lxb_dom_interface_element(node),
                                       (const lxb_char_t *) "id", 2, &length);

    if (id == NULL || ids->length + length + 2 > sizeof(ids->data)) {
        return LXB_STATUS_ERROR;
    }

    if (ids->length != 0) {
        ids->data[ids->length++] = ' ';
    }

    memcpy(&ids->data[ids->length], id, length);

    ids->length += length;
    ids->data[ids->length] = '\0';

    return LXB_STATUS_OK;
}

static lxb_dom_node_t *
scope_node(scope_t *scope, const char *id)
{
    lxb_dom_node_t *root;
    lxb_dom_element_t *element;

    if (id == NULL) {
        return NULL;
    }

    root = lxb_dom_interface_node(scope->document);

    if (strcmp(id, "document") == 0) {
        return root;
    }

    if (strcmp(id, "fragment") == 0) {
        root = scope_node(scope, "t");

        return lxb_dom_interface_node(
                                lxb_html_interface_template(root)->content);
    }

    if (id[0] == 'p' || id[0] == 'd') {
        root = scope_node(scope, "fragment");
    }

    element = lxb_dom_element_by_id(lxb_dom_interface_element(root),
                                    (const lxb_char_t *) id, strlen(id));

    return lxb_dom_interface_node(element);
}

TEST_BEGIN_ARGS(scope_create, scope_t *scope)
{
    lxb_status_t status;

    scope->document = lxb_html_document_create();
    status = lxb_html_document_parse(scope->document,
                                     (const lxb_char_t *) scope_html,
                                     sizeof(scope_html) - 1);
    test_eq(status, LXB_STATUS_OK);

    scope->parser = lxb_css_parser_create();
    status = lxb_css_parser_init(scope->parser, NULL);
    test_eq(status, LXB_STATUS_OK);

    scope->selectors = lxb_selectors_create();
    status = lxb_selectors_init(scope->selectors);
    test_eq(status, LXB_STATUS_OK);
}
TEST_END

static void
scope_destroy(scope_t *scope)
{
    (void) lxb_selectors_destroy(scope->selectors, true);
    (void) lxb_css_parser_destroy(scope->parser, true);
    (void) lxb_html_document_destroy(scope->document);
}

typedef lxb_status_t
(*scope_run_f)(scope_t *scope, const scope_entry_t *entry,
               const lxb_css_selector_list_t *list, scope_ids_t *ids);

static lxb_status_t
scope_find(scope_t *scope, const scope_entry_t *entry,
           const lxb_css_selector_list_t *list, scope_ids_t *ids)
{
    return lxb_selectors_find(scope->selectors, scope_node(scope, entry->node),
                              list, scope_callback, ids);
}

static lxb_status_t
scope_find_scoped(scope_t *scope, const scope_entry_t *entry,
                  const lxb_css_selector_list_t *list, scope_ids_t *ids)
{
    return lxb_selectors_find_scoped(scope->selectors,
                                     scope_node(scope, entry->node),
                                     scope_node(scope, entry->scope),
                                     list, scope_callback, ids);
}

static lxb_status_t
scope_match(scope_t *scope, const scope_entry_t *entry,
            const lxb_css_selector_list_t *list, scope_ids_t *ids)
{
    return lxb_selectors_match_node(scope->selectors,
                                    scope_node(scope, entry->node),
                                    list, scope_callback, ids);
}

static lxb_status_t
scope_match_scoped(scope_t *scope, const scope_entry_t *entry,
                   const lxb_css_selector_list_t *list, scope_ids_t *ids)
{
    return lxb_selectors_match_node_scoped(scope->selectors,
                                           scope_node(scope, entry->node),
                                           scope_node(scope, entry->scope),
                                           list, scope_callback, ids);
}

TEST_BEGIN_ARGS(scope_check, const scope_entry_t *entries, size_t length,
                scope_run_f run)
{
    size_t i;
    scope_t scope;
    scope_ids_t ids;
    lxb_status_t status;
    lxb_css_selector_list_t *list;
    const scope_entry_t *entry;

    TEST_CALL_ARGS(scope_create, &scope);

    for (i = 0; i < length; i++) {
        entry = &entries[i];

        ids.length = 0;
        ids.data[0] = '\0';

        list = lxb_css_selectors_parse(scope.parser,
                                       (const lxb_char_t *) entry->selector,
                                       strlen(entry->selector));
        test_ne(list, NULL);

        status = run(&scope, entry, list, &ids);
        test_eq(status, LXB_STATUS_OK);

        if (strcmp(ids.data, entry->need) != 0) {
            TEST_PRINTLN("%s from %s", entry->selector, entry->node);
        }

        test_eq_str(ids.data, entry->need);

        lxb_css_selector_list_destroy_memory(list);
    }

    scope_destroy(&scope);
}
TEST_END

#define scope_check_entries(entries, run)                                     \
    TEST_CALL_ARGS(scope_check, (entries),                                    \
                   sizeof(entries) / sizeof(scope_entry_t), (run))

TEST_BEGIN(find)
{
    static const scope_entry_t entries[] = {
        {"a", NULL, ":scope > b", "x"},
        {"c", NULL, ":scope > b", "y"},
        {"a", NULL, ":scope b", "x y"},
        {"a", NULL, ":scope", ""},
        {"a", NULL, "b:not(:scope > b)", "y"},
        {"a", NULL, ":has(> b):not(:scope)", "c"},
        {"a", NULL, "b:nth-child(1 of :scope > b)", "x"},
        {"a", NULL, ":scope > b, :scope > div > b", "x y"},
        {"a", NULL, ":SCOPE > b", "x"},
        {"a", NULL, ":root > body > div > b", "x"}
    };

    scope_check_entries(entries, scope_find);
}
TEST_END

TEST_BEGIN(find_document)
{
    static const scope_entry_t entries[] = {
        {"document", NULL, ":scope", "html"},
        {"document", NULL, ":scope > html", ""},
        {"document", NULL, ":scope > body", "body"},
        {"document", NULL, ":scope > body > b", "z"},
        {"document", NULL, ":scope b", "x y z"},
        {"document", NULL, ":root:scope", "html"},
        {"document", NULL, ":not(:scope) > html", ""},
        {"document", NULL, ":not(p) > html", ""},
        {"document", NULL, ":root", "html"}
    };

    scope_check_entries(entries, scope_find);
}
TEST_END

TEST_BEGIN(find_fragment)
{
    static const scope_entry_t entries[] = {
        {"fragment", NULL, ":scope", ""},
        {"fragment", NULL, ":scope > p", "p1 p3"},
        {"fragment", NULL, ":scope p", "p1 p2 p3"},
        {"fragment", NULL, ":scope > div > p", "p2"},
        {"fragment", NULL, ":scope > p + div", "d1"},
        {"fragment", NULL, ":scope + p", ""},
        {"fragment", NULL, ":scope ~ p", ""},
        {"fragment", NULL, "p:not(:scope > p)", "p2"},
        {"fragment", NULL, "p:nth-child(1 of :scope > p)", "p1"},
        {"fragment", NULL, ":scope :is(:scope > p)", "p1 p3"},
        {"d1", NULL, ":scope > p", "p2"}
    };

    scope_check_entries(entries, scope_find);
}
TEST_END

TEST_BEGIN(find_fragment_featureless)
{
    static const scope_entry_t entries[] = {
        {"fragment", NULL, "* > p", "p2"},
        {"fragment", NULL, "*:scope > p", ""},
        {"fragment", NULL, ":root > p", ""},
        {"fragment", NULL, ":scope:first-child > p", ""},
        {"fragment", NULL, ":scope:nth-child(1) > p", ""},
        {"fragment", NULL, ":scope:nth-child(1 of :scope) > p", ""},
        {"fragment", NULL, "p:scope > p, div:scope > p", ""},
        {"fragment", NULL, "#d1:scope > p, .x:scope > p", ""},
        {"fragment", NULL, "[id]:scope > p", ""}
    };

    scope_check_entries(entries, scope_find);
}
TEST_END

TEST_BEGIN(find_fragment_logical)
{
    static const scope_entry_t entries[] = {
        {"fragment", NULL, ":is(:scope) > p", "p1 p3"},
        {"fragment", NULL, ":is(p, :scope) > p", "p1 p3"},
        {"fragment", NULL, ":is(:scope, p) > p", "p1 p3"},
        {"fragment", NULL, ":is(div, :scope) > p", "p1 p2 p3"},
        {"fragment", NULL, ":where(:is(:scope)) p", "p1 p2 p3"},
        {"fragment", NULL, ":is(p > :scope) > p", ""},
        {"fragment", NULL, ":is(p :scope, p + :scope, p ~ :scope) > p", ""},
        {"fragment", NULL, ":is(p > :scope, :scope) > p", "p1 p3"},
        {"fragment", NULL, ":is(.x:scope) > p", ""},
        {"fragment", NULL, ":scope:is(:scope, p) > p", "p1 p3"},
        {"fragment", NULL, ":scope:is(p) > p", ""},

        {"fragment", NULL, ":not(p) > p", "p2"},
        {"fragment", NULL, ":not(.x:scope) > p", "p2"},
        {"fragment", NULL, ":not(:scope) > p", "p2"},
        {"fragment", NULL, ":not(:scope, .x) > p", "p2"},
        {"fragment", NULL, ":not(p > :scope) > p", "p1 p2 p3"},
        {"fragment", NULL, ":not(.x, p > :scope) > p", "p1 p2 p3"},
        {"fragment", NULL, ":not(:not(:scope)) > p", "p1 p3"},
        {"fragment", NULL, ":not(:not(div)) > p", "p2"},
        {"fragment", NULL, ":not(:not(:not(:scope))) > p", "p2"},
        {"fragment", NULL, ":not(:is(p)) > p", "p2"},
        {"fragment", NULL, ":not(:is(p, p > :scope)) > p", "p1 p2 p3"},
        {"fragment", NULL, ":scope:not(p) > p", ""}
    };

    scope_check_entries(entries, scope_find);
}
TEST_END

TEST_BEGIN(find_fragment_has)
{
    static const scope_entry_t entries[] = {
        {"fragment", NULL, ":has(> p) > p", "p2"},
        {"fragment", NULL, ":has(> p):has(> div) > p", ""},
        {"fragment", NULL, ":scope:has(> p) > p", "p1 p3"},
        {"fragment", NULL, ":has(> p):scope > p", "p1 p3"},
        {"fragment", NULL, ":is(:scope):has(div p) > p", "p1 p3"},
        {"fragment", NULL, ":scope:has(> i) > p", ""},
        {"fragment", NULL, ":scope:has(+ p, ~ p) > p", ""},
        {"fragment", NULL, ":scope:has(:scope) > p", ""},
        {"fragment", NULL, ":scope:has(> i, > div) > div", "d1"},
        {"fragment", NULL, ":scope:has(:is(:scope > div)) > p", "p1 p3"},
        {"fragment", NULL, ":not(:has(> i)) > p", "p2"},
        {"fragment", NULL, ":not(:scope:has(> i)) > p", "p1 p2 p3"},
        {"fragment", NULL, ":not(:scope:has(> p)) > p", "p2"}
    };

    scope_check_entries(entries, scope_find);
}
TEST_END

TEST_BEGIN(find_scoped)
{
    static const scope_entry_t entries[] = {
        {"document", "a", ":scope", "a"},
        {"document", "a", ":scope + b", "z"},
        {"document", "a", ":has(> :scope)", "body"},
        {"a", "c", ":scope > b", "y"},
        {"a", NULL, ":scope > b", ""},
        {"a", NULL, ":scope > body > div > b", "x"},
        {"a", "document", ":scope > html b", ""},
        {"a", "document", ":scope > body b", "x y"},
        {"document", "document", ":scope", "html"},
        {"document", NULL, ":scope", "html"},
        {"fragment", NULL, ":scope", ""},
        {"fragment", NULL, ":scope > p", ""},
        {"d1", "fragment", ":scope > div > p", "p2"},
        {"fragment", "document", ":scope p", ""}
    };

    scope_check_entries(entries, scope_find_scoped);
}
TEST_END

TEST_BEGIN(match)
{
    static const scope_entry_t entries[] = {
        {"html", NULL, ":scope", "html"},
        {"a", NULL, ":scope", ""},
        {"z", NULL, ":scope > body > b", "z"},
        {"p1", NULL, ":scope, :scope > p", ""}
    };

    scope_check_entries(entries, scope_match);
}
TEST_END

TEST_BEGIN(match_scoped)
{
    static const scope_entry_t entries[] = {
        {"a", "a", ":scope", "a"},
        {"a", "c", ":scope", ""},
        {"html", "a", ":scope", ""},
        {"a", "a", ":not(:scope)", ""},
        {"x", "a", ":scope > b", "x"},
        {"y", "a", ":scope > b", ""},
        {"z", "a", ":scope + b", "z"},
        {"a", "x", ":has(> :scope)", "a"},
        {"a", "y", ":has(> :scope)", ""},
        {"html", NULL, ":scope", "html"},
        {"html", "document", ":scope", "html"},
        {"html", "document", ":scope > html", ""},
        {"p1", "fragment", ":scope > p", "p1"},
        {"p2", "fragment", ":scope > p", ""}
    };

    scope_check_entries(entries, scope_match_scoped);
}
TEST_END

TEST_BEGIN(match_root)
{
    scope_t scope;
    scope_ids_t ids;
    lxb_status_t status;
    lxb_css_selector_list_t *list;

    static const lexbor_str_t slctrs = lexbor_str(":scope, :scope > b");

    TEST_CALL_ARGS(scope_create, &scope);

    lxb_selectors_opt_set(scope.selectors, LXB_SELECTORS_OPT_MATCH_ROOT);

    list = lxb_css_selectors_parse(scope.parser, slctrs.data, slctrs.length);
    test_ne(list, NULL);

    ids.length = 0;

    status = lxb_selectors_find(scope.selectors, scope_node(&scope, "a"),
                                list, scope_callback, &ids);
    test_eq(status, LXB_STATUS_OK);
    test_eq_str(ids.data, "a x");

    lxb_css_selector_list_destroy_memory(list);
    scope_destroy(&scope);
}
TEST_END

TEST_BEGIN_ARGS(scope_nested, scope_t *scope, size_t depth, const char *need)
{
    size_t i, length;
    scope_ids_t ids;
    lxb_char_t *data, *p;
    lxb_status_t status;
    lxb_css_selector_list_t *list;

    static const lexbor_str_t begin = lexbor_str(":not(");
    static const lexbor_str_t scoped = lexbor_str(":scope");
    static const lexbor_str_t end = lexbor_str(", .x)");
    static const lexbor_str_t tail = lexbor_str(" > p");

    length = depth * (begin.length + end.length) + scoped.length + tail.length;

    data = lexbor_malloc(length);
    test_ne(data, NULL);

    p = data;

    for (i = 0; i < depth; i++) {
        memcpy(p, begin.data, begin.length);
        p += begin.length;
    }

    memcpy(p, scoped.data, scoped.length);
    p += scoped.length;

    for (i = 0; i < depth; i++) {
        memcpy(p, end.data, end.length);
        p += end.length;
    }

    memcpy(p, tail.data, tail.length);

    list = lxb_css_selectors_parse(scope->parser, data, length);
    test_ne(list, NULL);

    ids.length = 0;
    ids.data[0] = '\0';

    status = lxb_selectors_find(scope->selectors,
                                scope_node(scope, "fragment"),
                                list, scope_callback, &ids);
    test_eq(status, LXB_STATUS_OK);
    test_eq_str(ids.data, need);

    lxb_css_selector_list_destroy_memory(list);
    (void) lexbor_free(data);
}
TEST_END

TEST_BEGIN(nested)
{
    scope_t scope;

    TEST_CALL_ARGS(scope_create, &scope);

    TEST_CALL_ARGS(scope_nested, &scope, 50000, "p1 p3");
    TEST_CALL_ARGS(scope_nested, &scope, 50001, "p2");

    scope_destroy(&scope);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(find);
    TEST_ADD(find_document);
    TEST_ADD(find_fragment);
    TEST_ADD(find_fragment_featureless);
    TEST_ADD(find_fragment_logical);
    TEST_ADD(find_fragment_has);
    TEST_ADD(find_scoped);
    TEST_ADD(match);
    TEST_ADD(match_scoped);
    TEST_ADD(match_root);
    TEST_ADD(nested);

    TEST_RUN("lexbor/selectors/scope");
    TEST_RELEASE();
}
