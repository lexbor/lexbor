/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <float.h>
#include <math.h>

#include <unit/test.h>

#include <lexbor/core/dtoa.h>


#define FORMAT_SENTINEL 0xAA
#define FORMAT_SIZE     1600


typedef enum {
    FORMAT_FIXED,
    FORMAT_GENERAL,
    FORMAT_HEX
}
format_t;


static uint64_t format_seed = 0x9E3779B97F4A7C15ULL;

static uint64_t
format_random(void)
{
    format_seed ^= format_seed << 13;
    format_seed ^= format_seed >> 7;
    format_seed ^= format_seed << 17;

    return format_seed;
}

static double
format_double(uint64_t bits)
{
    double num;

    memcpy(&num, &bits, sizeof(double));

    return num;
}

static double
format_pick(size_t i)
{
    uint64_t bits;
    double num;

    switch (i % 6) {
        case 0:
            bits = format_random();
            break;

        case 1:
            bits = format_random() & 0x800FFFFFFFFFFFFFULL;
            break;

        case 2:
            bits = (format_random() & 0x800FFFFFFFFFFFFFULL)
                   | ((uint64_t) (983 + format_random() % 80) << 52);
            break;

        case 3:
            num = (double) (format_random() % 100000000)
                  / pow(10.0, (double) (format_random() % 12));

            return (format_random() & 1) ? -num : num;

        case 4:
            return ldexp((double) (format_random() % 100000),
                         -(int) (format_random() % 30));

        default:
            bits = (format_random() & 0x800FFFFFFFFFFFFFULL)
                   | ((uint64_t) (953 + format_random() % 140) << 52);
            break;
    }

    return format_double(bits);
}

static void
format_general_libc(char *out, size_t size, size_t precision, double num)
{
    int x, p;
    size_t length;
    char *e;
    char tail[16];
    char buf[FORMAT_SIZE];

    if (num == 0 || !isfinite(num)) {
        (void) snprintf(out, size, "%.*g", (int) precision, num);
        return;
    }

    p = (precision == 0) ? 1 : (int) precision;

    (void) snprintf(buf, sizeof(buf), "%.*e", p - 1, num);
    x = atoi(strchr(buf, 'e') + 1);

    if (p > x && x >= -4) {
        (void) snprintf(out, size, "%.*f", p - (x + 1), num);
    }
    else {
        (void) snprintf(out, size, "%.*e", p - 1, num);
    }

    tail[0] = '\0';
    e = strchr(out, 'e');

    if (e != NULL) {
        (void) snprintf(tail, sizeof(tail), "%s", e);
        *e = '\0';
    }

    if (strchr(out, '.') != NULL) {
        length = strlen(out);

        while (out[length - 1] == '0') {
            out[--length] = '\0';
        }

        if (out[length - 1] == '.') {
            out[--length] = '\0';
        }
    }

    length = strlen(out);
    (void) snprintf(&out[length], size - length, "%s", tail);
}

static bool
format_ok(format_t format, double num, size_t digits)
{
    size_t length;
    char need[FORMAT_SIZE];
    lxb_char_t have[FORMAT_SIZE + 1];

    memset(have, FORMAT_SENTINEL, sizeof(have));

    switch (format) {
        case FORMAT_FIXED:
            (void) snprintf(need, sizeof(need), "%.*f", (int) digits, num);
            length = lexbor_dtoa_fixed(num, digits, have, FORMAT_SIZE);
            break;

        case FORMAT_GENERAL:
            format_general_libc(need, sizeof(need), digits, num);
            length = lexbor_dtoa_general(num, digits, have, FORMAT_SIZE);
            break;

        default:
            (void) snprintf(need, sizeof(need), "%a", num);
            length = lexbor_dtoa_hex(num, have, FORMAT_SIZE);
            break;
    }

    if (length != strlen(need) || memcmp(have, need, length) != 0
        || have[length] != FORMAT_SENTINEL)
    {
        TEST_PRINTLN("%d %zu %a: need \"%s\", have \"%.*s\"", (int) format,
                     digits, num, need, (int) length, (const char *) have);
        return false;
    }

    return true;
}

static bool
format_is(format_t format, double num, size_t digits, const char *need)
{
    size_t length;
    lxb_char_t have[FORMAT_SIZE];

    switch (format) {
        case FORMAT_FIXED:
            length = lexbor_dtoa_fixed(num, digits, have, sizeof(have));
            break;

        case FORMAT_GENERAL:
            length = lexbor_dtoa_general(num, digits, have, sizeof(have));
            break;

        default:
            length = lexbor_dtoa_hex(num, have, sizeof(have));
            break;
    }

    if (length != strlen(need) || memcmp(have, need, length) != 0) {
        TEST_PRINTLN("%d %zu %a: need \"%s\", have \"%.*s\"", (int) format,
                     digits, num, need, (int) length, (const char *) have);
        return false;
    }

    return true;
}

TEST_BEGIN(fixed_libc)
{
    size_t i, digits;
    double num;

    for (i = 0; i < 60000; i++) {
        num = format_pick(i);

        if (isnan(num)) {
            continue;
        }

        digits = (i % 97 == 0) ? (size_t) (format_random() % 1100)
                               : (size_t) (format_random() % 22);

        test_eq(format_ok(FORMAT_FIXED, num, digits), true);
    }
}
TEST_END

TEST_BEGIN(general_libc)
{
    size_t i, digits;
    double num;

    for (i = 0; i < 60000; i++) {
        num = format_pick(i);

        if (isnan(num)) {
            continue;
        }

        digits = (i % 89 == 0) ? (size_t) (format_random() % 800)
                               : (size_t) (format_random() % 22);

        test_eq(format_ok(FORMAT_GENERAL, num, digits), true);
    }
}
TEST_END

TEST_BEGIN(hex_libc)
{
    size_t i;
    double num;

    for (i = 0; i < 60000; i++) {
        num = format_pick(i);

        if (isnan(num) || (num != 0 && fabs(num) < DBL_MIN)) {
            continue;
        }

        test_eq(format_ok(FORMAT_HEX, num, 0), true);
    }

    test_eq(format_is(FORMAT_HEX, 5e-324, 0, "0x1p-1074"), true);
    test_eq(format_is(FORMAT_HEX, -1e-320, 0, "-0x1.fap-1064"), true);
    test_eq(format_is(FORMAT_HEX, nextafter(DBL_MIN, 0.0), 0,
                      "0x1.ffffffffffffep-1023"), true);
    test_eq(format_is(FORMAT_HEX, 1e-310, 0, "0x1.2688b70e62bp-1030"), true);
}
TEST_END

TEST_BEGIN(values)
{
    size_t i;
    char buf[FORMAT_SIZE];

    static const double nums[] = {
        0.0, -0.0, 0.5, 1.5, 2.5, 0.125, 0.375, 9.5, 122.0703125, 999999.5,
        7362005.0, 0.1, 1.0 / 3.0, 2.0 / 3.0, 1e-5, 1e-4, 1e5, 1e6, 123456.0,
        1234567.0, 9999995.0, 0.00009999995, 1e21, 1e22, 1e23, DBL_MAX,
        DBL_MIN, 5e-324, -5e-324, INFINITY, -INFINITY
    };

    for (i = 0; i < sizeof(nums) / sizeof(nums[0]); i++) {
        size_t digits;

        for (digits = 0; digits < 30; digits++) {
            test_eq(format_ok(FORMAT_FIXED, nums[i], digits), true);
            test_eq(format_ok(FORMAT_GENERAL, nums[i], digits), true);
        }
    }

    test_eq(format_is(FORMAT_FIXED, 122.0703125, 6, "122.070312"), true);
    test_eq(format_is(FORMAT_FIXED, 122.0703135, 6, "122.070313"), true);
    test_eq(format_is(FORMAT_FIXED, 0.5, 0, "0"), true);
    test_eq(format_is(FORMAT_FIXED, 1.5, 0, "2"), true);
    test_eq(format_is(FORMAT_FIXED, 2.5, 0, "2"), true);
    test_eq(format_is(FORMAT_FIXED, 0.125, 2, "0.12"), true);
    test_eq(format_is(FORMAT_FIXED, 0.375, 2, "0.38"), true);
    test_eq(format_is(FORMAT_FIXED, 999999.5, 0, "1000000"), true);
    test_eq(format_is(FORMAT_FIXED, 0.15, 1, "0.1"), true);
    test_eq(format_is(FORMAT_FIXED, 0.25, 1, "0.2"), true);
    test_eq(format_is(FORMAT_FIXED, 0.35, 1, "0.3"), true);
    test_eq(format_is(FORMAT_FIXED, 9.9999996, 6, "10.000000"), true);

    test_eq(format_is(FORMAT_FIXED, -0.0, 2, "-0.00"), true);
    test_eq(format_is(FORMAT_FIXED, -1e-9, 6, "-0.000000"), true);
    test_eq(format_is(FORMAT_FIXED, -0.6, 0, "-1"), true);
    test_eq(format_is(FORMAT_FIXED, NAN, 6, "nan"), true);
    test_eq(format_is(FORMAT_FIXED, -NAN, 6, "nan"), true);
    test_eq(format_is(FORMAT_FIXED, -INFINITY, 6, "-inf"), true);
    test_eq(format_is(FORMAT_GENERAL, -0.0, 6, "-0"), true);
    test_eq(format_is(FORMAT_GENERAL, -NAN, 6, "nan"), true);
    test_eq(format_is(FORMAT_HEX, -0.0, 0, "-0x0p+0"), true);
    test_eq(format_is(FORMAT_HEX, -NAN, 0, "nan"), true);
    test_eq(format_is(FORMAT_HEX, INFINITY, 0, "inf"), true);

    test_eq(format_is(FORMAT_GENERAL, 7362005.0, 6, "7.362e+06"), true);
    test_eq(format_is(FORMAT_GENERAL, 100000.0, 6, "100000"), true);
    test_eq(format_is(FORMAT_GENERAL, 999999.5, 6, "1e+06"), true);
    test_eq(format_is(FORMAT_GENERAL, 0.0001, 6, "0.0001"), true);
    test_eq(format_is(FORMAT_GENERAL, 0.00001, 6, "1e-05"), true);
    test_eq(format_is(FORMAT_GENERAL, 1.5, 0, "2"), true);
    test_eq(format_is(FORMAT_GENERAL, 123.456, 6, "123.456"), true);
    test_eq(format_is(FORMAT_GENERAL, 1e100, 6, "1e+100"), true);
    test_eq(format_is(FORMAT_GENERAL, 5e-324, 17,
                      "4.9406564584124654e-324"), true);
    test_eq(format_is(FORMAT_GENERAL, DBL_MAX, 6, "1.79769e+308"), true);

    test_eq(format_is(FORMAT_GENERAL, 0.1, 60,
                      "0.10000000000000000555111512312578"
                      "27021181583404541015625"), true);
    test_eq(format_is(FORMAT_FIXED, 1e23, 0, "99999999999999991611392"), true);

    (void) snprintf(buf, sizeof(buf), "%.1074f", 5e-324);
    test_eq_size(strlen(buf), 1076);
    test_eq(format_is(FORMAT_FIXED, 5e-324, 1074, buf), true);
    test_eq(format_ok(FORMAT_FIXED, 5e-324, 1073), true);
    test_eq(format_ok(FORMAT_FIXED, 5e-324, 1075), true);

    test_eq(format_is(FORMAT_HEX, 1.0, 0, "0x1p+0"), true);
    test_eq(format_is(FORMAT_HEX, 0.1, 0, "0x1.999999999999ap-4"), true);
    test_eq(format_is(FORMAT_HEX, -DBL_MAX, 0, "-0x1.fffffffffffffp+1023"),
            true);
}
TEST_END

TEST_BEGIN(buffer)
{
    size_t i, length, need_len;
    lxb_char_t buf[FORMAT_SIZE];
    lxb_char_t full[FORMAT_SIZE];

    static const double nums[] = {
        -DBL_MAX, -1.2345678901234567e-300, 122.0703125, -0.0, 5e-324,
        -INFINITY, NAN
    };

    for (i = 0; i < sizeof(nums) / sizeof(nums[0]); i++) {
        need_len = lexbor_dtoa_fixed(nums[i], 20, full, sizeof(full));

        test_eq(need_len <= LEXBOR_DTOA_FIXED_LENGTH_MAX(20), true);

        for (length = 0; length <= need_len + 1; length++) {
            memset(buf, FORMAT_SENTINEL, sizeof(buf));

            test_eq_size(lexbor_dtoa_fixed(nums[i], 20, buf, length),
                         (length < need_len) ? length : need_len);
            test_eq(memcmp(buf, full,
                           (length < need_len) ? length : need_len), 0);
            test_eq_u_char(buf[(length < need_len) ? length : need_len],
                           FORMAT_SENTINEL);
        }

        need_len = lexbor_dtoa_general(nums[i], 17, full, sizeof(full));

        test_eq(need_len <= LEXBOR_DTOA_GENERAL_LENGTH_MAX(17), true);

        for (length = 0; length <= need_len + 1; length++) {
            memset(buf, FORMAT_SENTINEL, sizeof(buf));

            test_eq_size(lexbor_dtoa_general(nums[i], 17, buf, length),
                         (length < need_len) ? length : need_len);
            test_eq(memcmp(buf, full,
                           (length < need_len) ? length : need_len), 0);
            test_eq_u_char(buf[(length < need_len) ? length : need_len],
                           FORMAT_SENTINEL);
        }

        need_len = lexbor_dtoa_hex(nums[i], full, sizeof(full));

        test_eq(need_len <= LEXBOR_DTOA_HEX_LENGTH_MAX, true);

        for (length = 0; length <= need_len + 1; length++) {
            memset(buf, FORMAT_SENTINEL, sizeof(buf));

            test_eq_size(lexbor_dtoa_hex(nums[i], buf, length),
                         (length < need_len) ? length : need_len);
            test_eq(memcmp(buf, full,
                           (length < need_len) ? length : need_len), 0);
            test_eq_u_char(buf[(length < need_len) ? length : need_len],
                           FORMAT_SENTINEL);
        }
    }

    test_eq_size(lexbor_dtoa_fixed(-DBL_MAX, 7, buf, sizeof(buf)),
                 LEXBOR_DTOA_FIXED_LENGTH_MAX(7));
    test_eq_size(lexbor_dtoa_general(-1.2345678901234567e-308, 17, buf,
                                     sizeof(buf)),
                 LEXBOR_DTOA_GENERAL_LENGTH_MAX(17) - 1);
    test_eq_size(lexbor_dtoa_hex(-DBL_MAX, buf, sizeof(buf)),
                 LEXBOR_DTOA_HEX_LENGTH_MAX);
}
TEST_END


int
main(int argc, const char * argv[])
{
    (void) argc;
    (void) argv;

    TEST_INIT();

    TEST_ADD(fixed_libc);
    TEST_ADD(general_libc);
    TEST_ADD(hex_libc);
    TEST_ADD(values);
    TEST_ADD(buffer);

    TEST_RUN("lexbor/core/dtoa_format");
    TEST_RELEASE();
}
