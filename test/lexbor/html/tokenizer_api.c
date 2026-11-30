/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/core/lexbor.h>
#include <lexbor/html/tokenizer.h>
#include <lexbor/html/tree.h>
#include <lexbor/html/interfaces/document.h>
#include <lexbor/dom/interfaces/element.h>
#include <lexbor/dom/interfaces/character_data.h>


static size_t fail_at;
static size_t fail_count;


static bool
fail_next(void)
{
    return fail_count++ == fail_at;
}

static void *
fail_malloc(size_t size)
{
    if (fail_next()) {
        return NULL;
    }

    return malloc(size);
}

static void *
fail_realloc(void *dst, size_t size)
{
    if (fail_next()) {
        return NULL;
    }

    return realloc(dst, size);
}

static void *
fail_calloc(size_t num, size_t size)
{
    if (fail_next()) {
        return NULL;
    }

    return calloc(num, size);
}

static lxb_status_t
tokenize(lxb_html_tokenizer_t *tkz, const lxb_char_t *html, size_t size)
{
    lxb_status_t status;

    status = lxb_html_tokenizer_begin(tkz);
    if (status != LXB_STATUS_OK) {
        return status;
    }

    status = lxb_html_tokenizer_chunk(tkz, html, size);
    if (status != LXB_STATUS_OK) {
        return status;
    }

    return lxb_html_tokenizer_end(tkz);
}

static lxb_html_token_t *
keep_first_p(lxb_html_tokenizer_t *tkz, lxb_html_token_t *token, void *ctx)
{
    lxb_html_token_t **kept = ctx;

    if (*kept == NULL && token->tag_id == LXB_TAG_P) {
        *kept = token;

        return lxb_html_token_create(tkz->dobj_token);
    }

    return token;
}

static lxb_html_token_t *
replace_first_p(lxb_html_tokenizer_t *tkz, lxb_html_token_t *token, void *ctx)
{
    if (token->tag_id == LXB_TAG_P
        && (token->type & LXB_HTML_TOKEN_TYPE_CLOSE) == 0)
    {
        return ctx;
    }

    return token;
}


TEST_BEGIN(inherit_unref)
{
    lxb_status_t status;
    lxb_html_tokenizer_t *base, *child;

    static const lxb_char_t html[] = "<p a=b>x</p>";

    base = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(base);
    test_eq(status, LXB_STATUS_OK);

    child = lxb_html_tokenizer_create();
    test_ne(child, NULL);

    status = lxb_html_tokenizer_inherit(child, base);
    test_eq(status, LXB_STATUS_OK);

    test_eq_size(base->ref_count, 2UL);

    lxb_html_tokenizer_unref(child);

    test_eq_size(base->ref_count, 1UL);

    status = tokenize(base, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_unref(base);
}
TEST_END

TEST_BEGIN(inherit_destroy)
{
    lxb_status_t status;
    lxb_html_tokenizer_t *base, *child;

    static const lxb_char_t html[] = "<p a=b>x</p>";

    base = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(base);
    test_eq(status, LXB_STATUS_OK);

    child = lxb_html_tokenizer_create();
    test_ne(child, NULL);

    status = lxb_html_tokenizer_inherit(child, base);
    test_eq(status, LXB_STATUS_OK);

    status = tokenize(child, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_destroy(child);

    test_eq_size(base->ref_count, 1UL);

    status = tokenize(base, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_destroy(base);
}
TEST_END

TEST_BEGIN(inherit_tree)
{
    lxb_status_t status;
    lxb_dom_node_t *node;
    lxb_dom_character_data_t *text;
    lxb_html_tree_t *tree;
    lxb_html_document_t *document;
    lxb_html_tokenizer_t *base, *child;

    static const lxb_char_t html[] = "<style><b>x</b></style><p a=b>y</p>";

    base = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(base);
    test_eq(status, LXB_STATUS_OK);

    child = lxb_html_tokenizer_create();
    test_ne(child, NULL);

    status = lxb_html_tokenizer_inherit(child, base);
    test_eq(status, LXB_STATUS_OK);

    document = lxb_html_document_create();
    test_ne(document, NULL);

    tree = lxb_html_tree_create();
    status = lxb_html_tree_init(tree, child);
    test_eq(status, LXB_STATUS_OK);

    test_eq(tree->tkz_ref, child);

    lxb_html_tokenizer_tree_set(child, tree);
    lxb_html_tokenizer_tags_set(child, document->dom_document.tags);
    lxb_html_tokenizer_attrs_set(child, document->dom_document.attrs);
    lxb_html_tokenizer_attrs_mraw_set(child, document->dom_document.text);

    status = lxb_html_tree_build(tree, document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    node = lxb_dom_interface_node(document->head);
    test_ne(node, NULL);

    node = node->first_child;
    test_ne(node, NULL);
    test_eq_size(node->local_name, LXB_TAG_STYLE);

    node = node->first_child;
    test_ne(node, NULL);
    test_eq_int(node->type, LXB_DOM_NODE_TYPE_TEXT);
    test_eq(node->next, NULL);

    text = lxb_dom_interface_character_data(node);
    test_eq_str(text->data.data, "<b>x</b>");

    node = lxb_dom_interface_node(document->body);
    test_ne(node, NULL);

    node = node->first_child;
    test_ne(node, NULL);
    test_eq_size(node->local_name, LXB_TAG_P);
    test_ne(lxb_dom_element_attr_by_name(lxb_dom_interface_element(node),
                                         (const lxb_char_t *) "a", 1), NULL);

    lxb_html_tree_destroy(tree);
    lxb_html_document_destroy(document);

    test_eq_size(child->ref_count, 1UL);
    test_eq_size(base->ref_count, 2UL);

    lxb_html_tokenizer_unref(child);

    test_eq_size(base->ref_count, 1UL);

    lxb_html_tokenizer_unref(base);
}
TEST_END

TEST_BEGIN(inherit_tables)
{
    lxb_status_t status;
    lxb_html_tokenizer_t *base, *child;

    static const lxb_char_t html[] = "<p a=b>x</p>";

    base = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(base);
    test_eq(status, LXB_STATUS_OK);

    child = lxb_html_tokenizer_create();
    test_ne(child, NULL);

    status = lxb_html_tokenizer_inherit(child, base);
    test_eq(status, LXB_STATUS_OK);

    status = tokenize(child, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    test_ne(child->tags, NULL);
    test_ne(child->attrs, NULL);
    test_eq(base->tags, NULL);
    test_eq(base->attrs, NULL);

    lxb_html_tokenizer_destroy(child);
    lxb_html_tokenizer_destroy(base);
}
TEST_END

TEST_BEGIN(tables_replaced)
{
    lxb_status_t status;
    lxb_html_tokenizer_t *tkz;
    lxb_html_document_t *document;

    static const lxb_char_t html[] = "<p a=b>x</p>";

    tkz = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(tkz);
    test_eq(status, LXB_STATUS_OK);

    status = tokenize(tkz, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    document = lxb_html_document_create();
    test_ne(document, NULL);

    lxb_html_tokenizer_tags_set(tkz, document->dom_document.tags);
    lxb_html_tokenizer_attrs_set(tkz, document->dom_document.attrs);

    status = tokenize(tkz, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_destroy(tkz);

    status = lxb_html_document_parse(document, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_document_destroy(document);
}
TEST_END

TEST_BEGIN(begin_failure)
{
    size_t i;
    lxb_status_t status, begun;
    lxb_html_tokenizer_t *tkz;

    static const lxb_char_t html[] = "<p a=b>x</p>";

    for (i = 0; ; i++) {
        tkz = lxb_html_tokenizer_create();
        status = lxb_html_tokenizer_init(tkz);
        test_eq(status, LXB_STATUS_OK);

        fail_at = i;
        fail_count = 0;

        (void) lexbor_memory_setup(fail_malloc, fail_realloc, fail_calloc,
                                   free);

        begun = lxb_html_tokenizer_begin(tkz);

        (void) lexbor_memory_setup(malloc, realloc, calloc, free);

        status = tokenize(tkz, html, sizeof(html) - 1);
        test_eq(status, LXB_STATUS_OK);

        lxb_html_tokenizer_destroy(tkz);

        if (begun == LXB_STATUS_OK) {
            break;
        }
    }

    test_ne_size(i, 0UL);
}
TEST_END

TEST_BEGIN(inherit_clean)
{
    size_t i, len, allocated;
    lxb_status_t status;
    const lxb_char_t *name;
    lxb_html_token_t *kept;
    lxb_html_tokenizer_t *base, *child;

    static const lxb_char_t html[] = "<p a=b>x</p>";
    static const lxb_char_t other[] = "<div c=d>y</div>";

    kept = NULL;

    base = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(base);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_callback_token_done_set(base, keep_first_p, &kept);

    status = tokenize(base, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);
    test_ne(kept, NULL);

    allocated = lexbor_dobject_allocated(base->dobj_token);

    child = lxb_html_tokenizer_create();
    test_ne(child, NULL);

    status = lxb_html_tokenizer_inherit(child, base);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 3; i++) {
        status = tokenize(child, other, sizeof(other) - 1);
        test_eq(status, LXB_STATUS_OK);

        lxb_html_tokenizer_clean(child);

        test_eq_size(lexbor_dobject_allocated(base->dobj_token), allocated);
    }

    test_eq_size(kept->tag_id, LXB_TAG_P);
    test_ne(kept->attr_first, NULL);
    test_eq(kept->attr_first, kept->attr_last);

    name = lxb_html_token_attr_name(kept->attr_first, &len);
    test_eq_str_n(name, len, "a", 1);
    test_eq_str_n(kept->attr_first->value, kept->attr_first->value_size,
                  "b", 1);

    lxb_html_tokenizer_destroy(child);
    lxb_html_tokenizer_destroy(base);
}
TEST_END

TEST_BEGIN(inherit_tokens)
{
    size_t i;
    lxb_status_t status;
    lxb_html_tokenizer_t *base, *child;

    static const lxb_char_t html[] = "<p a=b>x</p>";

    base = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(base);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 3; i++) {
        child = lxb_html_tokenizer_create();
        test_ne(child, NULL);

        status = lxb_html_tokenizer_inherit(child, base);
        test_eq(status, LXB_STATUS_OK);

        status = tokenize(child, html, sizeof(html) - 1);
        test_eq(status, LXB_STATUS_OK);

        lxb_html_tokenizer_unref(child);

        test_eq_size(lexbor_dobject_allocated(base->dobj_token), 0UL);
    }

    lxb_html_tokenizer_unref(base);
}
TEST_END

TEST_BEGIN(inherit_token_replaced)
{
    lxb_status_t status;
    lxb_html_token_t *token;
    lxb_html_token_t replacement;
    lxb_html_tokenizer_t *base, *child;

    static const lxb_char_t html[] = "<p>x</p>";

    base = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(base);
    test_eq(status, LXB_STATUS_OK);

    child = lxb_html_tokenizer_create();
    test_ne(child, NULL);

    status = lxb_html_tokenizer_inherit(child, base);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_callback_token_done_set(child, replace_first_p,
                                               &replacement);

    status = tokenize(child, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);
    test_eq(child->token, &replacement);

    lxb_html_tokenizer_clean(child);

    token = lxb_html_token_create(base->dobj_token);
    test_ne(token, NULL);
    test_ne(token, &replacement);

    lxb_html_tokenizer_unref(child);
    lxb_html_tokenizer_unref(base);
}
TEST_END

TEST_BEGIN(inherit_buffer)
{
    size_t size;
    lxb_char_t *text;
    lxb_status_t status;
    lxb_html_tokenizer_t *base, *child;

    static const lxb_char_t html[] = "<p a=b>x</p>";

    size = 40000;

    text = lexbor_malloc(size);
    test_ne(text, NULL);

    memset(text, 'a', size);

    base = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(base);
    test_eq(status, LXB_STATUS_OK);

    child = lxb_html_tokenizer_create();
    test_ne(child, NULL);

    status = lxb_html_tokenizer_inherit(child, base);
    test_eq(status, LXB_STATUS_OK);

    test_ne(child->start, base->start);

    status = tokenize(child, text, size);
    test_eq(status, LXB_STATUS_OK);

    test_ne(child->start, base->start);

    status = tokenize(base, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_destroy(child);

    status = tokenize(base, text, size);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_destroy(base);
    lexbor_free(text);
}
TEST_END

TEST_BEGIN(inherit_failure)
{
    size_t i;
    lxb_status_t status, inherited;
    lxb_html_tokenizer_t *base, *child;

    static const lxb_char_t html[] = "<p a=b>x</p>";

    for (i = 0; ; i++) {
        base = lxb_html_tokenizer_create();
        status = lxb_html_tokenizer_init(base);
        test_eq(status, LXB_STATUS_OK);

        child = lxb_html_tokenizer_create();
        test_ne(child, NULL);

        fail_at = i;
        fail_count = 0;

        (void) lexbor_memory_setup(fail_malloc, fail_realloc, fail_calloc,
                                   free);

        inherited = lxb_html_tokenizer_inherit(child, base);

        (void) lexbor_memory_setup(malloc, realloc, calloc, free);

        lxb_html_tokenizer_destroy(child);

        test_eq_size(base->ref_count, 1UL);

        status = tokenize(base, html, sizeof(html) - 1);
        test_eq(status, LXB_STATUS_OK);

        lxb_html_tokenizer_destroy(base);

        if (inherited == LXB_STATUS_OK) {
            break;
        }
    }

    test_ne_size(i, 0UL);
}
TEST_END

TEST_BEGIN(callback_rewind)
{
    size_t len;
    lxb_status_t status;
    const lxb_char_t *name;
    lxb_html_tree_t *tree;
    lxb_html_token_t *kept;
    lxb_html_tokenizer_t *tkz;

    static const lxb_char_t html[] = "<p a=b>x</p><div c=d e=f>y</div>";

    kept = NULL;

    tkz = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(tkz);
    test_eq(status, LXB_STATUS_OK);

    tree = lxb_html_tree_create();
    status = lxb_html_tree_init(tree, tkz);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_callback_token_done_set(tkz, keep_first_p, &kept);

    status = tokenize(tkz, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);
    test_ne(kept, NULL);

    test_ne(kept->attr_first, NULL);
    test_eq(kept->attr_first, kept->attr_last);

    name = lxb_html_token_attr_name(kept->attr_first, &len);
    test_eq_str_n(name, len, "a", 1);
    test_eq_str_n(kept->attr_first->value, kept->attr_first->value_size,
                  "b", 1);

    lxb_html_tree_destroy(tree);
    lxb_html_tokenizer_unref(tkz);
}
TEST_END

TEST_BEGIN(callback_assigned)
{
    size_t len;
    lxb_status_t status;
    const lxb_char_t *name;
    lxb_html_tree_t *tree;
    lxb_html_token_t *kept;
    lxb_html_tokenizer_t *tkz;

    static const lxb_char_t html[] = "<p a=b>x</p><div c=d e=f>y</div>";

    kept = NULL;

    tkz = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(tkz);
    test_eq(status, LXB_STATUS_OK);

    tree = lxb_html_tree_create();
    status = lxb_html_tree_init(tree, tkz);
    test_eq(status, LXB_STATUS_OK);

    tkz->callback_token_done = keep_first_p;
    tkz->callback_token_ctx = &kept;

    status = tokenize(tkz, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);
    test_ne(kept, NULL);

    test_ne(kept->attr_first, NULL);
    test_eq(kept->attr_first, kept->attr_last);

    name = lxb_html_token_attr_name(kept->attr_first, &len);
    test_eq_str_n(name, len, "a", 1);
    test_eq_str_n(kept->attr_first->value, kept->attr_first->value_size,
                  "b", 1);

    lxb_html_tree_destroy(tree);
    lxb_html_tokenizer_unref(tkz);
}
TEST_END

TEST_BEGIN(callback_assigned_in_tag)
{
    size_t len;
    void *tree_ctx;
    lxb_status_t status;
    const lxb_char_t *name;
    lxb_html_tree_t *tree;
    lxb_html_token_t *kept;
    lxb_html_document_t *document;
    lxb_html_tokenizer_t *tkz;
    lxb_html_tokenizer_token_f tree_callback;

    static const lxb_char_t first[] = "<p a=b";
    static const lxb_char_t second[] = ">x</p>";
    static const lxb_char_t third[] = "<div c=d e=f>y</div><i g=h>z</i>";

    kept = NULL;

    tkz = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(tkz);
    test_eq(status, LXB_STATUS_OK);

    document = lxb_html_document_create();
    test_ne(document, NULL);

    tree = lxb_html_tree_create();
    status = lxb_html_tree_init(tree, tkz);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_tree_set(tkz, tree);
    lxb_html_tokenizer_tags_set(tkz, document->dom_document.tags);
    lxb_html_tokenizer_attrs_set(tkz, document->dom_document.attrs);
    lxb_html_tokenizer_attrs_mraw_set(tkz, document->dom_document.text);

    tree_callback = tkz->callback_token_done;
    tree_ctx = tkz->callback_token_ctx;

    status = lxb_html_tree_begin(tree, document);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_tree_chunk(tree, first, sizeof(first) - 1);
    test_eq(status, LXB_STATUS_OK);

    tkz->callback_token_done = keep_first_p;
    tkz->callback_token_ctx = &kept;

    status = lxb_html_tree_chunk(tree, second, sizeof(second) - 1);
    test_eq(status, LXB_STATUS_OK);
    test_ne(kept, NULL);

    tkz->callback_token_done = tree_callback;
    tkz->callback_token_ctx = tree_ctx;

    status = lxb_html_tree_chunk(tree, third, sizeof(third) - 1);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_html_tree_end(tree);
    test_eq(status, LXB_STATUS_OK);

    test_ne(kept->attr_first, NULL);
    test_eq(kept->attr_first, kept->attr_last);

    name = lxb_html_token_attr_name(kept->attr_first, &len);
    test_eq_str_n(name, len, "a", 1);
    test_eq_str_n(kept->attr_first->value, kept->attr_first->value_size,
                  "b", 1);

    lxb_html_tree_destroy(tree);
    lxb_html_document_destroy(document);
    lxb_html_tokenizer_unref(tkz);
}
TEST_END

TEST_BEGIN(tree_after_callback)
{
    size_t len;
    lxb_status_t status;
    const lxb_char_t *name;
    lxb_html_tree_t *tree;
    lxb_html_token_t *kept;
    lxb_html_document_t *document;
    lxb_html_tokenizer_t *tkz;

    static const lxb_char_t html[] = "<p a=b>x</p>";
    static const lxb_char_t other[] = "<div c=d e=f>y</div><i g=h>z</i>";

    kept = NULL;

    tkz = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(tkz);
    test_eq(status, LXB_STATUS_OK);

    document = lxb_html_document_create();
    test_ne(document, NULL);

    lxb_html_tokenizer_tags_set(tkz, document->dom_document.tags);
    lxb_html_tokenizer_attrs_set(tkz, document->dom_document.attrs);
    lxb_html_tokenizer_attrs_mraw_set(tkz, document->dom_document.text);

    lxb_html_tokenizer_callback_token_done_set(tkz, keep_first_p, &kept);

    status = tokenize(tkz, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);
    test_ne(kept, NULL);

    tree = lxb_html_tree_create();
    status = lxb_html_tree_init(tree, tkz);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_tree_set(tkz, tree);

    status = lxb_html_tree_build(tree, document, other, sizeof(other) - 1);
    test_eq(status, LXB_STATUS_OK);

    test_ne(kept->attr_first, NULL);
    test_eq(kept->attr_first, kept->attr_last);

    name = lxb_html_token_attr_name(kept->attr_first, &len);
    test_eq_str_n(name, len, "a", 1);
    test_eq_str_n(kept->attr_first->value, kept->attr_first->value_size,
                  "b", 1);

    lxb_html_tree_destroy(tree);
    lxb_html_document_destroy(document);
    lxb_html_tokenizer_unref(tkz);
}
TEST_END

TEST_BEGIN(inherit_attr_pool)
{
    size_t len;
    lxb_status_t status;
    const lxb_char_t *name;
    lxb_html_token_t *kept;
    lxb_html_tokenizer_t *base, *child;

    static const lxb_char_t html[] = "<p a=b>x</p>";
    static const lxb_char_t other[] = "<div c=d e=f>y</div><i g=h>z</i>";

    kept = NULL;

    base = lxb_html_tokenizer_create();
    status = lxb_html_tokenizer_init(base);
    test_eq(status, LXB_STATUS_OK);

    lxb_html_tokenizer_callback_token_done_set(base, keep_first_p, &kept);

    status = tokenize(base, html, sizeof(html) - 1);
    test_eq(status, LXB_STATUS_OK);
    test_ne(kept, NULL);

    child = lxb_html_tokenizer_create();
    test_ne(child, NULL);

    status = lxb_html_tokenizer_inherit(child, base);
    test_eq(status, LXB_STATUS_OK);

    test_ne(child->dobj_token_attr, base->dobj_token_attr);

    lxb_html_tokenizer_attr_rewind_set(child, true);

    status = tokenize(child, other, sizeof(other) - 1);
    test_eq(status, LXB_STATUS_OK);

    test_eq_size(lexbor_dobject_allocated(child->dobj_token_attr), 1UL);
    test_eq_size(lexbor_dobject_allocated(base->dobj_token_attr), 1UL);

    test_ne(kept->attr_first, NULL);
    test_eq(kept->attr_first, kept->attr_last);

    name = lxb_html_token_attr_name(kept->attr_first, &len);
    test_eq_str_n(name, len, "a", 1);
    test_eq_str_n(kept->attr_first->value, kept->attr_first->value_size,
                  "b", 1);

    lxb_html_tokenizer_destroy(child);
    lxb_html_tokenizer_destroy(base);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(inherit_unref);
    TEST_ADD(inherit_destroy);
    TEST_ADD(inherit_tree);
    TEST_ADD(inherit_tables);
    TEST_ADD(tables_replaced);
    TEST_ADD(begin_failure);
    TEST_ADD(inherit_clean);
    TEST_ADD(inherit_tokens);
    TEST_ADD(inherit_token_replaced);
    TEST_ADD(inherit_buffer);
    TEST_ADD(inherit_failure);
    TEST_ADD(callback_rewind);
    TEST_ADD(callback_assigned);
    TEST_ADD(callback_assigned_in_tag);
    TEST_ADD(tree_after_callback);
    TEST_ADD(inherit_attr_pool);

    TEST_RUN("lexbor/html/tokenizer_api");
    TEST_RELEASE();
}
