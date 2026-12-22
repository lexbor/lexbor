/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/encoding/encoding.h>


static const char *const labels[] = {
    "csiso2022kr", "hz-gb-2312", "iso-2022-cn", "iso-2022-cn-ext",
    "iso-2022-kr", "replacement"
};

static const lxb_char_t first[] = {0x1B, 0x24, 0x29, 0x43, 0x0E, 0x21, 0x21};
static const lxb_char_t second[] = {0x0F, 0x61, 0x62};

static const lxb_codepoint_t replacement[] = {
    LXB_ENCODING_REPLACEMENT_CODEPOINT
};


static lxb_status_t
replacement_init(lxb_encoding_decode_t *ctx,
                 const lxb_encoding_data_t *enc_data,
                 lxb_codepoint_t *cps, size_t length)
{
    lxb_status_t status;

    status = lxb_encoding_decode_init(ctx, enc_data, cps, length);
    if (status != LXB_STATUS_OK) {
        return status;
    }

    return lxb_encoding_decode_replace_set(ctx, replacement, 1);
}

TEST_BEGIN(decode_replace)
{
    size_t i;
    lxb_status_t status;
    const lxb_char_t *p;
    lxb_encoding_decode_t ctx;
    const lxb_encoding_data_t *enc_data;
    lxb_codepoint_t cps[4];

    for (i = 0; i < sizeof(labels) / sizeof(labels[0]); i++) {
        enc_data = lxb_encoding_data_by_name((const lxb_char_t *) labels[i],
                                             strlen(labels[i]));
        test_ne(enc_data, NULL);
        test_eq(enc_data->encoding, LXB_ENCODING_REPLACEMENT);

        status = replacement_init(&ctx, enc_data, cps, 4);
        test_eq(status, LXB_STATUS_OK);

        p = first;
        status = enc_data->decode(&ctx, &p, first);
        test_eq(status, LXB_STATUS_OK);
        test_eq(p, first);
        test_eq(lxb_encoding_decode_buf_used(&ctx), 0);

        status = enc_data->decode(&ctx, &p, first + sizeof(first));
        test_eq(status, LXB_STATUS_OK);
        test_eq(p, first + sizeof(first));
        test_eq(lxb_encoding_decode_buf_used(&ctx), 1);
        test_eq(cps[0], LXB_ENCODING_REPLACEMENT_CODEPOINT);

        p = second;
        status = enc_data->decode(&ctx, &p, second + sizeof(second));
        test_eq(status, LXB_STATUS_OK);
        test_eq(p, second + sizeof(second));
        test_eq(lxb_encoding_decode_buf_used(&ctx), 1);

        status = lxb_encoding_decode_finish(&ctx);
        test_eq(status, LXB_STATUS_OK);
        test_eq(lxb_encoding_decode_buf_used(&ctx), 1);

        status = replacement_init(&ctx, enc_data, cps, 4);
        test_eq(status, LXB_STATUS_OK);

        cps[0] = 0x00;
        p = second;

        status = enc_data->decode(&ctx, &p, second + sizeof(second));
        test_eq(status, LXB_STATUS_OK);
        test_eq(p, second + sizeof(second));
        test_eq(lxb_encoding_decode_buf_used(&ctx), 1);
        test_eq(cps[0], LXB_ENCODING_REPLACEMENT_CODEPOINT);
    }
}
TEST_END

TEST_BEGIN(decode_error)
{
    lxb_status_t status;
    const lxb_char_t *p;
    lxb_encoding_decode_t ctx;
    const lxb_encoding_data_t *enc_data;
    lxb_codepoint_t cps[4];

    enc_data = lxb_encoding_data(LXB_ENCODING_REPLACEMENT);
    test_ne(enc_data, NULL);

    status = lxb_encoding_decode_init(&ctx, enc_data, cps, 4);
    test_eq(status, LXB_STATUS_OK);

    p = first;
    status = enc_data->decode(&ctx, &p, first + sizeof(first));
    test_eq(status, LXB_STATUS_ERROR);
    test_eq(p, first + sizeof(first));
    test_eq(lxb_encoding_decode_buf_used(&ctx), 0);

    p = second;
    status = enc_data->decode(&ctx, &p, second + sizeof(second));
    test_eq(status, LXB_STATUS_OK);
    test_eq(p, second + sizeof(second));
    test_eq(lxb_encoding_decode_buf_used(&ctx), 0);

    status = lxb_encoding_decode_finish(&ctx);
    test_eq(status, LXB_STATUS_OK);
    test_eq(lxb_encoding_decode_buf_used(&ctx), 0);
}
TEST_END

TEST_BEGIN(decode_small_buffer)
{
    lxb_status_t status;
    const lxb_char_t *p;
    lxb_encoding_decode_t ctx;
    const lxb_encoding_data_t *enc_data;
    lxb_codepoint_t cps[2];

    static const lxb_codepoint_t replace[] = {0x003F, 0x0021};

    enc_data = lxb_encoding_data(LXB_ENCODING_REPLACEMENT);
    test_ne(enc_data, NULL);

    status = lxb_encoding_decode_init(&ctx, enc_data, cps, 2);
    test_eq(status, LXB_STATUS_OK);

    status = lxb_encoding_decode_replace_set(&ctx, replace, 2);
    test_eq(status, LXB_STATUS_OK);

    lxb_encoding_decode_buf_used_set(&ctx, 1);

    p = first;
    status = enc_data->decode(&ctx, &p, first + sizeof(first));
    test_eq(status, LXB_STATUS_SMALL_BUFFER);
    test_eq(p, first);
    test_eq(lxb_encoding_decode_buf_used(&ctx), 1);

    lxb_encoding_decode_buf_used_set(&ctx, 0);

    status = enc_data->decode(&ctx, &p, first + sizeof(first));
    test_eq(status, LXB_STATUS_OK);
    test_eq(p, first + sizeof(first));
    test_eq(lxb_encoding_decode_buf_used(&ctx), 2);
    test_eq(cps[0], 0x003F);
    test_eq(cps[1], 0x0021);

    p = second;
    status = enc_data->decode(&ctx, &p, second + sizeof(second));
    test_eq(status, LXB_STATUS_OK);
    test_eq(p, second + sizeof(second));
    test_eq(lxb_encoding_decode_buf_used(&ctx), 2);
}
TEST_END

TEST_BEGIN(decode_empty)
{
    lxb_status_t status;
    const lxb_char_t *p;
    lxb_encoding_decode_t ctx;
    const lxb_encoding_data_t *enc_data;
    lxb_codepoint_t cps[4];

    enc_data = lxb_encoding_data(LXB_ENCODING_REPLACEMENT);
    test_ne(enc_data, NULL);

    status = replacement_init(&ctx, enc_data, cps, 4);
    test_eq(status, LXB_STATUS_OK);

    p = first;
    status = enc_data->decode(&ctx, &p, first);
    test_eq(status, LXB_STATUS_OK);
    test_eq(p, first);

    status = lxb_encoding_decode_finish(&ctx);
    test_eq(status, LXB_STATUS_OK);
    test_eq(lxb_encoding_decode_buf_used(&ctx), 0);
}
TEST_END

int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(decode_replace);
    TEST_ADD(decode_error);
    TEST_ADD(decode_small_buffer);
    TEST_ADD(decode_empty);

    TEST_RUN("lexbor/encoding/replacement");
    TEST_RELEASE();
}
