/*
 * Copyright (C) 2023 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/unicode/unicode.h>


typedef struct {
    const char *source;
    const char *unicode;
    bool       unicode_error;
    const char *ascii_n;
    bool       ascii_n_error;
    const char *ascii_t;
    bool       ascii_t_error;
}
lxb_unicode_idna_test_t;

typedef lxb_status_t
(*test_idna_f)(lxb_unicode_idna_t *idna, const lxb_char_t *data,
               size_t length, lexbor_serialize_cb_f cb, void *ctx,
               lxb_unicode_idna_flag_t flags);


#include "unicode_idna_test_res.h"


static lxb_status_t
callback(const lxb_char_t *data, size_t len, void *ctx)
{
    lexbor_str_t *str = ctx;

    memcpy(str->data, data, len);

    str->length = len;

    return LXB_STATUS_OK;
}

static bool
test_idna(lxb_unicode_idna_t *idna, test_idna_f func, const char *name,
          size_t n, const lxb_unicode_idna_test_t *entry,
          lxb_unicode_idna_flag_t flags, const char *expected, bool error)
{
    size_t length;
    lxb_status_t status;
    lexbor_str_t str;
    lxb_char_t data[4096 * 6];

    str.data = data;
    str.length = 0;

    status = func(idna, (const lxb_char_t *) entry->source,
                  strlen(entry->source), callback, &str, flags);

    if (error) {
        if (status == LXB_STATUS_OK) {
            printf("Test #"LEXBOR_FORMAT_Z" %s: expected an error, have: %.*s\n",
                   n, name, (int) str.length, (const char *) str.data);
            return false;
        }

        return true;
    }

    if (status != LXB_STATUS_OK) {
        printf("Test #"LEXBOR_FORMAT_Z" %s: unexpected error %d\n",
               n, name, (int) status);
        return false;
    }

    length = strlen(expected);

    if (str.length != length || memcmp(str.data, expected, length) != 0) {
        printf("Test #"LEXBOR_FORMAT_Z" %s: result does not match\n"
               "Need: %s\nHave: %.*s\n", n, name, expected,
               (int) str.length, (const char *) str.data);
        return false;
    }

    return true;
}

int
main(int argc, const char *argv[])
{
    size_t n, failed;
    lxb_status_t status;
    lxb_unicode_idna_t idna;
    lxb_unicode_idna_flag_t flags;
    const lxb_unicode_idna_test_t *entry;

    status = lxb_unicode_idna_init(&idna);
    if (status != LXB_STATUS_OK) {
        printf("Failed to init IDNA object\n");
        return EXIT_FAILURE;
    }

    flags = LXB_UNICODE_IDNA_FLAG_USE_STD3ASCII_RULES
            | LXB_UNICODE_IDNA_FLAG_CHECK_HYPHENS
            | LXB_UNICODE_IDNA_FLAG_CHECK_BIDI
            | LXB_UNICODE_IDNA_FLAG_CHECK_JOINERS;

    n = 0;
    failed = 0;

    for (entry = lxb_unicode_idna_test_entries; entry->source != NULL; entry++) {
        if (!test_idna(&idna, lxb_unicode_idna_to_unicode, "toUnicode", n,
                       entry, flags, entry->unicode, entry->unicode_error))
        {
            failed += 1;
        }

        if (!test_idna(&idna, lxb_unicode_idna_to_ascii, "toAsciiN", n,
                       entry, flags | LXB_UNICODE_IDNA_FLAG_VERIFY_DNS_LENGTH,
                       entry->ascii_n, entry->ascii_n_error))
        {
            failed += 1;
        }

        if (!test_idna(&idna, lxb_unicode_idna_to_ascii, "toAsciiT", n,
                       entry, flags | LXB_UNICODE_IDNA_FLAG_VERIFY_DNS_LENGTH
                       | LXB_UNICODE_IDNA_FLAG_TRANSITIONAL_PROCESSING,
                       entry->ascii_t, entry->ascii_t_error))
        {
            failed += 1;
        }

        n += 1;
    }

    (void) lxb_unicode_idna_destroy(&idna, false);

    printf("Tests: "LEXBOR_FORMAT_Z", failed: "LEXBOR_FORMAT_Z"\n",
           n * 3, failed);

    return (failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
