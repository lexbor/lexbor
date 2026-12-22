/*
 * Copyright (C) 2019-2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <string.h>

#include <unit/test.h>

#include <lexbor/html/encoding.h>


#define ATTRIBUTES 2048


static const lxb_char_t *
full_check(const char *data, const lxb_char_t **out_end, size_t idx)
{
    lxb_status_t status;
    const lxb_char_t *name;
    lxb_html_encoding_t em;
    lxb_html_encoding_entry_t *entry;

    *out_end = NULL;

    status = lxb_html_encoding_init(&em);
    if (status != LXB_STATUS_OK) {
        return NULL;
    }

    status = lxb_html_encoding_determine(&em, (const lxb_char_t *) data,
                                         (const lxb_char_t *) (data + strlen(data)));
    if (status != LXB_STATUS_OK) {
        goto failed;
    }

    entry = lxb_html_encoding_meta_entry(&em, idx);
    if (entry == NULL) {
        goto failed;
    }

    name = entry->name;
    *out_end = entry->end;

    lxb_html_encoding_destroy(&em, false);

    return name;

failed:

    lxb_html_encoding_destroy(&em, false);

    return NULL;
}

static const lxb_char_t *
bad_check(const char *data, const lxb_char_t **out_end, size_t idx)
{
    size_t len;
    lxb_status_t status;
    const lxb_char_t *name;
    lxb_html_encoding_t em;
    lxb_html_encoding_entry_t *entry;

    *out_end = NULL;

    status = lxb_html_encoding_init(&em);
    if (status != LXB_STATUS_OK) {
        return NULL;
    }

    len = strlen(data);

    for (size_t i = 0; i <= len; i++) {
        status = lxb_html_encoding_determine(&em, (const lxb_char_t *) data, 
                                             (const lxb_char_t *) (data + i));
        if (status != LXB_STATUS_OK) {
            goto failed;
        }

        entry = lxb_html_encoding_meta_entry(&em, idx);
        if (entry != NULL) {
            goto done;
        }

        lxb_html_encoding_clean(&em);
    }

failed:

    lxb_html_encoding_destroy(&em, false);

    return NULL;

done:

    name = entry->name;
    *out_end = entry->end;

    lxb_html_encoding_destroy(&em, false);

    return name;
}

static lxb_status_t
check(const char *data, const char *need, size_t idx)
{
    const lxb_char_t *name, *end;

    name = full_check(data, &end, idx);
    if (need != NULL) {
        if (name == NULL) {
            return LXB_STATUS_ERROR;
        }

        if (strlen(need) != lxb_size(end - name)
            || memcmp(name, need, (end - name)))
        {
            return LXB_STATUS_ERROR;
        }
    }
    else if (name != NULL) {
        return LXB_STATUS_ERROR;
    }

    name = bad_check(data, &end, idx);
    if (need != NULL) {
        if (name == NULL) {
            return LXB_STATUS_ERROR;
        }

        if (strlen(need) != lxb_size(end - name)
            || memcmp(name, need, (end - name)))
        {
            return LXB_STATUS_ERROR;
        }
    }
    else if (name != NULL) {
        return LXB_STATUS_ERROR;
    }

    return LXB_STATUS_OK;
}

static lxb_char_t *
attributes_append(lxb_char_t *p, size_t from, size_t count)
{
    size_t i, n;

    for (i = from; i < from + count; i++) {
        memcpy(p, " charset-", 9);
        p += 9;

        n = i;

        p[2] = 'a' + n % 26;
        n /= 26;
        p[1] = 'a' + n % 26;
        n /= 26;
        p[0] = 'a' + n % 26;

        p += 3;
    }

    return p;
}

TEST_BEGIN(by_meta)
{
    lxb_status_t status;
    const lxb_char_t *name, *end;

    status = check("<meta charset=utf-8>", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta charset='utf-8'>", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta charset=' utf-8 '>", " utf-8 ", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta http-equiv=\"content-type\" charset=utf-8>", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta charset=utf-8 http-equiv=\"content-type\">", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta http-equiv=\"content-type\" content=\"text/html; charset=utf-8\">", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta content=\"text/html; charset=utf-8\" http-equiv=\"content-type\">", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta content=\"text/html; charset=utf-8\" http-equiv=\"content-typ\">", NULL, 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta http-equiv=\"content-type\" content=\"text/html; charset='utf-8'\">", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta http-equiv=\"content-type\" content=\"text/html; charset=' utf-8 '\">", " utf-8 ", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta http-equiv=\"content-type\" content=\"text/html; charset='utf-8\">", NULL, 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta http-equiv=\"content-type\" content=\"text/html; charset='utf-8   \">", NULL, 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta http-equiv=\"content-type\" content=\"text/html; charset=windows-1251\">"
                   "<meta http-equiv=\"content-type\" content=\"text/html; charset=utf-8\">", "utf-8", 1);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta content=\"text/html; charset=utf-8\">", NULL, 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta http-equiv=\"content-type\" content=\"text/html\">", NULL, 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<html>\n <meta http-equiv=\"content-type\" charset=utf-8>", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("</html lala='><meta charset=cp1251>'>\n <meta http-equiv=\"content-type\" charset=utf-8>", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta charset=\"windows-1251\" name=\"viewport\" content=\"width\">", "windows-1251", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta bu charset=\"windows-1251\" be name=\"viewport\" bu content=\"width\" be>", "windows-1251", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta charset =utf-8>", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta charset = utf-8>", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta charset   =   utf-8   >", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta charset = 'utf-8'>", "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta charset1=utf-7>", NULL, 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta charsett=utf-7>", NULL, 0);
    test_eq(status, LXB_STATUS_OK);

    name = full_check("<meta http-equiv=\"content-type\" "
                     "content=\"text/html; charset=windows-1252\" charset=utf-8>",
                     &end, 0);
    test_ne(name, NULL);
    test_eq((size_t) (end - name), 5);
    test_eq(memcmp(name, "utf-8", 5), 0);

    status = check("<meta charset=utf-8 http-equiv=\"content-type\" "
                   "content=\"text/html; charset=windows-1252\">",
                   "utf-8", 0);
    test_eq(status, LXB_STATUS_OK);
}
TEST_END

TEST_BEGIN(duplicate_attributes)
{
    lxb_status_t status;
    lxb_char_t *data, *p;
    const lxb_char_t *name, *end;

    status = check("<meta charset=koi8-r charset=utf-8>", "koi8-r", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta CHARSET=koi8-r Charset=utf-8>", "koi8-r", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta http-equiv=content-type "
                   "content=\"text/html; charset=koi8-r\" "
                   "CONTENT=\"text/html; charset=utf-8\">", "koi8-r", 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta content=\"text/html\" "
                   "content=\"text/html; charset=koi8-r\" "
                   "http-equiv=content-type>", NULL, 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta http-equiv=refresh HTTP-EQUIV=content-type "
                   "content=\"text/html; charset=koi8-r\">", NULL, 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta http-equal=content-type http-equivs=content-type "
                   "content=\"text/html; charset=koi8-r\">", NULL, 0);
    test_eq(status, LXB_STATUS_OK);

    status = check("<meta charsat=utf-8 contenu=utf-8 charsets=utf-8 "
                   "contents=utf-8 charset=koi8-r>", "koi8-r", 0);
    test_eq(status, LXB_STATUS_OK);

    data = lexbor_malloc(sizeof("<meta charset=koi8-r charset=utf-8>")
                         + 2 * ATTRIBUTES * (sizeof(" charset-aaa") - 1));
    test_ne(data, NULL);

    p = data;

    memcpy(p, "<meta", 5);
    p = attributes_append(p + 5, 0, ATTRIBUTES);

    memcpy(p, " charset=koi8-r", 15);
    p = attributes_append(p + 15, ATTRIBUTES, ATTRIBUTES);

    memcpy(p, " charset=utf-8>", 15);
    p[15] = 0x00;

    name = full_check((const char *) data, &end, 0);
    test_ne(name, NULL);
    test_eq((size_t) (end - name), 6);
    test_eq(memcmp(name, "koi8-r", 6), 0);

    name = full_check((const char *) data, &end, 1);
    test_eq(name, NULL);

    lexbor_free(data);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(by_meta);
    TEST_ADD(duplicate_attributes);

    TEST_RUN("lexbor/html/encoding");
    TEST_RELEASE();
}
