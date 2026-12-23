/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/unicode/idna.h>


typedef struct {
    size_t     length;
    lxb_char_t data[1024];
}
test_idna_str_t;

typedef struct {
    const char              *input;
    const char              *output;
    lxb_unicode_idna_flag_t flags;
}
test_idna_entry_t;

typedef struct {
    const char      *label;
    lxb_codepoint_t cps[4];
    size_t          length;
    bool            valid;
}
test_idna_label_t;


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

static bool
test_entries(const test_idna_entry_t *entries, size_t length)
{
    size_t i;
    lxb_status_t status;
    test_idna_str_t str;
    lxb_unicode_idna_t *idna;
    const test_idna_entry_t *entry;

    idna = lxb_unicode_idna_create();
    status = lxb_unicode_idna_init(idna);
    if (status != LXB_STATUS_OK) {
        return false;
    }

    for (i = 0; i < length; i++) {
        entry = &entries[i];
        str.length = 0;

        status = lxb_unicode_idna_to_ascii(idna,
                                           (const lxb_char_t *) entry->input,
                                           strlen(entry->input), callback,
                                           &str, entry->flags);

        if (entry->output == NULL) {
            if (status == LXB_STATUS_OK) {
                TEST_PRINTLN("Entry " LEXBOR_FORMAT_Z ": expected an error, "
                             "have: %.*s", i, (int) str.length,
                             (const char *) str.data);
                goto failed;
            }
        }
        else if (status != LXB_STATUS_OK
                 || str.length != strlen(entry->output)
                 || memcmp(str.data, entry->output, str.length) != 0)
        {
            TEST_PRINTLN("Entry " LEXBOR_FORMAT_Z ": status %d, have: %.*s, "
                         "need: %s", i, (int) status, (int) str.length,
                         (const char *) str.data, entry->output);
            goto failed;
        }

        lxb_unicode_idna_clean(idna);
    }

    (void) lxb_unicode_idna_destroy(idna, true);

    return true;

failed:

    (void) lxb_unicode_idna_destroy(idna, true);

    return false;
}

TEST_BEGIN(combining_mark)
{
    static const test_idna_entry_t entries[] = {
        {"\xCC\x81" "a", NULL, LXB_UNICODE_IDNA_FLAG_UNDEF},
        {"b.\xE0\xA4\x82" "a", NULL, LXB_UNICODE_IDNA_FLAG_UNDEF},
        {"\xE2\x83\x9D" "a", NULL, LXB_UNICODE_IDNA_FLAG_UNDEF},
        {"xn--a-wbb", NULL, LXB_UNICODE_IDNA_FLAG_UNDEF},
        {"a\xCC\x81", "xn--1ca", LXB_UNICODE_IDNA_FLAG_UNDEF}
    };

    test_eq(test_entries(entries, sizeof(entries)
                                  / sizeof(test_idna_entry_t)), true);
}
TEST_END

TEST_BEGIN(check_joiners)
{
    static const test_idna_entry_t entries[] = {
        {"a\xE2\x80\x8C" "b", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_JOINERS},
        {"\xE2\x80\x8C" "a", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_JOINERS},
        {"\xD8\xA8\xE2\x80\x8C", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_JOINERS},
        {"\xD8\xA8\xE2\x80\x8C\xD8\xA8", "xn--ngba799q",
         LXB_UNICODE_IDNA_FLAG_CHECK_JOINERS},
        {"\xD8\xA8\xD9\x91\xE2\x80\x8C\xD8\xA8", "xn--ngba6ju11i",
         LXB_UNICODE_IDNA_FLAG_CHECK_JOINERS},
        {"\xE0\xA4\x95\xE2\x80\x8D", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_JOINERS},
        {"\xE0\xA4\x95\xE0\xA5\x8D\xE2\x80\x8D\xE0\xA4\xB7",
         "xn--11b2ezcw70k", LXB_UNICODE_IDNA_FLAG_CHECK_JOINERS},
        {"a\xE2\x80\x8C" "b", "xn--ab-j1t", LXB_UNICODE_IDNA_FLAG_UNDEF}
    };

    test_eq(test_entries(entries, sizeof(entries)
                                  / sizeof(test_idna_entry_t)), true);
}
TEST_END

TEST_BEGIN(check_bidi)
{
    static const test_idna_entry_t entries[] = {
        {"\xD7\x90\xD7\x91", "xn--4dbc", LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"\xD7\x90" "1", "xn--1-zhc", LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"a.\xD7\x90", "a.xn--4db", LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"1a.b", "1a.b", LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"1\xD7\x90", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"1a.\xD7\x90", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"\xD7\x90.1a", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"\xD7\x90" "a", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"a\xD7\x90", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"\xD8\xA7\xD9\xA1" "1", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"\xD8\xA7\xD9\xA1", "xn--mgb0j", LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"\xD9\xA1", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"a-b.\xD7\x90", "a-b.xn--4db", LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"a-.\xD7\x90", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"a_.\xD7\x90", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"a b.\xD7\x90", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"1a.xn--4db", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"\xD7\x90..\xD7\x91.", "xn--4db..xn--5db.",
         LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"\xD7\x90\xD6\xB7", "xn--fdb3c", LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"\xD7\x90-", NULL, LXB_UNICODE_IDNA_FLAG_CHECK_BIDI},
        {"1\xD7\x90", "xn--1-0hc", LXB_UNICODE_IDNA_FLAG_UNDEF}
    };

    test_eq(test_entries(entries, sizeof(entries)
                                  / sizeof(test_idna_entry_t)), true);
}
TEST_END

TEST_BEGIN(nfc)
{
    static const test_idna_entry_t entries[] = {
        {"xn--u-ccb", NULL, LXB_UNICODE_IDNA_FLAG_UNDEF},
        {"a.xn--u-ccb", NULL, LXB_UNICODE_IDNA_FLAG_UNDEF},
        {"a\xCC\x81.xn--u-ccb", NULL, LXB_UNICODE_IDNA_FLAG_UNDEF},
        {"xn--tda", "xn--tda", LXB_UNICODE_IDNA_FLAG_UNDEF},
        {"a\xCC\x81.xn--tda", "xn--1ca.xn--tda", LXB_UNICODE_IDNA_FLAG_UNDEF}
    };

    test_eq(test_entries(entries, sizeof(entries)
                                  / sizeof(test_idna_entry_t)), true);
}
TEST_END

TEST_BEGIN(validity_criteria)
{
    bool valid;
    size_t i, length;
    const char *p;
    const test_idna_label_t *entry;
    lxb_codepoint_t cps[4];

    static const lxb_unicode_idna_flag_t flags
                                      = LXB_UNICODE_IDNA_FLAG_CHECK_BIDI
                                        | LXB_UNICODE_IDNA_FLAG_CHECK_JOINERS;

    static const test_idna_label_t entries[] = {
        {"", {0}, 0, true},
        {"abc", {0x61, 0x62, 0x63}, 3, true},
        {"1a", {0x31, 0x61}, 2, true},
        {"u\xCC\x88", {0x75, 0x0308}, 2, false},
        {"a\xCC\x81\xCC\x96", {0x61, 0x0301, 0x0316}, 3, false},
        {"q\xCC\x96\xCC\x81", {0x71, 0x0316, 0x0301}, 3, true},
        {"q\xCC\x81\xCC\x96", {0x71, 0x0301, 0x0316}, 3, false},
        {"q\xCC\x96\xCC\x95", {0x71, 0x0316, 0x0315}, 3, true},
        {"q\xCC\x95\xCC\x96", {0x71, 0x0315, 0x0316}, 3, false},
        {"\xC3\xA9\xCC\xA3", {0xE9, 0x0323}, 2, false},
        {"\xE1\xBA\xB9\xCC\x81", {0x1EB9, 0x0301}, 2, true},
        {"\xEA\xB0\x80\xE1\x86\xA8", {0xAC00, 0x11A8}, 2, false},
        {"\xCC\x81" "a", {0x0301, 0x61}, 2, false},
        {"a.b", {0x61, 0x2E, 0x62}, 3, false},
        {"A", {0x41}, 1, false},
        {"\xD7\x90" "1", {0x05D0, 0x31}, 2, true},
        {"1\xD7\x90", {0x31, 0x05D0}, 2, false},
        {"a\xE2\x80\x8D", {0x61, 0x200D}, 2, false},
        {"\xE0\xA4\x95\xE0\xA5\x8D\xE2\x80\x8D",
         {0x0915, 0x094D, 0x200D}, 3, true}
    };

    for (i = 0; i < sizeof(entries) / sizeof(test_idna_label_t); i++) {
        TEST_PRINTLN("Entry: " LEXBOR_FORMAT_Z, i);

        entry = &entries[i];
        p = entry->label;
        length = entry->length;

        memcpy(cps, entry->cps, length * sizeof(lxb_codepoint_t));

        valid = lxb_unicode_idna_validity_criteria((const lxb_char_t *) p,
                                                   strlen(p), flags);
        test_eq(valid, entry->valid);

        valid = lxb_unicode_idna_validity_criteria_cp(cps, length, flags);
        test_eq(valid, entry->valid);
    }

    cps[0] = 0x0061;
    cps[1] = 0x110000;

    test_eq(lxb_unicode_idna_validity_criteria_cp(cps, 2, flags), false);

    cps[1] = 0xFFFFFFFF;

    test_eq(lxb_unicode_idna_validity_criteria_cp(cps, 2, flags), false);
}
TEST_END

TEST_BEGIN(ace_label)
{
    size_t i;
    lxb_status_t status;
    const lexbor_str_t *label;
    lxb_unicode_idna_bidi_t bidi = {false, false};

    static const lxb_unicode_idna_flag_t flags
                                        = LXB_UNICODE_IDNA_FLAG_CHECK_BIDI;

    static const lexbor_str_t invalid[] = {
        lexbor_str(""), lexbor_str("a"), lexbor_str("abc-"),
        lexbor_str("u-ccb"), lexbor_str("a-wbb"), lexbor_str("1-0hc")
    };

    static const lexbor_str_t digit = lexbor_str("1-eha");
    static const lexbor_str_t hebrew = lexbor_str("4db");
    static const lexbor_str_t latin = lexbor_str("tda");

    for (i = 0; i < sizeof(invalid) / sizeof(lexbor_str_t); i++) {
        TEST_PRINTLN("Entry: " LEXBOR_FORMAT_Z, i);

        bidi.rtl = false;
        bidi.failed = false;
        label = &invalid[i];

        status = lxb_unicode_idna_ace_label(label->data, label->length, flags,
                                            &bidi);
        test_ne(status, LXB_STATUS_OK);
    }

    bidi.rtl = false;
    bidi.failed = false;

    status = lxb_unicode_idna_ace_label(latin.data, latin.length, flags, &bidi);
    test_eq(status, LXB_STATUS_OK);
    test_eq(bidi.rtl, false);
    test_eq(bidi.failed, false);

    status = lxb_unicode_idna_ace_label(digit.data, digit.length, flags, &bidi);
    test_eq(status, LXB_STATUS_OK);
    test_eq(bidi.rtl, false);
    test_eq(bidi.failed, true);

    status = lxb_unicode_idna_ace_label(hebrew.data, hebrew.length, flags,
                                        &bidi);
    test_ne(status, LXB_STATUS_OK);
    test_eq(bidi.rtl, true);
    test_eq(bidi.failed, true);

    bidi.rtl = false;
    bidi.failed = false;

    status = lxb_unicode_idna_ace_label(hebrew.data, hebrew.length, flags,
                                        &bidi);
    test_eq(status, LXB_STATUS_OK);
    test_eq(bidi.rtl, true);
    test_eq(bidi.failed, false);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(combining_mark);
    TEST_ADD(check_joiners);
    TEST_ADD(check_bidi);
    TEST_ADD(nfc);
    TEST_ADD(validity_criteria);
    TEST_ADD(ace_label);

    TEST_RUN("lexbor/unicode/idna_criteria");
    TEST_RELEASE();
}
