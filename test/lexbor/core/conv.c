/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <string.h>
#include <math.h>

#include <unit/test.h>

#include <lexbor/core/conv.h>


TEST_BEGIN(int64_fits)
{
    size_t n;
    lxb_char_t buf[8];

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(5, buf, 1);
    test_eq(n, 1);
    test_eq(buf[0], '5');
    test_eq(buf[1], 0xAA);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(5, buf, 2);
    test_eq(n, 1);
    test_eq(buf[0], '5');
    test_eq(buf[1], 0x00);
    test_eq(buf[2], 0xAA);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(123, buf, sizeof(buf));
    test_eq(n, 3);
    test_eq(buf[0], '1');
    test_eq(buf[1], '2');
    test_eq(buf[2], '3');
    test_eq(buf[3], 0x00);
}
TEST_END

TEST_BEGIN(int64_truncates)
{
    size_t n;
    lxb_char_t buf[8];

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(123, buf, 2);
    test_eq(n, 2);
    test_eq(buf[0], '1');
    test_eq(buf[1], '2');
    test_eq(buf[2], 0xAA);
}
TEST_END

TEST_BEGIN(int64_limits)
{
    size_t n;
    lxb_char_t buf[32];

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(INT64_MIN, buf, sizeof(buf));
    test_eq(n, 20);
    test_eq(memcmp(buf, "-9223372036854775808", 20), 0);
    test_eq(buf[20], 0x00);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(INT64_MAX, buf, sizeof(buf));
    test_eq(n, 19);
    test_eq(memcmp(buf, "9223372036854775807", 19), 0);
    test_eq(buf[19], 0x00);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(INT64_MIN + 1, buf, sizeof(buf));
    test_eq(n, 20);
    test_eq(memcmp(buf, "-9223372036854775807", 20), 0);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(-7, buf, sizeof(buf));
    test_eq(n, 2);
    test_eq(memcmp(buf, "-7", 2), 0);
    test_eq(buf[2], 0x00);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(INT64_MIN, buf, 5);
    test_eq(n, 5);
    test_eq(memcmp(buf, "-9223", 5), 0);
    test_eq(buf[5], 0xAA);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_long_to_data(LONG_MIN, buf, sizeof(buf));
    test_eq(n, (LONG_MIN == INT64_MIN) ? 20 : 11);
}
TEST_END

TEST_BEGIN(int64_terminator)
{
    size_t n;
    lxb_char_t buf[8];

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(0, buf, sizeof(buf));
    test_eq(n, 1);
    test_eq(buf[0], '0');
    test_eq(buf[1], 0x00);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(5, buf, sizeof(buf));
    test_eq(n, 1);
    test_eq(buf[1], 0x00);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(0, buf, 1);
    test_eq(n, 1);
    test_eq(buf[0], '0');
    test_eq(buf[1], 0xAA);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_int64_to_data(-12, buf, 1);
    test_eq(n, 1);
    test_eq(buf[0], '-');
    test_eq(buf[1], 0xAA);
}
TEST_END

TEST_BEGIN(int64_empty)
{
    size_t i, n;
    lxb_char_t buf[8];

    memset(buf, 0xAA, sizeof(buf));

    n = lexbor_conv_int64_to_data(5, &buf[4], 0);
    test_eq(n, 0);

    n = lexbor_conv_int64_to_data(0, &buf[4], 0);
    test_eq(n, 0);

    n = lexbor_conv_int64_to_data(-5, &buf[4], 0);
    test_eq(n, 0);

    n = lexbor_conv_int64_to_data(INT64_MIN, &buf[4], 0);
    test_eq(n, 0);

    for (i = 0; i < sizeof(buf); i++) {
        test_eq(buf[i], 0xAA);
    }
}
TEST_END

TEST_BEGIN(hex_fits)
{
    size_t n;
    lxb_char_t buf[8];

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_dec_to_hex(0xABC, buf, 3, false);
    test_eq(n, 3);
    test_eq(buf[0], 'a');
    test_eq(buf[1], 'b');
    test_eq(buf[2], 'c');
    test_eq(buf[3], 0xAA);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_dec_to_hex(0xABC, buf, 3, true);
    test_eq(n, 3);
    test_eq(buf[0], 'A');
    test_eq(buf[1], 'B');
    test_eq(buf[2], 'C');
}
TEST_END

TEST_BEGIN(hex_capacity)
{
    size_t n;
    lxb_char_t buf[8];

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_dec_to_hex(0xABC, buf, 1, false);
    test_eq(n, 1);
    test_eq(buf[0], 'a');
    test_eq(buf[1], 0xAA);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_dec_to_hex(0xABC, buf, 0, false);
    test_eq(n, 0);
    test_eq(buf[0], 0xAA);

    memset(buf, 0xAA, sizeof(buf));
    n = lexbor_conv_dec_to_hex(0, buf, 1, false);
    test_eq(n, 1);
    test_eq(buf[0], '0');
    test_eq(buf[1], 0xAA);
}
TEST_END

TEST_BEGIN(double_to_long)
{
    test_eq(lexbor_conv_double_to_long(0.0), 0);
    test_eq(lexbor_conv_double_to_long(1.9), 1);
    test_eq(lexbor_conv_double_to_long(-1.9), -1);
    test_eq(lexbor_conv_double_to_long(123456789.0), 123456789);

    test_eq(lexbor_conv_double_to_long((double) LONG_MAX), LONG_MAX);
    test_eq(lexbor_conv_double_to_long((double) LONG_MAX * 2), LONG_MAX);
    test_eq(lexbor_conv_double_to_long(1e300), LONG_MAX);
    test_eq(lexbor_conv_double_to_long(HUGE_VAL), LONG_MAX);
    test_eq(lexbor_conv_double_to_long((double) LONG_MIN), LONG_MIN);
    test_eq(lexbor_conv_double_to_long((double) LONG_MIN * 2), LONG_MIN);
    test_eq(lexbor_conv_double_to_long(-HUGE_VAL), LONG_MIN);

    test_eq(lexbor_conv_double_to_long(NAN), 0);
}
TEST_END

static double
conv_double(const char *str, size_t *read)
{
    double num;
    const lxb_char_t *p = (const lxb_char_t *) str;

    num = lexbor_conv_data_to_double(&p, strlen(str));
    *read = p - (const lxb_char_t *) str;

    return num;
}

TEST_BEGIN(data_to_double)
{
    size_t read;
    char buf[512];
    lxb_char_t *one;
    const lxb_char_t *p;

    test_eq_double(conv_double("1.5", &read), 1.5);
    test_eq_size(read, 3);
    test_eq_double(conv_double("-25e-1px", &read), -2.5);
    test_eq_size(read, 6);
    test_eq_double(conv_double("1e", &read), 1.0);
    test_eq_size(read, 1);

    test_eq_bool(isinf(conv_double("1e4294967296", &read)) != 0, true);
    test_eq_size(read, 12);
    test_eq_bool(isinf(conv_double("1e99999999999999999999", &read)) != 0,
                 true);
    test_eq_double(conv_double("1e-4294967297", &read), 0.0);
    test_eq_double(conv_double("1e-99999999999999999999", &read), 0.0);

    memset(buf, '0', 200);
    memcpy(&buf[200], "1.5", 4);
    test_eq_double(conv_double(buf, &read), 1.5);
    test_eq_size(read, 203);

    memcpy(buf, "0.", 2);
    memset(&buf[2], '0', 300);
    memcpy(&buf[302], "1", 2);
    test_eq_double(conv_double(buf, &read), 1e-301);

    buf[0] = '1';
    memset(&buf[1], '0', 200);
    buf[201] = '\0';
    test_eq_double(conv_double(buf, &read), 1e200);

    one = lexbor_malloc(1);
    test_ne(one, NULL);

    one[0] = '-';
    p = one + 1;

    test_eq_double(lexbor_conv_data_to_double(&p, 0), 0.0);
    test_eq(p, one + 1);

    lexbor_free(one);
}
TEST_END

TEST_BEGIN(data_to_double_rounding)
{
    size_t read, length;
    double low, high;
    char buf[1024];

    static const char half_one[] =
        "1.00000000000000011102230246251565404236316680908203125";

    static const char half_500[] =
        "32733906078961422334325518446310444268785459900453319663039717117"
        "55163937149774145202914149024865820246412041009342851390478059678"
        "974359820629341896704";

    low = 1.0;
    high = nextafter(1.0, 2.0);
    length = strlen(half_one);

    test_eq_double(conv_double(half_one, &read), low);
    test_eq_size(read, length);

    memcpy(buf, half_one, length);
    memset(&buf[length], '0', 300);
    buf[length + 300] = '\0';

    test_eq_double(conv_double(buf, &read), low);
    test_eq_size(read, length + 300);

    buf[length + 300] = '1';
    buf[length + 301] = '\0';

    test_eq_double(conv_double(buf, &read), high);
    test_eq_size(read, length + 301);

    memcpy(buf, "9007199254740993.", 17);
    memset(&buf[17], '0', 200);
    buf[217] = '\0';

    test_eq_double(conv_double(buf, &read), 9007199254740992.0);

    buf[217] = '1';
    buf[218] = '\0';

    test_eq_double(conv_double(buf, &read), 9007199254740994.0);
    test_eq_size(read, 218);

    low = ldexp(1.0, 500);
    high = low + ldexp(1.0, 448);
    length = strlen(half_500);

    test_eq_double(conv_double(half_500, &read), low);
    test_eq_size(read, length);

    memcpy(buf, half_500, length);
    memcpy(&buf[length], ".1", 3);

    test_eq_double(conv_double(buf, &read), high);
    test_eq_size(read, length + 2);

    memcpy(&buf[length], "1e-1", 5);

    test_eq_double(conv_double(buf, &read), high);
    test_eq_size(read, length + 4);

    buf[0] = '-';
    memcpy(&buf[1], half_500, length);
    memcpy(&buf[length + 1], ".1", 3);

    test_eq_double(conv_double(buf, &read), -high);
}
TEST_END

static uint64_t
conv_uint(const char *str, size_t *read)
{
    unsigned num;
    const lxb_char_t *p = (const lxb_char_t *) str;

    num = lexbor_conv_data_to_uint(&p, strlen(str));
    *read = p - (const lxb_char_t *) str;

    return num;
}

static uint64_t
conv_ulong(const char *str, size_t *read)
{
    unsigned long num;
    const lxb_char_t *p = (const lxb_char_t *) str;

    num = lexbor_conv_data_to_ulong(&p, strlen(str));
    *read = p - (const lxb_char_t *) str;

    return num;
}

static int64_t
conv_long(const char *str, size_t *read)
{
    long num;
    const lxb_char_t *p = (const lxb_char_t *) str;

    num = lexbor_conv_data_to_long(&p, strlen(str));
    *read = p - (const lxb_char_t *) str;

    return num;
}

TEST_BEGIN(data_to_uint)
{
    size_t read;

    test_eq(conv_uint("", &read), 0);
    test_eq_size(read, 0);
    test_eq(conv_uint("+1", &read), 0);
    test_eq_size(read, 0);
    test_eq(conv_uint("123x", &read), 123);
    test_eq_size(read, 3);

    test_eq(conv_uint("4294967295", &read), UINT_MAX);
    test_eq_size(read, 10);
    test_eq(conv_uint("004294967295", &read), UINT_MAX);
    test_eq_size(read, 12);
    test_eq(conv_uint("4294967296", &read), UINT_MAX / 10);
    test_eq_size(read, 9);
    test_eq(conv_uint("4294967300", &read), UINT_MAX / 10 + 1);
    test_eq_size(read, 9);
    test_eq(conv_uint("42949672950", &read), UINT_MAX);
    test_eq_size(read, 10);
    test_eq(conv_uint("10000000000", &read), 1000000000);
    test_eq_size(read, 10);
}
TEST_END

TEST_BEGIN(data_to_ulong)
{
    size_t read;

    test_eq(conv_ulong("", &read), 0);
    test_eq_size(read, 0);
    test_eq(conv_ulong("+1", &read), 0);
    test_eq_size(read, 0);
    test_eq(conv_ulong("123x", &read), 123);
    test_eq_size(read, 3);

    if (ULONG_MAX == UINT64_MAX) {
        test_eq(conv_ulong("18446744073709551615", &read), ULONG_MAX);
        test_eq_size(read, 20);
        test_eq(conv_ulong("0018446744073709551615", &read), ULONG_MAX);
        test_eq_size(read, 22);
        test_eq(conv_ulong("18446744073709551616", &read), ULONG_MAX / 10);
        test_eq_size(read, 19);
        test_eq(conv_ulong("184467440737095516150", &read), ULONG_MAX);
        test_eq_size(read, 20);
        test_eq(conv_ulong("46116860184273879040", &read),
                4611686018427387904);
        test_eq_size(read, 19);
    }
    else {
        test_eq(conv_ulong("4294967295", &read), ULONG_MAX);
        test_eq_size(read, 10);
        test_eq(conv_ulong("004294967295", &read), ULONG_MAX);
        test_eq_size(read, 12);
        test_eq(conv_ulong("4294967296", &read), ULONG_MAX / 10);
        test_eq_size(read, 9);
        test_eq(conv_ulong("42949672950", &read), ULONG_MAX);
        test_eq_size(read, 10);
        test_eq(conv_ulong("10000000000", &read), 1000000000);
        test_eq_size(read, 10);
    }
}
TEST_END

TEST_BEGIN(data_to_long)
{
    size_t read;
    lxb_char_t *one;
    const lxb_char_t *p;

    test_eq(conv_long("", &read), 0);
    test_eq_size(read, 0);
    test_eq(conv_long("-", &read), 0);
    test_eq_size(read, 1);
    test_eq(conv_long("-0", &read), 0);
    test_eq_size(read, 2);
    test_eq(conv_long("+123x", &read), 123);
    test_eq_size(read, 4);
    test_eq(conv_long("-123x", &read), -123);
    test_eq_size(read, 4);

    if (LONG_MAX == INT64_MAX) {
        test_eq(conv_long("9223372036854775807", &read), LONG_MAX);
        test_eq_size(read, 19);
        test_eq(conv_long("-9223372036854775807", &read), -LONG_MAX);
        test_eq_size(read, 20);
        test_eq(conv_long("+009223372036854775807", &read), LONG_MAX);
        test_eq_size(read, 22);
        test_eq(conv_long("9223372036854775808", &read), LONG_MAX / 10);
        test_eq_size(read, 18);
        test_eq(conv_long("-9223372036854775808", &read), -(LONG_MAX / 10));
        test_eq_size(read, 19);
        test_eq(conv_long("92233720368547758070", &read), LONG_MAX);
        test_eq_size(read, 19);
        test_eq(conv_long("36893488147419103240", &read),
                3689348814741910324);
        test_eq_size(read, 19);
        test_eq(conv_long("-36893488147419103240", &read),
                -3689348814741910324);
        test_eq_size(read, 20);
    }
    else {
        test_eq(conv_long("2147483647", &read), LONG_MAX);
        test_eq_size(read, 10);
        test_eq(conv_long("-2147483647", &read), -LONG_MAX);
        test_eq_size(read, 11);
        test_eq(conv_long("+002147483647", &read), LONG_MAX);
        test_eq_size(read, 13);
        test_eq(conv_long("2147483648", &read), LONG_MAX / 10);
        test_eq_size(read, 9);
        test_eq(conv_long("-2147483648", &read), -(LONG_MAX / 10));
        test_eq_size(read, 10);
        test_eq(conv_long("21474836470", &read), LONG_MAX);
        test_eq_size(read, 10);
        test_eq(conv_long("4294967300", &read), 429496730);
        test_eq_size(read, 9);
    }

    one = lexbor_malloc(1);
    test_ne(one, NULL);

    one[0] = '-';

    p = one;
    test_eq(lexbor_conv_data_to_long(&p, 0), 0);
    test_eq(p, one);

    p = one + 1;
    test_eq(lexbor_conv_data_to_long(&p, 0), 0);
    test_eq(p, one + 1);

    lexbor_free(one);
}
TEST_END

int
main(int argc, const char * argv[])
{
    (void) argc;
    (void) argv;

    TEST_INIT();

    TEST_ADD(int64_fits);
    TEST_ADD(int64_truncates);
    TEST_ADD(int64_limits);
    TEST_ADD(int64_terminator);
    TEST_ADD(int64_empty);
    TEST_ADD(hex_fits);
    TEST_ADD(hex_capacity);
    TEST_ADD(double_to_long);
    TEST_ADD(data_to_double);
    TEST_ADD(data_to_double_rounding);
    TEST_ADD(data_to_uint);
    TEST_ADD(data_to_ulong);
    TEST_ADD(data_to_long);

    TEST_RUN("lexbor/core/conv");
    TEST_RELEASE();
}
