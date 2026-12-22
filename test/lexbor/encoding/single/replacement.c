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


TEST_BEGIN(decode_single)
{
    size_t i;
    lxb_codepoint_t cp;
    const lxb_char_t *p;
    lxb_encoding_decode_t ctx;
    const lxb_encoding_data_t *enc_data;

    for (i = 0; i < sizeof(labels) / sizeof(labels[0]); i++) {
        enc_data = lxb_encoding_data_by_name((const lxb_char_t *) labels[i],
                                             strlen(labels[i]));
        test_ne(enc_data, NULL);
        test_eq(enc_data->encoding, LXB_ENCODING_REPLACEMENT);

        test_eq(lxb_encoding_decode_init_single(&ctx, enc_data),
                LXB_STATUS_OK);

        p = first;
        cp = enc_data->decode_single(&ctx, &p, first);
        test_eq(cp, LXB_ENCODING_DECODE_CONTINUE);
        test_eq(p, first);

        cp = enc_data->decode_single(&ctx, &p, first + sizeof(first));
        test_eq(cp, LXB_ENCODING_DECODE_ERROR);
        test_eq(p, first + sizeof(first));

        cp = enc_data->decode_single(&ctx, &p, first + sizeof(first));
        test_eq(cp, LXB_ENCODING_DECODE_CONTINUE);
        test_eq(p, first + sizeof(first));

        p = second;
        cp = enc_data->decode_single(&ctx, &p, second + sizeof(second));
        test_eq(cp, LXB_ENCODING_DECODE_CONTINUE);
        test_eq(p, second + sizeof(second));

        test_eq(lxb_encoding_decode_finish_single(&ctx), LXB_STATUS_OK);

        test_eq(lxb_encoding_decode_init_single(&ctx, enc_data),
                LXB_STATUS_OK);

        p = second;
        cp = enc_data->decode_single(&ctx, &p, second + 1);
        test_eq(cp, LXB_ENCODING_DECODE_ERROR);
        test_eq(p, second + 1);

        cp = enc_data->decode_single(&ctx, &p, second + sizeof(second));
        test_eq(cp, LXB_ENCODING_DECODE_CONTINUE);
        test_eq(p, second + sizeof(second));
    }
}
TEST_END

int
main(int argc, const char *argv[])
{
    TEST_INIT();

    TEST_ADD(decode_single);

    TEST_RUN("lexbor/encoding/replacement");
    TEST_RELEASE();
}
