/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <float.h>
#include <math.h>

#include <unit/test.h>

#include <lexbor/core/dtoa.h>
#include <lexbor/core/strtod.h>

#include "dtoa_oracle.h"


#define DTOA_SENTINEL  0xAA
#define DTOA_SPEC_SIZE 64


static uint64_t dtoa_seed = 0x2545F4914F6CDD1DULL;

static uint64_t
dtoa_random(void)
{
    dtoa_seed ^= dtoa_seed << 13;
    dtoa_seed ^= dtoa_seed >> 7;
    dtoa_seed ^= dtoa_seed << 17;

    return dtoa_seed;
}

static double
dtoa_double(uint64_t bits)
{
    double num;

    memcpy(&num, &bits, sizeof(double));

    return num;
}

static bool
dtoa_shortest_ok(double num)
{
    int n, need_n;
    size_t k, need_k;
    lxb_char_t digits[LEXBOR_DTOA_DIGITS_MAX + 1];
    lxb_char_t need[TEST_DTOA_ORACLE_DIGITS];

    memset(digits, DTOA_SENTINEL, sizeof(digits));

    k = lexbor_dtoa_shortest(num, digits, &n);
    need_k = test_dtoa_oracle(num, need, &need_n);

    if (need_k == 0 || need_k > LEXBOR_DTOA_DIGITS_MAX) {
        TEST_PRINTLN("%.17g: the oracle has %zu digits", num, need_k);
        return false;
    }

    if (k != need_k || n != need_n || memcmp(digits, need, k) != 0) {
        TEST_PRINTLN("%.17g: 0.%.*se%d, the oracle 0.%.*se%d", num,
                     (int) ((k <= LEXBOR_DTOA_DIGITS_MAX) ? k : 0),
                     (const char *) digits, n, (int) need_k,
                     (const char *) need, need_n);
        return false;
    }

    if (digits[k] != DTOA_SENTINEL) {
        TEST_PRINTLN("%.17g: written past the %zu digits", num, k);
        return false;
    }

    if (lexbor_strtod_internal(digits, k, n - (int) k) != num) {
        TEST_PRINTLN("%.17g: 0.%.*se%d is another double", num, (int) k,
                     (const char *) digits, n);
        return false;
    }

    return true;
}

static bool
dtoa_shortest_is(double num, const char *need, int need_n)
{
    int n;
    size_t k;
    lxb_char_t digits[LEXBOR_DTOA_DIGITS_MAX];

    k = lexbor_dtoa_shortest(num, digits, &n);

    if (k != strlen(need) || memcmp(digits, need, k) != 0 || n != need_n) {
        TEST_PRINTLN("%.17g: 0.%.*se%d, expected 0.%se%d", num,
                     (int) ((k <= LEXBOR_DTOA_DIGITS_MAX) ? k : 0),
                     (const char *) digits, n, need, need_n);
        return false;
    }

    return dtoa_shortest_ok(num);
}

static size_t
dtoa_spec_string(double num, char *out)
{
    int n, i;
    size_t k;
    char *p, *end;
    lxb_char_t digits[TEST_DTOA_ORACLE_DIGITS];

    p = out;
    end = out + DTOA_SPEC_SIZE;

    if (isnan(num)) {
        return snprintf(out, DTOA_SPEC_SIZE, "NaN");
    }

    if (num == 0.0) {
        return snprintf(out, DTOA_SPEC_SIZE, "0");
    }

    if (num < 0.0) {
        *p++ = '-';
        num = -num;
    }

    if (isinf(num)) {
        return (p - out) + snprintf(p, end - p, "Infinity");
    }

    k = test_dtoa_oracle(num, digits, &n);

    if ((int) k <= n && n <= 21) {
        p += snprintf(p, end - p, "%.*s", (int) k, (const char *) digits);

        for (i = (int) k; i < n; i++) {
            *p++ = '0';
        }
    }
    else if (0 < n && n <= 21) {
        p += snprintf(p, end - p, "%.*s.%.*s", n, (const char *) digits,
                      (int) k - n, (const char *) digits + n);
    }
    else if (-6 < n && n <= 0) {
        *p++ = '0';
        *p++ = '.';

        for (i = n; i < 0; i++) {
            *p++ = '0';
        }

        p += snprintf(p, end - p, "%.*s", (int) k, (const char *) digits);
    }
    else if (k == 1) {
        p += snprintf(p, end - p, "%ce%c%d", digits[0],
                      (n - 1 < 0) ? '-' : '+', abs(n - 1));
    }
    else {
        p += snprintf(p, end - p, "%c.%.*se%c%d", digits[0], (int) k - 1,
                      (const char *) digits + 1, (n - 1 < 0) ? '-' : '+',
                      abs(n - 1));
    }

    *p = '\0';

    return p - out;
}

static bool
dtoa_is(double num, const char *need)
{
    size_t length;
    lxb_char_t buf[64];

    memset(buf, DTOA_SENTINEL, sizeof(buf));

    length = lexbor_dtoa(num, buf, sizeof(buf));

    if (length != strlen(need) || memcmp(buf, need, length) != 0
        || buf[length] != DTOA_SENTINEL)
    {
        TEST_PRINTLN("%.17g: received %.*s, expected %s", num,
                     (int) ((length < sizeof(buf)) ? length : 0),
                     (const char *) buf, need);
        return false;
    }

    return true;
}

static bool
dtoa_spec_ok(double num)
{
    char need[DTOA_SPEC_SIZE];

    (void) dtoa_spec_string(num, need);

    return dtoa_is(num, need);
}

TEST_BEGIN(shortest_values)
{
    test_eq(dtoa_shortest_is(5e-324, "5", -323), true);
    test_eq(dtoa_shortest_is(1e-323, "1", -322), true);
    test_eq(dtoa_shortest_is(dtoa_double(3), "15", -322), true);
    test_eq(dtoa_shortest_is(DBL_MIN, "22250738585072014", -307), true);
    test_eq(dtoa_shortest_is(nextafter(DBL_MIN, 0.0), "2225073858507201",
                             -307), true);
    test_eq(dtoa_shortest_is(nextafter(DBL_MIN, 1.0), "2225073858507202",
                             -307), true);
    test_eq(dtoa_shortest_is(DBL_MAX, "17976931348623157", 309), true);
    test_eq(dtoa_shortest_is(nextafter(DBL_MAX, 0.0), "17976931348623155",
                             309), true);

    test_eq(dtoa_shortest_is(9007199254740991.0, "9007199254740991", 16),
            true);
    test_eq(dtoa_shortest_is(9007199254740992.0, "9007199254740992", 16),
            true);
    test_eq(dtoa_shortest_is(9007199254740994.0, "9007199254740994", 16),
            true);
    test_eq(dtoa_shortest_is(lexbor_strtod_internal((const lxb_char_t *)
                                                    "9007199254740993",
                                                    16, 0),
                             "9007199254740992", 16), true);
    test_eq(dtoa_shortest_is(9223372036854775808.0, "9223372036854776", 19),
            true);
    test_eq(dtoa_shortest_is(18446744073709551616.0, "18446744073709552",
                             20), true);

    test_eq(dtoa_shortest_is(0.01207, "1207", -1), true);
    test_eq(dtoa_shortest_is(77.201079, "77201079", 2), true);
    test_eq(dtoa_shortest_is(252.06738, "25206738", 3), true);

    test_eq(dtoa_shortest_is(1.0, "1", 1), true);
    test_eq(dtoa_shortest_is(0.5, "5", 0), true);
    test_eq(dtoa_shortest_is(0.30000000000000004, "30000000000000004", 0),
            true);
    test_eq(dtoa_shortest_is(2.0 / 3.0, "6666666666666666", 0), true);
    test_eq(dtoa_shortest_is(1.7976931348623157e15, "17976931348623158",
                             16), true);
    test_eq(dtoa_shortest_is(1e21, "1", 22), true);
    test_eq(dtoa_shortest_is(nextafter(1e21, 0.0), "9999999999999999", 21),
            true);
    test_eq(dtoa_shortest_is(1e-7, "1", -6), true);
    test_eq(dtoa_shortest_is(1e-6, "1", -5), true);
    test_eq(dtoa_shortest_is(nextafter(1e-6, 0.0), "9999999999999997", -6),
            true);
    test_eq(dtoa_shortest_is(1e308, "1", 309), true);
    test_eq(dtoa_shortest_is(1e-308, "1", -307), true);

    test_eq(dtoa_shortest_is(1e23, "1", 24), true);
    test_eq(dtoa_shortest_is(nextafter(1e23, INFINITY), "10000000000000001",
                             24), true);
    test_eq(dtoa_shortest_is(nextafter(1e23, 0.0), "9999999999999997", 23),
            true);

    test_eq(dtoa_shortest_is(ldexp(8887055249355788.0, 664),
                             "6802601037806062", 216), true);
    test_eq(dtoa_shortest_ok(ldexp(8887055249355787.0, 664)), true);
    test_eq(dtoa_shortest_ok(ldexp(8887055249355789.0, 664)), true);
}
TEST_END

TEST_BEGIN(shortest_ties)
{
    int q, k, j;
    size_t i;
    uint64_t c;
    double num;

    test_eq(dtoa_shortest_is(1125899906842624.25, "11258999068426242", 16),
            true);
    test_eq(dtoa_shortest_is(1125899906842624.75, "11258999068426248", 16),
            true);

    for (q = -2; q >= -80; q--) {
        k = (int) floor(q * 0.30102999566398120);
        j = -q + k - 1;

        if (j < 0 || j > 51) {
            continue;
        }

        for (i = 0; i < 200; i++) {
            c = ((dtoa_random() >> (12 + j)) | 1) << j;
            c |= (uint64_t) 1 << 52;

            num = ldexp((double) c, q);

            test_eq(dtoa_shortest_ok(num), true);
        }
    }
}
TEST_END

TEST_BEGIN(shortest_exponents)
{
    int e;
    uint64_t bits;
    double num;

    for (e = -1074; e <= 1023; e++) {
        num = ldexp(1.0, e);

        test_eq(dtoa_shortest_ok(num), true);
        test_eq(dtoa_shortest_ok(nextafter(num, INFINITY)), true);

        if (e > -1074) {
            test_eq(dtoa_shortest_ok(nextafter(num, 0.0)), true);
        }
    }

    for (bits = 1; bits < 0x7FF; bits++) {
        test_eq(dtoa_shortest_ok(dtoa_double(bits << 52)), true);
        test_eq(dtoa_shortest_ok(dtoa_double((bits << 52) + 2)), true);
        test_eq(dtoa_shortest_ok(dtoa_double((bits << 52) - 2)), true);
        test_eq(dtoa_shortest_ok(dtoa_double((bits << 52) + 0x5555555555555)),
                true);
    }

    for (e = -323; e <= 308; e++) {
        num = lexbor_strtod_internal((const lxb_char_t *) "1", 1, e);

        test_eq(dtoa_shortest_ok(num), true);
        test_eq(dtoa_shortest_ok(nextafter(num, 0.0)), true);
        test_eq(dtoa_shortest_ok(nextafter(num, INFINITY)), true);

        num = lexbor_strtod_internal((const lxb_char_t *) "5", 1, e);

        if (num != 0.0 && !isinf(num)) {
            test_eq(dtoa_shortest_ok(num), true);
        }
    }
}
TEST_END

TEST_BEGIN(shortest_subnormals)
{
    size_t i;

    for (i = 1; i <= 30000; i++) {
        test_eq(dtoa_shortest_ok(dtoa_double(i)), true);
    }

    for (i = 0; i < 20000; i++) {
        test_eq(dtoa_shortest_ok(dtoa_double(dtoa_random()
                                              & 0x000FFFFFFFFFFFFFULL)
                                 + 5e-324), true);
    }

    test_eq(dtoa_shortest_ok(dtoa_double(0x000FFFFFFFFFFFFFULL)), true);
    test_eq(dtoa_shortest_ok(dtoa_double(0x0008000000000000ULL)), true);
}
TEST_END

TEST_BEGIN(shortest_integers)
{
    size_t i;
    uint64_t u;

    for (i = 1; i <= 30000; i++) {
        test_eq(dtoa_shortest_ok((double) i), true);
        test_eq(dtoa_shortest_ok((double) i * 1e10), true);
    }

    for (i = 0; i < 2000; i++) {
        u = ((uint64_t) 1 << 53) - 1000 + i;

        test_eq(dtoa_shortest_ok((double) u), true);
    }

    for (i = 0; i < 30000; i++) {
        u = dtoa_random() >> (dtoa_random() & 63);

        if (u != 0) {
            test_eq(dtoa_shortest_ok((double) u), true);
        }
    }
}
TEST_END

TEST_BEGIN(shortest_random)
{
    size_t i;
    uint64_t bits;

    static const double div[] = {1, 10, 100, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8};

    for (i = 0; i < 150000; i++) {
        bits = dtoa_random() & 0x7FFFFFFFFFFFFFFFULL;

        if (bits != 0 && bits < 0x7FF0000000000000ULL) {
            test_eq(dtoa_shortest_ok(dtoa_double(bits)), true);
        }

        test_eq(dtoa_shortest_ok((double) (dtoa_random() % 100000000 + 1)
                                 / div[dtoa_random() % 9]), true);
    }
}
TEST_END

TEST_BEGIN(shortest_invalid)
{
    int n;
    size_t i;
    lxb_char_t digits[LEXBOR_DTOA_DIGITS_MAX];

    static const double nums[] = {0.0, -0.0, -1.0, -5e-324, -DBL_MAX,
                                  INFINITY, -INFINITY, NAN, -NAN};

    for (i = 0; i < sizeof(nums) / sizeof(nums[0]); i++) {
        memset(digits, DTOA_SENTINEL, sizeof(digits));
        n = 12345;

        test_eq_size(lexbor_dtoa_shortest(nums[i], digits, &n), 0);
        test_eq_u_char(digits[0], DTOA_SENTINEL);
        test_eq_int(n, 12345);
    }

    test_eq_size(lexbor_dtoa_shortest(dtoa_double(0x7FF0000000000001ULL),
                                      digits, &n), 0);
    test_eq_size(lexbor_dtoa_shortest(dtoa_double(0x7FFFFFFFFFFFFFFFULL),
                                      digits, &n), 0);
}
TEST_END

TEST_BEGIN(dtoa_strings)
{
    test_eq(dtoa_is(0.0, "0"), true);
    test_eq(dtoa_is(-0.0, "0"), true);
    test_eq(dtoa_is(NAN, "NaN"), true);
    test_eq(dtoa_is(-NAN, "NaN"), true);
    test_eq(dtoa_is(INFINITY, "Infinity"), true);
    test_eq(dtoa_is(-INFINITY, "-Infinity"), true);

    test_eq(dtoa_is(1.0, "1"), true);
    test_eq(dtoa_is(-1.0, "-1"), true);
    test_eq(dtoa_is(100.0, "100"), true);
    test_eq(dtoa_is(9007199254740993.0, "9007199254740992"), true);
    test_eq(dtoa_is(1e20, "100000000000000000000"), true);
    test_eq(dtoa_is(123456789012345680000.0, "123456789012345680000"), true);
    test_eq(dtoa_is(nextafter(1e21, 0.0), "999999999999999900000"), true);
    test_eq(dtoa_is(-nextafter(1e21, 0.0), "-999999999999999900000"), true);

    test_eq(dtoa_is(1.5, "1.5"), true);
    test_eq(dtoa_is(-12345.6789, "-12345.6789"), true);
    test_eq(dtoa_is(77.201079, "77.201079"), true);
    test_eq(dtoa_is(252.06738, "252.06738"), true);
    test_eq(dtoa_is(1125899906842624.25, "1125899906842624.2"), true);
    test_eq(dtoa_is(1125899906842624.75, "1125899906842624.8"), true);
    test_eq(dtoa_is(1.7976931348623157e15, "1797693134862315.8"), true);

    test_eq(dtoa_is(0.1, "0.1"), true);
    test_eq(dtoa_is(0.30000000000000004, "0.30000000000000004"), true);
    test_eq(dtoa_is(0.01207, "0.01207"), true);
    test_eq(dtoa_is(1e-6, "0.000001"), true);
    test_eq(dtoa_is(-0.0000015, "-0.0000015"), true);
    test_eq(dtoa_is(1.2345678901234567e-6, "0.0000012345678901234567"),
            true);
    test_eq(dtoa_is(-1.2345678901234567e-6, "-0.0000012345678901234567"),
            true);

    test_eq(dtoa_is(1e21, "1e+21"), true);
    test_eq(dtoa_is(-1e21, "-1e+21"), true);
    test_eq(dtoa_is(1.5e21, "1.5e+21"), true);
    test_eq(dtoa_is(1e23, "1e+23"), true);
    test_eq(dtoa_is(nextafter(1e23, INFINITY), "1.0000000000000001e+23"),
            true);
    test_eq(dtoa_is(nextafter(1e-6, 0.0), "9.999999999999997e-7"), true);
    test_eq(dtoa_is(1e-7, "1e-7"), true);
    test_eq(dtoa_is(-1.5e-7, "-1.5e-7"), true);
    test_eq(dtoa_is(123e-20, "1.23e-18"), true);
    test_eq(dtoa_is(1e100, "1e+100"), true);
    test_eq(dtoa_is(1e-100, "1e-100"), true);
    test_eq(dtoa_is(DBL_MAX, "1.7976931348623157e+308"), true);
    test_eq(dtoa_is(-DBL_MAX, "-1.7976931348623157e+308"), true);
    test_eq(dtoa_is(DBL_MIN, "2.2250738585072014e-308"), true);
    test_eq(dtoa_is(-1.2345678901234567e-308, "-1.2345678901234567e-308"),
            true);
    test_eq(dtoa_is(5e-324, "5e-324"), true);
    test_eq(dtoa_is(-5e-324, "-5e-324"), true);
    test_eq(dtoa_is(dtoa_double(3), "1.5e-323"), true);
}
TEST_END

TEST_BEGIN(dtoa_integers)
{
    size_t i;
    uint64_t u;
    double num;
    char need[40];

    for (i = 0; i < 300000; i++) {
        if (i < 200000) {
            num = (double) i;
        }
        else if (i < 202000) {
            num = (double) (((uint64_t) 1 << 53) - 1000 + (i - 200000));
        }
        else if (i < 202016) {
            num = pow(10.0, (double) (i - 202000));
        }
        else {
            u = dtoa_random() >> (11 + dtoa_random() % 50);
            num = (double) u;
        }

        (void) snprintf(need, sizeof(need), "%.0f", num);
        test_eq(dtoa_is(num, need), true);

        if (num != 0) {
            (void) snprintf(need, sizeof(need), "%.0f", -num);
            test_eq(dtoa_is(-num, need), true);
        }
    }
}
TEST_END

TEST_BEGIN(dtoa_spec)
{
    int e;
    size_t i;
    uint64_t bits;

    for (i = 0; i < 50000; i++) {
        bits = dtoa_random();

        if ((bits & 0x7FF0000000000000ULL) != 0x7FF0000000000000ULL) {
            test_eq(dtoa_spec_ok(dtoa_double(bits)), true);
        }

        test_eq(dtoa_spec_ok((double) (int64_t) (dtoa_random() % 2000001)
                             / 1000.0 - 1000.0), true);
    }

    for (e = -330; e <= 310; e++) {
        for (i = 1; i < 20; i += 3) {
            char str[32];
            double num;

            (void) snprintf(str, sizeof(str), "%zue%d", i, e);

            num = strtod(str, NULL);

            test_eq(dtoa_spec_ok(num), true);
            test_eq(dtoa_spec_ok(-num), true);
            test_eq(dtoa_spec_ok(nextafter(num, 0.0)), true);
            test_eq(dtoa_spec_ok(nextafter(num, INFINITY)), true);
        }
    }
}
TEST_END

TEST_BEGIN(dtoa_buffer)
{
    size_t i, length, need_len;
    lxb_char_t buf[64];

    static const struct {
        double     num;
        const char *str;
    }
    nums[] = {
        {123.456, "123.456"},
        {-5.0, "-5"},
        {12345678.0, "12345678"},
        {-1.2345678901234567e-6, "-0.0000012345678901234567"},
        {-1.2345678901234567e-308, "-1.2345678901234567e-308"},
        {1e-7, "1e-7"},
        {-INFINITY, "-Infinity"},
        {NAN, "NaN"},
        {0.0, "0"}
    };

    test_eq_size(strlen(nums[3].str), LEXBOR_DTOA_LENGTH_MAX);

    for (i = 0; i < sizeof(nums) / sizeof(nums[0]); i++) {
        need_len = strlen(nums[i].str);

        for (length = 0; length <= need_len + 1; length++) {
            memset(buf, DTOA_SENTINEL, sizeof(buf));

            test_eq_size(lexbor_dtoa(nums[i].num, buf, length),
                         (length < need_len) ? length : need_len);

            test_eq(memcmp(buf, nums[i].str,
                           (length < need_len) ? length : need_len), 0);
            test_eq_u_char(buf[(length < need_len) ? length : need_len],
                           DTOA_SENTINEL);
        }
    }
}
TEST_END

int
main(int argc, const char * argv[])
{
    (void) argc;
    (void) argv;

    TEST_INIT();

    TEST_ADD(shortest_values);
    TEST_ADD(shortest_ties);
    TEST_ADD(shortest_exponents);
    TEST_ADD(shortest_subnormals);
    TEST_ADD(shortest_integers);
    TEST_ADD(shortest_random);
    TEST_ADD(shortest_invalid);
    TEST_ADD(dtoa_strings);
    TEST_ADD(dtoa_integers);
    TEST_ADD(dtoa_spec);
    TEST_ADD(dtoa_buffer);

    TEST_RUN("lexbor/core/dtoa");
    TEST_RELEASE();
}
