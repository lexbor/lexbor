/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/unicode/idna.h>


typedef struct {
    lxb_char_t data[256];
    size_t     length;
}
test_idna_str_t;


static const lexbor_str_t ill_formed[] = {
    lexbor_str("\xC1\x81"),
    lexbor_str("\xC1\x81.com"),
    lexbor_str("\xC0\xAE\xC0\xAE"),
    lexbor_str("\xC2\x41\x42"),
    lexbor_str("\xE2\x41\x42"),
    lexbor_str("\xC3\x22"),
    lexbor_str("\xE0\x80\xAE"),
    lexbor_str("\xED\xA0\x80"),
    lexbor_str("\xF4\x90\x80\x80"),
    lexbor_str("\xF7\xBF\xBF\xBF"),
    lexbor_str("\x61\xC3"),
    lexbor_str("\x80"),
    lexbor_str("\x61\xFF\x62")
};

static const lexbor_str_t ill_formed_label[] = {
    lexbor_str("\xC1\x81"),
    lexbor_str("\xC2\x41\x42"),
    lexbor_str("\xE2\x41\x42"),
    lexbor_str("\xC3\x22"),
    lexbor_str("\xED\xA0\x80"),
    lexbor_str("\x61\xC3"),
    lexbor_str("\x61\xFF\x62")
};


static lxb_status_t
callback(const lxb_char_t *data, size_t len, void *ctx)
{
    test_idna_str_t *str = ctx;

    if (len > sizeof(str->data) - str->length) {
        return LXB_STATUS_ERROR_SMALL_BUFFER;
    }

    memcpy(str->data + str->length, data, len);

    str->length += len;

    return LXB_STATUS_OK;
}

TEST_BEGIN(to_ascii_ill_formed)
{
    size_t i;
    lxb_status_t status;
    test_idna_str_t str;
    lxb_unicode_idna_t *idna;

    idna = lxb_unicode_idna_create();
    status = lxb_unicode_idna_init(idna);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < sizeof(ill_formed) / sizeof(lexbor_str_t); i++) {
        TEST_PRINTLN("Input: " LEXBOR_FORMAT_Z, i);

        str.length = 0;

        status = lxb_unicode_idna_to_ascii(idna, ill_formed[i].data,
                                           ill_formed[i].length, callback,
                                           &str, LXB_UNICODE_IDNA_FLAG_UNDEF);
        test_ne(status, LXB_STATUS_OK);

        lxb_unicode_idna_clean(idna);
    }

    (void) lxb_unicode_idna_destroy(idna, true);
}
TEST_END

TEST_BEGIN(to_unicode_ill_formed)
{
    size_t i;
    lxb_status_t status;
    test_idna_str_t str;
    lxb_unicode_idna_t *idna;

    idna = lxb_unicode_idna_create();
    status = lxb_unicode_idna_init(idna);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < sizeof(ill_formed) / sizeof(lexbor_str_t); i++) {
        TEST_PRINTLN("Input: " LEXBOR_FORMAT_Z, i);

        str.length = 0;

        status = lxb_unicode_idna_to_unicode(idna, ill_formed[i].data,
                                             ill_formed[i].length, callback,
                                             &str, LXB_UNICODE_IDNA_FLAG_UNDEF);
        test_ne(status, LXB_STATUS_OK);

        lxb_unicode_idna_clean(idna);
    }

    (void) lxb_unicode_idna_destroy(idna, true);
}
TEST_END

TEST_BEGIN(validity_ill_formed)
{
    size_t i;

    for (i = 0; i < sizeof(ill_formed_label) / sizeof(lexbor_str_t); i++) {
        TEST_PRINTLN("Input: " LEXBOR_FORMAT_Z, i);

        test_eq(lxb_unicode_idna_validity_criteria(ill_formed_label[i].data,
                                                   ill_formed_label[i].length,
                                                   LXB_UNICODE_IDNA_FLAG_UNDEF),
                false);
    }
}
TEST_END

TEST_BEGIN(to_ascii_well_formed)
{
    lxb_status_t status;
    test_idna_str_t str;
    lxb_unicode_idna_t *idna;

    static const lexbor_str_t ascii = lexbor_str("a.com");
    static const lexbor_str_t latin = lexbor_str("\xC3\xA9.com");
    static const lexbor_str_t cjk = lexbor_str("\xE4\xB8\xAD.cn");
    static const lexbor_str_t emoji = lexbor_str("\xF0\x9F\x98\x80.com");

    idna = lxb_unicode_idna_create();
    status = lxb_unicode_idna_init(idna);
    test_eq(status, LXB_STATUS_OK);

    str.length = 0;
    status = lxb_unicode_idna_to_ascii(idna, ascii.data, ascii.length,
                                       callback, &str,
                                       LXB_UNICODE_IDNA_FLAG_UNDEF);
    test_eq(status, LXB_STATUS_OK);
    test_eq_u_str_n(str.data, str.length, "a.com", 5);

    lxb_unicode_idna_clean(idna);

    str.length = 0;
    status = lxb_unicode_idna_to_ascii(idna, latin.data, latin.length,
                                       callback, &str,
                                       LXB_UNICODE_IDNA_FLAG_UNDEF);
    test_eq(status, LXB_STATUS_OK);
    test_eq_u_str_n(str.data, str.length, "xn--9ca.com", 11);

    lxb_unicode_idna_clean(idna);

    str.length = 0;
    status = lxb_unicode_idna_to_ascii(idna, cjk.data, cjk.length,
                                       callback, &str,
                                       LXB_UNICODE_IDNA_FLAG_UNDEF);
    test_eq(status, LXB_STATUS_OK);
    test_eq_u_str_n(str.data, str.length, "xn--fiq.cn", 10);

    lxb_unicode_idna_clean(idna);

    str.length = 0;
    status = lxb_unicode_idna_to_ascii(idna, emoji.data, emoji.length,
                                       callback, &str,
                                       LXB_UNICODE_IDNA_FLAG_UNDEF);
    test_eq(status, LXB_STATUS_OK);
    test_eq_u_str_n(str.data, str.length, "xn--e28h.com", 12);

    (void) lxb_unicode_idna_destroy(idna, true);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(to_ascii_ill_formed);
    TEST_ADD(to_unicode_ill_formed);
    TEST_ADD(validity_ill_formed);
    TEST_ADD(to_ascii_well_formed);

    TEST_RUN("lexbor/unicode/idna_utf_8");
    TEST_RELEASE();
}
