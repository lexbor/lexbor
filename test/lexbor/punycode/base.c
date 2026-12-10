/*
 * Copyright (C) 2023 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/core/str.h>
#include <lexbor/encoding/encoding.h>
#include <lexbor/punycode/punycode.h>


#define TEST_LARGE_LENGTH  1000000
#define TEST_REFERENCE     6000
#define TEST_REFERENCE_MAX 4096
#define TEST_OVERFLOW_MAX  20


typedef struct {
    lxb_char_t data[TEST_REFERENCE_MAX * 2];
    size_t     length;
    size_t     calls;
    bool       unchanged;
}
test_encoded_t;


static lxb_codepoint_t large_source[TEST_LARGE_LENGTH];
static lxb_codepoint_t large_out[TEST_LARGE_LENGTH + 1];

static uint32_t test_seed = 0x9E3779B9;


static lxb_status_t
callback(const lxb_char_t *data, size_t len, void *ctx)
{
    lexbor_str_t *str = ctx;

    str->data = lexbor_malloc(len + 1);
    if (str->data == NULL) {
        return LXB_STATUS_ERROR_MEMORY_ALLOCATION;
    }

    str->length = len;

    memcpy(str->data, data, len);

    str->data[len] = '\0';

    return LXB_STATUS_OK;
}

static lxb_status_t
callback_enc(const lxb_char_t *data, size_t len, void *ctx, bool unchanged)
{
    return callback(data, len, ctx);
}

static lxb_status_t
callback_cp(const lxb_codepoint_t *cps, size_t len, void *ctx)
{
    lxb_codepoint_t *out = ctx;
    size_t i = 0;

    while (i++ < len) {
        *out++ = *cps++;
    }

    *out++ = 0x0000;

    return LXB_STATUS_OK;
}

TEST_BEGIN(encode_chr)
{
    lxb_status_t status;
    lexbor_str_t str;

    const lexbor_str_t input = lexbor_str("лексбор");

    status = lxb_punycode_encode(input.data, input.length, callback_enc, &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq_str(str.data, "90ahpcsme");

    lexbor_free(str.data);
}
TEST_END

TEST_BEGIN(encode_big_buffer)
{
    size_t length;
    lexbor_str_t str;
    lxb_status_t status;
    lxb_char_t *p;
    lxb_char_t buffer[4096 * 4];

    p = buffer;
    length = sizeof(buffer);

    for (size_t i = 0; i < length; i += 2) {
        *p++ = 0xD1;
        *p++ = 0x91;
    }

    status = lxb_punycode_encode(buffer, length, callback_enc, &str);
    test_eq(status, LXB_STATUS_OK);

    lexbor_free(str.data);
}
TEST_END

TEST_BEGIN(encode_big_buffer_edge)
{
    size_t length;
    lexbor_str_t str;
    lxb_status_t status;
    lxb_char_t *p;
    lxb_char_t buffer[4096 * 2];

    p = buffer;
    length = sizeof(buffer);

    for (size_t i = 0; i < length; i += 2) {
        *p++ = 0xD1;
        *p++ = 0x91;
    }

    status = lxb_punycode_encode(buffer, length, callback_enc, &str);
    test_eq(status, LXB_STATUS_OK);

    lexbor_free(str.data);
}
TEST_END

TEST_BEGIN(encode_truncated_utf_8)
{
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_char_t buffer[4096 * 2 + 1];

    memset(buffer, 'a', sizeof(buffer) - 1);

    buffer[sizeof(buffer) - 1] = 0xD1;

    status = lxb_punycode_encode(buffer, sizeof(buffer), callback_enc, &str);
    test_eq(status, LXB_STATUS_ERROR_UNEXPECTED_DATA);
    test_eq(str.data, NULL);
}
TEST_END

TEST_BEGIN(encode_ill_formed_utf_8)
{
    size_t i;
    lxb_status_t status;
    lexbor_str_t str;

    static const lexbor_str_t inputs[] = {
        lexbor_str("\x80"),
        lexbor_str("a\xC0\x80"),
        lexbor_str("\xC2\x41"),
        lexbor_str("\xC2\xC2\x80"),
        lexbor_str("\xE0\x80\x80"),
        lexbor_str("\xE0\xA0\x41"),
        lexbor_str("\xED\xA0\x80"),
        lexbor_str("\xF0\x80\x80\x80"),
        lexbor_str("\xF4\x90\x80\x80"),
        lexbor_str("\xF5\x80\x80\x80"),
        lexbor_str("\xF8\x88\x80\x80\x80"),
        lexbor_str("\xD0\xBB\xD0")
    };

    for (i = 0; i < sizeof(inputs) / sizeof(lexbor_str_t); i++) {
        TEST_PRINTLN("Input: " LEXBOR_FORMAT_Z, i);

        str.data = NULL;

        status = lxb_punycode_encode(inputs[i].data, inputs[i].length,
                                     callback_enc, &str);
        test_eq(status, LXB_STATUS_ERROR_UNEXPECTED_DATA);
        test_eq(str.data, NULL);
    }

    status = lxb_punycode_encode((const lxb_char_t *) "\xF0\x9F\x98\x80" "a", 5,
                                 callback_enc, &str);
    test_eq(status, LXB_STATUS_OK);
    test_eq_str(str.data, "a-iv3s");

    lexbor_free(str.data);
}
TEST_END

static uint32_t
test_random(void)
{
    test_seed ^= test_seed << 13;
    test_seed ^= test_seed >> 17;
    test_seed ^= test_seed << 5;

    return test_seed;
}

static lxb_status_t
callback_encoded(const lxb_char_t *data, size_t len, void *ctx,
                 bool unchanged)
{
    test_encoded_t *enc = ctx;

    enc->calls += 1;

    if (len > sizeof(enc->data)) {
        return LXB_STATUS_ERROR_SMALL_BUFFER;
    }

    memcpy(enc->data, data, len);

    enc->length = len;
    enc->unchanged = unchanged;

    return LXB_STATUS_OK;
}

static size_t
test_reference_adapt(uint64_t delta, size_t numpoints, bool first)
{
    size_t k;

    delta = (first) ? delta / 700 : delta / 2;
    delta += delta / numpoints;

    for (k = 0; delta > ((36 - 1) * 26) / 2; k += 36) {
        delta /= 36 - 1;
    }

    return k + (size_t) ((36 * delta) / (delta + 38));
}

static lxb_char_t
test_reference_digit(uint64_t d)
{
    return (d < 26) ? (lxb_char_t) ('a' + d) : (lxb_char_t) ('0' + d - 26);
}

static lxb_status_t
test_reference_encode(const lxb_codepoint_t *cps, size_t length,
                      test_encoded_t *enc)
{
    size_t i, b, h, k, t, bias;
    uint64_t n, m, q, delta;
    lxb_char_t *p;

    p = enc->data;

    for (i = 0; i < length; i++) {
        if (cps[i] < 0x80) {
            *p++ = (lxb_char_t) cps[i];
        }
    }

    b = p - enc->data;
    h = b;
    enc->unchanged = (b == length);

    if (b > 0 && b < length) {
        *p++ = '-';
    }

    n = 0x80;
    delta = 0;
    bias = 72;

    while (h < length) {
        m = UINT64_MAX;

        for (i = 0; i < length; i++) {
            if (cps[i] >= n && cps[i] < m) {
                m = cps[i];
            }
        }

        if ((m - n) * (h + 1) > UINT32_MAX - delta) {
            return LXB_STATUS_ERROR_OVERFLOW;
        }

        delta += (m - n) * (h + 1);
        n = m;

        for (i = 0; i < length; i++) {
            if (cps[i] < n) {
                delta += 1;

                if (delta > UINT32_MAX) {
                    return LXB_STATUS_ERROR_OVERFLOW;
                }
            }

            if (cps[i] == n) {
                q = delta;

                for (k = 36;; k += 36) {
                    t = (k <= bias) ? 1 : (k >= bias + 26) ? 26 : k - bias;

                    if (q < t) {
                        break;
                    }

                    *p++ = test_reference_digit(t + (q - t) % (36 - t));
                    q = (q - t) / (36 - t);
                }

                *p++ = test_reference_digit(q);

                bias = test_reference_adapt(delta, h + 1, h == b);
                delta = 0;
                h += 1;
            }
        }

        delta += 1;

        if (delta > UINT32_MAX) {
            return LXB_STATUS_ERROR_OVERFLOW;
        }

        n += 1;
    }

    enc->length = p - enc->data;

    return LXB_STATUS_OK;
}

static lxb_codepoint_t
test_reference_cp(unsigned kind, bool scalar)
{
    lxb_codepoint_t cp;

    switch (kind) {
        case 0:
            return 0x80 + test_random() % 0x40;

        case 1:
            return 0x0430 + test_random() % 4;

        case 2:
            return 0x4E00 + test_random() % 0x5000;

        case 3:
            return (test_random() % 2) ? 0x10FFFF : 0x80;

        default:
            break;
    }

    if (kind == 4 && !scalar) {
        return 0x80 + test_random() % (UINT32_MAX - 0x80);
    }

    cp = 0x80 + test_random() % (0x110000 - 0x80);

    return (cp >= 0xD800 && cp <= 0xDFFF) ? cp - 0x800 : cp;
}

TEST_BEGIN(encode_reference)
{
    size_t i, j, k, len, count, basic;
    unsigned kind;
    lxb_char_t *u;
    lxb_status_t status, need_status;
    test_encoded_t need, have;
    lxb_codepoint_t cps[TEST_REFERENCE_MAX];
    lxb_char_t utf8[TEST_REFERENCE_MAX * 4];

    for (i = 0; i < TEST_REFERENCE; i++) {
        count = test_random() % 40;
        basic = (test_random() % 8 == 0) ? 3000 + test_random() % 1000
                                         : test_random() % 40;
        kind = test_random() % 6;
        len = 0;

        for (j = 0; j < count + basic; j++) {
            if (test_random() % (count + basic) < count) {
                cps[len++] = test_reference_cp(kind, (i % 2) == 0);
            }
            else {
                cps[len++] = test_random() % 0x80;
            }
        }

        need.length = 0;
        need_status = test_reference_encode(cps, len, &need);

        for (k = 0; k < 2; k++) {
            have.calls = 0;

            if (k == 0) {
                status = lxb_punycode_encode_cp(cps, len, callback_encoded,
                                                &have);
            }
            else {
                if (i % 2 != 0) {
                    break;
                }

                u = utf8;

                for (j = 0; j < len; j++) {
                    (void) lxb_encoding_encode_utf_8_single(NULL, &u,
                                                            utf8 + sizeof(utf8),
                                                            cps[j]);
                }

                status = lxb_punycode_encode(utf8, u - utf8, callback_encoded,
                                             &have);
            }

            if (status != need_status) {
                TEST_PRINTLN("Input "LEXBOR_FORMAT_Z", API "LEXBOR_FORMAT_Z,
                             i, k);
            }

            test_eq(status, need_status);

            if (status != LXB_STATUS_OK) {
                test_eq_size(have.calls, 0);
                continue;
            }

            test_eq_size(have.calls, 1);
            test_eq_bool(have.unchanged, need.unchanged);
            test_eq_str_n(have.data, have.length, need.data, need.length);
        }
    }
}
TEST_END

TEST_BEGIN(encode_reference_overflow)
{
    size_t i, j, k, len, basic;
    lxb_status_t status, need_status;
    test_encoded_t need, have;
    lxb_codepoint_t cps[4400];

    static const lxb_codepoint_t tops[] = {
        0x10FFFF, 0x10000, 0x80000000, UINT32_MAX
    };

    for (basic = 3900; basic <= 4300; basic += 37) {
        for (k = 1; k <= TEST_OVERFLOW_MAX; k++) {
            for (j = 0; j < sizeof(tops) / sizeof(lxb_codepoint_t); j++) {
                len = 0;

                while (len < basic) {
                    cps[len++] = 'a';
                }

                for (i = 0; i < k; i++) {
                    cps[len++] = tops[j] - (lxb_codepoint_t) i;
                }

                need.length = 0;
                need_status = test_reference_encode(cps, len, &need);

                have.calls = 0;
                status = lxb_punycode_encode_cp(cps, len, callback_encoded,
                                                &have);
                test_eq(status, need_status);

                if (status == LXB_STATUS_OK) {
                    test_eq_str_n(have.data, have.length, need.data,
                                  need.length);
                }
            }
        }
    }
}
TEST_END

TEST_BEGIN(encode_overflow)
{
    size_t i;
    lxb_status_t status;
    lexbor_str_t str = {0};
    lxb_codepoint_t source[4001];
    lxb_char_t buffer[4004];

    for (i = 0; i < 4000; i++) {
        source[i] = 'a';
        buffer[i] = 'a';
    }

    source[4000] = 0x1061C1;

    memcpy(&buffer[4000], "\xF4\x86\x87\x81", 4);

    status = lxb_punycode_encode_cp(source, 4001, callback_enc, &str);
    test_eq(status, LXB_STATUS_ERROR_OVERFLOW);
    test_eq(str.data, NULL);

    status = lxb_punycode_encode(buffer, sizeof(buffer), callback_enc, &str);
    test_eq(status, LXB_STATUS_ERROR_OVERFLOW);
    test_eq(str.data, NULL);
}
TEST_END

TEST_BEGIN(encode_delta_max)
{
    size_t i;
    lxb_status_t status;
    lexbor_str_t str;
    lxb_codepoint_t source[4096];
    lxb_codepoint_t out[4097];

    for (i = 0; i < 4095; i++) {
        source[i] = 'a';
    }

    source[4095] = 0x10007F;

    status = lxb_punycode_encode_cp(source, 4096, callback_enc, &str);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_punycode_decode_cb_cp(str.data, str.length, callback_cp, out);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 4096; i++) {
        test_eq(out[i], source[i]);
    }

    test_eq(out[4096], 0x0000);

    lexbor_free(str.data);
}
TEST_END

TEST_BEGIN(encode_distinct)
{
    size_t i;
    lexbor_str_t str;
    lxb_status_t status;

    for (i = 0; i < TEST_LARGE_LENGTH; i++) {
        large_source[i] = 0x80 + i;
    }

    status = lxb_punycode_encode_cp(large_source, TEST_LARGE_LENGTH,
                                    callback_enc, &str);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_punycode_decode_cb_cp(str.data, str.length, callback_cp,
                                       large_out);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < TEST_LARGE_LENGTH; i++) {
        test_eq(large_out[i], large_source[i]);
    }

    test_eq(large_out[TEST_LARGE_LENGTH], 0x0000);

    lexbor_free(str.data);
}
TEST_END

TEST_BEGIN(encode_mixed)
{
    size_t i;
    uint32_t seed;
    lexbor_str_t str;
    lxb_status_t status;
    lxb_codepoint_t source[10000];
    lxb_codepoint_t out[10001];

    seed = 1;

    for (i = 0; i < 10000; i++) {
        seed = seed * 1103515245 + 12345;

        switch ((seed >> 16) % 4) {
            case 0:
                source[i] = 'a' + (seed >> 8) % 26;
                break;

            case 1:
            case 2:
                source[i] = 0x0430 + (seed >> 8) % 16;
                break;

            default:
                source[i] = 0x80 + (seed >> 4) % 0x10FF80;
                break;
        }
    }

    status = lxb_punycode_encode_cp(source, 10000, callback_enc, &str);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_punycode_decode_cb_cp(str.data, str.length, callback_cp, out);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 10000; i++) {
        test_eq(out[i], source[i]);
    }

    test_eq(out[10000], 0x0000);

    lexbor_free(str.data);
}
TEST_END

TEST_BEGIN(decode_distinct)
{
    size_t i;
    lexbor_str_t str;
    lxb_status_t status;

    for (i = 0; i < TEST_LARGE_LENGTH; i++) {
        large_source[i] = 0x80 + (TEST_LARGE_LENGTH - 1 - i);
    }

    status = lxb_punycode_encode_cp(large_source, TEST_LARGE_LENGTH,
                                    callback_enc, &str);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_punycode_decode_cb_cp(str.data, str.length, callback_cp,
                                       large_out);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < TEST_LARGE_LENGTH; i++) {
        test_eq(large_out[i], large_source[i]);
    }

    test_eq(large_out[TEST_LARGE_LENGTH], 0x0000);

    lexbor_free(str.data);
}
TEST_END

TEST_BEGIN(decode_mixed)
{
    size_t i, length;
    uint32_t seed;
    lexbor_str_t str;
    lxb_status_t status;
    lxb_codepoint_t *ace;

    length = 100000;
    seed = 1;

    for (i = 0; i < length; i++) {
        seed = seed * 1103515245 + 12345;

        switch ((seed >> 16) % 4) {
            case 0:
                large_source[i] = 'a' + (seed >> 8) % 26;
                break;

            case 1:
                large_source[i] = 0x0430 + (seed >> 8) % 16;
                break;

            default:
                large_source[i] = 0x80 + (seed >> 4) % 0x10FF80;
                break;
        }
    }

    status = lxb_punycode_encode_cp(large_source, length, callback_enc, &str);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_punycode_decode_cb_cp(str.data, str.length, callback_cp,
                                       large_out);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < length; i++) {
        test_eq(large_out[i], large_source[i]);
    }

    test_eq(large_out[length], 0x0000);

    ace = lexbor_malloc(str.length * sizeof(lxb_codepoint_t));
    test_ne(ace, NULL);

    for (i = 0; i < str.length; i++) {
        ace[i] = str.data[i];
    }

    memset(large_out, 0xFF, (length + 1) * sizeof(lxb_codepoint_t));

    status = lxb_punycode_decode_cp(ace, str.length, callback_cp, large_out);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < length; i++) {
        test_eq(large_out[i], large_source[i]);
    }

    test_eq(large_out[length], 0x0000);

    lexbor_free(ace);
    lexbor_free(str.data);
}
TEST_END

TEST_BEGIN(decode_chr)
{
    lxb_status_t status;
    lexbor_str_t str;

    const lexbor_str_t input = lexbor_str("90ahpcsme");

    status = lxb_punycode_decode(input.data, input.length, callback, &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq_str(str.data, "лексбор");

    lexbor_free(str.data);
}
TEST_END

TEST_BEGIN(decode_big_buffer)
{
    size_t length;
    lexbor_str_t str;
    lxb_status_t status;
    lxb_char_t *p;
    lxb_char_t buffer[4096 * 6];

    p = buffer;
    length = sizeof(buffer);

    for (size_t i = 0; i < length; i += 3) {
        *p++ = '6';
        *p++ = '1';
        *p++ = 'a';
    }

    status = lxb_punycode_decode(buffer, length, callback, &str);
    test_eq(status, LXB_STATUS_OK);

    lexbor_free(str.data);
}
TEST_END

TEST_BEGIN(decode_big_buffer_edge)
{
    size_t length;
    lexbor_str_t str;
    lxb_status_t status;
    lxb_char_t *p;
    lxb_char_t buffer[4096 * 3];

    p = buffer;
    length = sizeof(buffer);

    for (size_t i = 0; i < length; i += 3) {
        *p++ = '6';
        *p++ = '1';
        *p++ = 'a';
    }

    status = lxb_punycode_decode(buffer, length, callback, &str);
    test_eq(status, LXB_STATUS_OK);

    lexbor_free(str.data);
}
TEST_END

TEST_BEGIN(cp)
{
    lxb_status_t status;
    lexbor_str_t str;
    const lxb_char_t *input_p, *input_end;
    lxb_codepoint_t *p, *end, *out_p;
    lxb_codepoint_t source[4096];
    lxb_codepoint_t out[4096];

    const lexbor_str_t input = lexbor_str("лексбор");

    input_p = input.data;
    input_end = input_p + input.length;

    p = source;

    while (input_p < input_end) {
        *p++ = lxb_encoding_decode_valid_utf_8_single(&input_p, input_end);
    }

    status = lxb_punycode_encode_cp(source, p - source, callback_enc, &str);
    test_eq(status, LXB_STATUS_OK);

    test_eq_str(str.data, "90ahpcsme");

    status = lxb_punycode_decode_cb_cp(str.data, str.length, callback_cp, out);
    test_eq(status, LXB_STATUS_OK);

    end = p;
    p = source;
    out_p = out;

    while (p < end) {
        test_eq(*p, *out_p);

        p += 1;
        out_p += 1;
    }

    test_eq(*out_p, 0x0000);

    lexbor_free(str.data);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(encode_chr);
    TEST_ADD(encode_big_buffer);
    TEST_ADD(encode_big_buffer_edge);
    TEST_ADD(encode_truncated_utf_8);
    TEST_ADD(encode_ill_formed_utf_8);
    TEST_ADD(encode_overflow);
    TEST_ADD(encode_reference);
    TEST_ADD(encode_reference_overflow);
    TEST_ADD(encode_delta_max);
    TEST_ADD(encode_distinct);
    TEST_ADD(encode_mixed);
    TEST_ADD(decode_distinct);
    TEST_ADD(decode_mixed);
    TEST_ADD(decode_chr);
    TEST_ADD(decode_big_buffer);
    TEST_ADD(decode_big_buffer_edge);
    TEST_ADD(cp);

    TEST_RUN("lexbor/punycode/base");
    TEST_RELEASE();
}
